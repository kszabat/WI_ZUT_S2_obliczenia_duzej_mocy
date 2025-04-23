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