// SERVER

#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <iostream>
#include <thread>
#include <mutex>
#include <unistd.h>
#include <cstring>
#include <string>

#define PORT 8080
#define BUFFER_SIZE 1024

std::mutex mtx; // Mutex for thread safety

void color_print(const std::string &message, const std::string &color)
{
}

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
            std::cout << "\033[1;31mClient disconnected.\033[0m\n";
            break;
        }

        buffer[valread] = '\0'; // Null-terminate the string
        std::lock_guard<std::mutex> lock(mtx);
        std::cout << "\033[1;32mClient: " << buffer << "\033[0m\n";

        // Clear the buffer for the next read
        memset(buffer, 0, sizeof(buffer));
    }
}

int main()
{
    int server_fd, new_socket;
    struct sockaddr_in address;
    int opt = 1;
    socklen_t addrlen = sizeof(address);

    // Creating socket file descriptor
    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0)
    {
        perror("socket failed");
        exit(EXIT_FAILURE);
    }

    // Forcefully attaching socket to the port 8080
    if (setsockopt(server_fd, SOL_SOCKET,
                   SO_REUSEADDR | SO_REUSEPORT, &opt,
                   sizeof(opt)))
    {
        perror("setsockopt");
        exit(EXIT_FAILURE);
    }

    address.sin_family = AF_INET;         // IPv4
    address.sin_addr.s_addr = INADDR_ANY; // Any address
    address.sin_port = htons(PORT);

    // Binding the socket to the port
    if (bind(server_fd, (struct sockaddr *)&address,
             sizeof(address)) < 0)
    {
        perror("bind failed");
        exit(EXIT_FAILURE);
    }

    if (listen(server_fd, 3) < 0)
    {
        perror("listen");
        exit(EXIT_FAILURE);
    }

    // Start listening for incoming connections
    std::cout << "\033[1;33mListening on port :" << PORT << "\033[0m\n";

    // Accept a connection
    if ((new_socket = accept(server_fd, (struct sockaddr *)&address,
                             &addrlen)) < 0)
    {
        perror("accept");
        exit(EXIT_FAILURE);
    }

    std::cout << "\033[1;33mClient connected!\033[0m\n";

    // Create a thread to receive messages
    std::thread receiver_thread(receive_message, new_socket);
    receiver_thread.detach();

    // Send messages to the client
    std::string message;
    while (true)
    {
        {
            std::lock_guard<std::mutex> lock(mtx);
            std::cout << "\033[1;34mServer: \033[0m";
        }
        
        std::getline(std::cin, message);

        if (message == "disconnect")
        {
            break;
        }

        // Send the message to the client
        send(new_socket, message.c_str(), message.size(), 0);
    }

    // closing the connected socket
    close(new_socket);
    // close the listening socket
    close(server_fd);

    std::cout << "\033[1;33mConnection closed.\033[0m\n";

    return 0;
}
