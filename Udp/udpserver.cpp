#include<bits/stdc++.h>
#include<sys/socket.h>
#include<netinet/in.h>
using namespace std;

int main(){
    // socket bnao

    int serverSocket = socket(AF_INET,SOCK_DGRAM,0);
    if(serverSocket<0) cerr<<"Socket Creation Failed"<<endl;

    // address setup

    sockaddr_in serverAddress;
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(8080);
    serverAddress.sin_addr.s_addr = INADDR_ANY;

    // bind

    bind(serverSocket, (struct sockaddr*)&serverAddress, sizeof(serverAddress));

    // ab message ka kaam

    char buffer[1024];
    const char* hello = "Hello from Server";

    sockaddr_in clientAddress;
    socklen_t addrLen = sizeof(clientAddress);

    int clientMessage = recvfrom(serverSocket, (char*)buffer, 1024, MSG_WAITALL, (struct sockaddr*)&clientAddress, &addrLen);

    buffer[clientMessage] = '\0'; 
    printf("Client : %s\n", buffer); 
    sendto(serverSocket, (const char *)hello, strlen(hello),  
        MSG_CONFIRM, (const struct sockaddr *) &clientAddress, 
            addrLen); 
    std::cout<<"Hello message sent."<<std::endl; 
    
}