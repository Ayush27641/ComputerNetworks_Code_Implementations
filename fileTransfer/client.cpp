#include <iostream>
#include <unistd.h>
#include <arpa/inet.h>
#include <cstring>
#include <fstream>
using namespace std;

#define PORT 8080
#define BUFFER_SIZE 1024
int main(){
    int sockfd ; 
    char buffer[BUFFER_SIZE] = {0};
    struct sockaddr_in address;
    ifstream infile("sample.txt");

    if(!infile) {
        perror("Failed to open the file.");
        return 1;
    }
    if((sockfd = socket(AF_INET , SOCK_STREAM , 0)) < 0) {
        perror("Socket creation failed.\n");
        return 1;
    }
    cout<<"Client connection created."<<endl;

    address.sin_family=AF_INET;
    address.sin_port=htons(PORT);
    inet_pton(AF_INET, "127.0.0.1", &address.sin_addr);

    if(connect(sockfd,(struct sockaddr*)&address,sizeof(address)) < 0) {
        cout<<"Connection Failed.\n";
        return 1;
    }
    cout<<"Connected to the server.\n";
    string line;
    int i=0;
    while (getline(infile, line)) {
        line += '\n'; 
        send(sockfd, line.c_str(), line.length(), 0);
        memset(buffer, 0, BUFFER_SIZE);
        read(sockfd, buffer, BUFFER_SIZE);
        cout <<"Server Acknoledgement: Index "<< i << buffer << "\n";
        i++;
    }
    close(sockfd);
    return 0;
}