// // CLIENT

// #include <netinet/in.h>
// #include <sys/socket.h>
// #include <arpa/inet.h>
// #include <iostream>
// #include <thread>
// #include <mutex>
// #include <unistd.h>
// #include <cstring>
// #include <string>

// #define PORT 8080
// #define BUFFER_SIZE 1024

// std::mutex mtx;

// void receive_message(int socket_fd)
// {
//     char buffer[BUFFER_SIZE] = {0};

//     while (true)
//     {
//         // subtract 1 for the null
//         // terminator at the end
//         int valread = read(socket_fd, buffer, BUFFER_SIZE - 1);
//         if (valread <= 0)
//         {
//             std::lock_guard<std::mutex> lock(mtx);
//             std::cout << "\033[1;31mServer disconnected\033[0m\n";
//             break;
//         }

//         mtx.lock();
//         buffer[valread] = '\0'; // Null-terminate the string
//         std::lock_guard<std::mutex> lock(mtx);
//         std::cout << "\033[1;34mServer: " << buffer << "\033[0m\n";
//         std::cout << "\033[1;36mEnter message: \033[0m";
//         std::cout.flush();
//         mtx.unlock();

//         memset(buffer, 0, sizeof(buffer));
//     }
// }

// int main()
// {
//     int status, valread, client_fd;
//     struct sockaddr_in serv_addr;

//     if ((client_fd = socket(AF_INET, SOCK_STREAM, 0)) < 0)
//     {
//         printf("\n Socket creation error \n");
//         return -1;
//     }

//     serv_addr.sin_family = AF_INET; // IPv4
//     serv_addr.sin_port = htons(PORT);

//     if (inet_pton(AF_INET, "127.0.0.1", &serv_addr.sin_addr) <= 0)
//     {
//         printf(
//             "\nInvalid address/ Address not supported \n");
//         return -1;
//     }

//     if ((status = connect(client_fd, (struct sockaddr *)&serv_addr,
//                           sizeof(serv_addr))) < 0)
//     {
//         printf("\nConnection Failed \n");
//         return -1;
//     }

//     std::cout << "\033[1;33mConnected to server.\033[0m\n";

//     // Start a thread to receive messages from the server
//     std::thread receiver_thread(receive_message, client_fd);
//     receiver_thread.detach(); // Detach the thread to run independently

//     // Main thread can send messages to the server
//     std::string message;

//     mtx.lock();
//     std::cout << "\033[1;36mEnter message: \033[0m";
//     // std::cout.flush();
//     mtx.unlock();

//     std::getline(std::cin, message);
//     send(client_fd, message.c_str(), message.size(), 0);

//     while (true)
//     {
//         mtx.lock();
//         std::cout << "\033[1;36mEnter message: \033[0m";
//         // std::cout.flush();
//         mtx.unlock();

//         std::getline(std::cin, message);

//         mtx.lock();
//         send(client_fd, message.c_str(), message.size(), 0);
//         mtx.unlock();

//         if (message == "disconnect")
//         {
//             send(client_fd, message.c_str(), message.size(), 0);
//             break;
//         }
//     }

//     // Wait for the receiver thread to finish
//     receiver_thread.join();

//     // closing the connected socket
//     close(client_fd);

//     std::cout << "\033[1;33mConnection closed.\033[0m\n";

//     return 0;
// }


#include <iostream>
#include <thread>
#include <mutex>
#include <string>
#include <cstring>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 8080
#define BUFFER_SIZE 1024

std::mutex mtx;
bool message_received = false;
std::string received_message;

void receiveMessages(int sock) {
    char buffer[BUFFER_SIZE] = {0};
    while (true) {
        int valread = read(sock, buffer, BUFFER_SIZE);
        if (valread <= 0) {
            std::cout << "Connection closed or error occurred." << std::endl;
            break;
        }
        
        mtx.lock();
        received_message = buffer;
        message_received = true;
        mtx.unlock();
        
        memset(buffer, 0, BUFFER_SIZE);
    }
}

int main() {
    int sock = 0;
    struct sockaddr_in serv_addr;
    
    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        std::cerr << "Socket creation error" << std::endl;
        return -1;
    }
    
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT);
    
    if (inet_pton(AF_INET, "127.0.0.1", &serv_addr.sin_addr) <= 0) {
        std::cerr << "Invalid address/ Address not supported" << std::endl;
        return -1;
    }
    
    if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        std::cerr << "Connection Failed" << std::endl;
        return -1;
    }
    
    std::cout << "Connected to server!" << std::endl;
    
    std::thread receiver(receiveMessages, sock);
    
    std::string message;
    
    // First message
    mtx.lock();
    std::cout << "Enter message: ";
    mtx.unlock();
    
    std::getline(std::cin, message);
    send(sock, message.c_str(), message.length(), 0);
    
    while (true) {
        mtx.lock();
        if (message_received) {
            std::cout << "\033[1;34mReceived: " << received_message << "\033[0m" << std::endl;
            message_received = false;
        }
        std::cout << "Enter message: ";
        mtx.unlock();
        
        std::getline(std::cin, message);
        
        mtx.lock();
        send(sock, message.c_str(), message.length(), 0);
        mtx.unlock();
        
        if (message == "exit") {
            break;
        }
    }
    
    receiver.join();
    close(sock);
    return 0;
}