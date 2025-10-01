#include <iostream>
#include <vector>
#include <thread>
#include <mutex>
#include <string>
#include <sstream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <algorithm>

std::vector<int> clients;
std::mutex clients_mutex;

// Handle each client connection
void handle_client(int client_socket) {
    char buffer[1024];
    while (true) {
        int bytes_received = recv(client_socket, buffer, sizeof(buffer) - 1, 0);
        if (bytes_received <= 0) {
            std::cout << "Client disconnected: " << client_socket << std::endl;
            close(client_socket);
            {
                std::lock_guard<std::mutex> lock(clients_mutex);
                clients.erase(std::remove(clients.begin(), clients.end(), client_socket), clients.end());
            }
            break;
        }

        buffer[bytes_received] = '\0';
        std::cout << "Client [" << client_socket << "]: " << buffer;

        // Echo back
        std::string response = std::string("Server Echo: ") + buffer;
        send(client_socket, response.c_str(), response.length(), 0);
    }
}

int main() {
    int server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket == -1) {
        std::cerr << "Failed to create socket\n";
        return 1;
    }

    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(8080);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    // Reuse port
    int opt = 1;
    setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)); // soc, level (sys call to set option on sockets. sol_socket is a socket level option)

    if (bind(server_socket, (sockaddr*)&server_addr, sizeof(server_addr)) == -1) {
        std::cerr << "Bind failed\n";
        close(server_socket);
        return 1;
    }

    if (listen(server_socket, 5) == -1) {
        std::cerr << "Listen failed\n";
        close(server_socket);
        return 1;
    }

    std::cout << "Server started on port 8080\n";

    // Thread for server input to message clients
    std::thread input_thread([]() {
        while (true) {

            std::string input;

            {
                std::lock_guard<std::mutex> lock(clients_mutex);
                std::cout << "\nConnected Clients:\n";
                for (size_t i = 0; i < clients.size(); ++i)
                    std::cout << "[" << i << "] Socket: " << clients[i] << "\n";
            }

            std::cout << "Enter <index> <message> or -1 to broadcast:\n> ";
            
            std::getline(std::cin, input);
            std::istringstream iss(input);
            int index;
            std::string message;
            if (!(iss >> index)) continue;
            std::getline(iss, message);
            if (!message.empty() && message[0] == ' ') message = message.substr(1);
            message += '\n';

            std::lock_guard<std::mutex> lock(clients_mutex);
            if (index == -1) {
                // Broadcast
                for (int client : clients)
                    send(client, message.c_str(), message.length(), 0);
            } else if (index >= 0 && index < (int)clients.size()) {
                send(clients[index], message.c_str(), message.length(), 0);
            } else {
                std::cout << "Invalid index\n";
            }
        }
    });

    // Accept loop
    while (true) {
        int client_socket = accept(server_socket, nullptr, nullptr);
        if (client_socket == -1) {
            std::cerr << "Accept failed\n";
            continue;
        }

        {
            std::lock_guard<std::mutex> lock(clients_mutex);
            clients.push_back(client_socket);
            std::cout << "New client connected. Index: " << clients.size() - 1 << ", Socket: " << client_socket << "\n";
        }

        std::thread(handle_client, client_socket).detach();
    }

    input_thread.join();
    close(server_socket);
    return 0;
}
