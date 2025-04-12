// // SERVER

// #include <netinet/in.h>
// #include <arpa/inet.h>
// #include <sys/socket.h>
// #include <iostream>
// #include <thread>
// #include <mutex>
// #include <unistd.h>
// #include <cstring>
// #include <string>

// #define PORT 8080
// #define BUFFER_SIZE 1024

// std::mutex mtx; // Mutex for thread safety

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
//             std::cout << "\033[1;31mClient disconnected.\033[0m\n";
//             break;
//         }

//         mtx.lock();
//         buffer[valread] = '\0'; // Null-terminate the string
//         std::cout << "\033[1;32mClient: " << buffer << "\033[0m\n";
//         std::cout << "\033[1;34mServer: \033[0m";
//         std::cout.flush();
//         mtx.unlock();

//         // Clear the buffer for the next read
//         memset(buffer, 0, sizeof(buffer));
//     }
// }

// int main()
// {
//     int server_fd, new_socket;
//     struct sockaddr_in address;
//     int opt = 1;
//     socklen_t addrlen = sizeof(address);

//     // Creating socket file descriptor
//     if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0)
//     {
//         perror("socket failed");
//         exit(EXIT_FAILURE);
//     }

//     // Forcefully attaching socket to the port 8080
//     if (setsockopt(server_fd, SOL_SOCKET,
//                    SO_REUSEADDR | SO_REUSEPORT, &opt,
//                    sizeof(opt)))
//     {
//         perror("setsockopt");
//         exit(EXIT_FAILURE);
//     }

//     address.sin_family = AF_INET;         // IPv4
//     address.sin_addr.s_addr = INADDR_ANY; // Any address
//     address.sin_port = htons(PORT);

//     // Binding the socket to the port
//     if (bind(server_fd, (struct sockaddr *)&address,
//              sizeof(address)) < 0)
//     {
//         perror("bind failed");
//         exit(EXIT_FAILURE);
//     }

//     if (listen(server_fd, 3) < 0)
//     {
//         perror("listen");
//         exit(EXIT_FAILURE);
//     }

//     // Start listening for incoming connections
//     std::cout << "\033[1;33mListening on port :" << PORT << "\033[0m\n";

//     // Accept a connection
//     if ((new_socket = accept(server_fd, (struct sockaddr *)&address,
//                              &addrlen)) < 0)
//     {
//         perror("accept");
//         exit(EXIT_FAILURE);
//     }

//     std::cout << "\033[1;33mClient connected!\033[0m\n";

//     // Create a thread to receive messages
//     std::thread receiver_thread(receive_message, new_socket);
//     receiver_thread.detach();

//     // Send messages to the client
//     std::string message;
//     while (true)
//     {
//         mtx.lock();
//         std::cout << "\033[1;34mServer: \033[0m";
//         // std::cout.flush();
//         mtx.unlock();

//         std::getline(std::cin, message);

//         // Send the message to the client
//         mtx.lock();
//         send(new_socket, message.c_str(), message.size(), 0);
//         mtx.unlock();

//         if (message == "disconnect")
//         {
//             break;
//         }
//     }

//     receiver_thread.join(); 

//     // closing the connected socket
//     close(new_socket);
//     // close the listening socket
//     close(server_fd);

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

void receiveMessages(int clientSocket) {
    char buffer[BUFFER_SIZE] = {0};
    while (true) {
        int valread = read(clientSocket, buffer, BUFFER_SIZE);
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
    int server_fd, new_socket;
    struct sockaddr_in address;
    int opt = 1;
    int addrlen = sizeof(address);
    
    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
        perror("socket failed");
        exit(EXIT_FAILURE);
    }
    
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR | SO_REUSEPORT, &opt, sizeof(opt))) {
        perror("setsockopt");
        exit(EXIT_FAILURE);
    }
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);
    
    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("bind failed");
        exit(EXIT_FAILURE);
    }
    if (listen(server_fd, 3) < 0) {
        perror("listen");
        exit(EXIT_FAILURE);
    }
    
    std::cout << "Server listening on port " << PORT << "..." << std::endl;
    if ((new_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen)) < 0) {
        perror("accept");
        exit(EXIT_FAILURE);
    }
    std::cout << "Client connected!" << std::endl;
    
    std::thread receiver(receiveMessages, new_socket);
    
    std::string message;
    while (true) {
        mtx.lock();
        if (message_received) {
            std::cout << "\033[1;32mReceived: " << received_message << "\033[0m" << std::endl;
            message_received = false;
        }
        std::cout << "Enter message: ";
        mtx.unlock();
        
        std::getline(std::cin, message);
        
        mtx.lock();
        send(new_socket, message.c_str(), message.length(), 0);
        mtx.unlock();
        
        if (message == "exit") {
            break;
        }
    }
    
    receiver.join();
    close(new_socket);
    shutdown(server_fd, SHUT_RDWR);
    return 0;
}