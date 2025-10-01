#include <iostream>
#include <thread>
#include <string>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <arpa/inet.h>

void receive_messages(int socket) {
    char buffer[1024];
    while (true) {
        int bytes = recv(socket, buffer, sizeof(buffer) - 1, 0);
        if (bytes <= 0) {
            std::cout << "\nDisconnected from server." << std::endl;
            break;
        }
        buffer[bytes] = '\0';
        std::cout << "\nServer: " << buffer;
        std::cout << "> " << std::flush;
    }
}

int main() {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == -1) {
        std::cerr << "Failed to create socket\n";
        return 1;
    }

    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(8080);
    inet_pton(AF_INET, "127.0.0.1", &server_addr.sin_addr);

    if (connect(sock, (sockaddr*)&server_addr, sizeof(server_addr)) == -1) {
        std::cerr << "Connection failed\n";
        close(sock);
        return 1;
    }

    std::cout << "Connected to server. Type messages (type 'exit' to quit):\n";

    std::thread recv_thread(receive_messages, sock);

    std::string message;
    while (true) {
        std::cout << "> ";
        if (!std::getline(std::cin, message)) {
            break;
        }

        if (message == "exit") {
            break;
        }

        message += '\n';
        if (send(sock, message.c_str(), message.size(), 0) == -1) {
            std::cerr << "Failed to send message\n";
            break;
        }
    }

    close(sock);
    if (recv_thread.joinable()) recv_thread.join();

    std::cout << "Client exited.\n";
    return 0;
}
