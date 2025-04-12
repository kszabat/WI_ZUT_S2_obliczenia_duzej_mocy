// CLIENT

#include <netinet/in.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <iostream>
#include <thread>
#include <mutex>
#include <unistd.h>
#include <cstring>
#include <string>

#define PORT 8080
#define BUFFER_SIZE 1024

std::mutex mtx;

void receive_message(int socket_fd)
{
    char buffer[BUFFER_SIZE] = {0};

    while (true)
    {
        // subtract 1 for the null
        // terminator at the end
        int valread = read(socket_fd, buffer, BUFFER_SIZE - 1);
        if (valread <= 0)
        {
            std::lock_guard<std::mutex> lock(mtx);
            std::cout << "\033[1;31mServer disconnected\033[0m\n";
            break;
        }

        buffer[valread] = '\0'; // Null-terminate the string
        std::lock_guard<std::mutex> lock(mtx);
        std::cout << "\033[1;34mServer: " << buffer << "\033[0m\n";

        memset(buffer, 0, sizeof(buffer));
    }
}

int main()
{
    int status, valread, client_fd;
    struct sockaddr_in serv_addr;

    if ((client_fd = socket(AF_INET, SOCK_STREAM, 0)) < 0)
    {
        printf("\n Socket creation error \n");
        return -1;
    }

    serv_addr.sin_family = AF_INET; // IPv4
    serv_addr.sin_port = htons(PORT);

    if (inet_pton(AF_INET, "127.0.0.1", &serv_addr.sin_addr) <= 0)
    {
        printf(
            "\nInvalid address/ Address not supported \n");
        return -1;
    }

    if ((status = connect(client_fd, (struct sockaddr *)&serv_addr,
                          sizeof(serv_addr))) < 0)
    {
        printf("\nConnection Failed \n");
        return -1;
    }

    std::cout << "\033[1;33mConnected to server.\033[0m\n";

    // Start a thread to receive messages from the server
    std::thread receiver_thread(receive_message, client_fd);
    receiver_thread.detach(); // Detach the thread to run independently

    // Main thread can send messages to the server
    std::string message;
    while (true)
    {
        {
            std::lock_guard<std::mutex> lock(mtx);
            std::cout << "\033[1;36mYou: \033[0m";
        }
        std::getline(std::cin, message);

        if (message == "disconnect")
        {
            send(client_fd, message.c_str(), message.size(), 0);
            break;
        }

        send(client_fd, message.c_str(), message.size(), 0);
    }

    // closing the connected socket
    close(client_fd);

    // Wait for the receiver thread to finish
    if (receiver_thread.joinable())
    {
        receiver_thread.join();
    }

    std::cout << "\033[1;33mConnection closed.\033[0m\n";

    return 0;
}
