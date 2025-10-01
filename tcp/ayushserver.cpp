#include <iostream>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
using namespace std;

int main(){
    int serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket == -1) {
        cerr << "Failed to create socket\n";
        return 1;
    }

    sockaddr_in serverAddress{};
    serverAddress.sin_family = AF_INET;           // IPv4
    serverAddress.sin_port = htons(8080);         // Port 8080
    serverAddress.sin_addr.s_addr = INADDR_ANY;   // Listen on all interfaces

    if (bind(serverSocket, (struct sockaddr*)&serverAddress, sizeof(serverAddress)) < 0) {
        cerr << "Bind failed\n";
        close(serverSocket);
        return 1;
    }

    if (listen(serverSocket, 5) < 0) {
        cerr << "Listen failed\n";
        close(serverSocket);
        return 1;
    }

    cout << "Server listening on port 8080...\n";

    sockaddr_in clientAddress{};
    socklen_t clientAddressLen = sizeof(clientAddress);

    int clientSocket = accept(serverSocket, (struct sockaddr*)&clientAddress, &clientAddressLen);
    if (clientSocket < 0) {
        cerr << "Accept failed\n";
        close(serverSocket);
        return 1;
    }

    char buffer[1024] = {0};
    int bytesReceived = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
    if (bytesReceived < 0) {
        cerr << "Recv failed\n";
    } else {
        buffer[bytesReceived] = '\0'; // Null-terminate string
        cout << "Message from client: " << buffer << endl;

        // Send acknowledgement back to client
        const char* ack = "Message received";
        send(clientSocket, ack, strlen(ack), 0);
    }

    close(clientSocket);
    close(serverSocket);

    return 0;
}
