#include <iostream>
#include <cstring>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <arpa/inet.h>
using namespace std;

int main(){
    int clientSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (clientSocket == -1) {
        cerr << "Failed to create socket\n";
        return 1;
    }

    sockaddr_in serverAddress{};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(8080);

    // Connect to localhost (127.0.0.1)
    serverAddress.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(clientSocket, (struct sockaddr*)&serverAddress, sizeof(serverAddress)) < 0) {
        cerr << "Connection failed\n";
        close(clientSocket);
        return 1;
    }

    string messages;
    cout << "Enter message: ";
    getline(cin, messages);

    int bytesSent = send(clientSocket, messages.c_str(), messages.size(), 0);
    if (bytesSent < 0) {
        cerr << "Send failed\n";
    }

    close(clientSocket);

    return 0;
}
