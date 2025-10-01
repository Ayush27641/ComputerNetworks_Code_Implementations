#include <iostream>
#include <unistd.h>
#include <arpa/inet.h>
#include <cstring>
#include <fstream>
using namespace std;

#define PORT 8080
#define BUFFER_SIZE 1024
int main(){
    int sock;
    char buffer[1024] = {0};
    struct sockaddr_in addr;
    ofstream outfile("output.txt");
    if (!outfile.is_open()) {
        cerr << "Failed \n";
        return 1;
    }
    if((sock = socket(AF_INET, SOCK_STREAM ,0)) < 0) {
        perror("failed sock\n");
        return 1;
    }
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    addr.sin_addr.s_addr = INADDR_ANY;
    if(bind(sock , (struct sockaddr*)&addr , sizeof(addr)) < 0) {
        perror("failed bind\n");
        close(sock);
        return 1;
    }
    if(listen(sock ,3) < 0) {
        cerr<<"Listening failed...\n";
        close(sock);
        return 1;
    }
    cout<<"Listening\n";
    socklen_t addrlen = sizeof(addr);
    int client_sock = accept(sock, (struct sockaddr*)&addr, &addrlen);
    if(client_sock < 0 ) {
        cerr<<"Accept failed.\n";
        close(sock);
        return 0;
    }
    cout<<"Client connected.\n";
    cout<<"File Received"<<endl;
    const char* ack ="ACK";

    while(true) {
        memset(buffer , 0 ,BUFFER_SIZE);
        int bytes_read = read(client_sock,buffer,BUFFER_SIZE);
        if (bytes_read <= 0) break;
        string received_line(buffer);
        if (received_line == "EOF") break;
        outfile << received_line;
        cout << "Received and saved: " << received_line;        
        send(client_sock, ack, strlen(ack), 0);
    }
    outfile.close();
    close(sock);
    close(client_sock);
    cout<<"Closing server connection";
    return 0;

}