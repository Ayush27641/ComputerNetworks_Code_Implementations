// server_chunks.cpp
#include <iostream>
#include <unistd.h>
#include <arpa/inet.h>
#include <cstring>
#include <fstream>
using namespace std;

#define PORT 8080
#define BUFFER_SIZE 1024

// read exactly n bytes or return -1 on error, 0 on EOF before any byte read
ssize_t readn(int fd, void *buf, size_t n) {
    size_t left = n;
    char *p = (char*)buf;
    while (left > 0) {
        ssize_t r = read(fd, p, left);
        if (r < 0) return -1;
        if (r == 0) return (n - left) == 0 ? 0 : (ssize_t)(n - left);
        left -= r;
        p += r;
    }
    return (ssize_t)n;
}

// write exactly n bytes
ssize_t writen(int fd, const void *buf, size_t n) {
    size_t left = n;
    const char *p = (const char*)buf;
    while (left > 0) {
        ssize_t w = write(fd, p, left);
        if (w <= 0) return -1;
        left -= w;
        p += w;
    }
    return (ssize_t)n;
}

int main() {
    int listen_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_sock < 0) { perror("socket"); return 1; }

    struct sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(listen_sock, (struct sockaddr*)&addr, sizeof(addr)) < 0) { perror("bind"); close(listen_sock); return 1; }
    if (listen(listen_sock, 3) < 0) { perror("listen"); close(listen_sock); return 1; }

    cout << "Listening...\n";
    socklen_t addrlen = sizeof(addr);
    int client_sock = accept(listen_sock, (struct sockaddr*)&addr, &addrlen);
    if (client_sock < 0) { perror("accept"); close(listen_sock); return 1; }
    cout << "Client connected.\n";

    ofstream outfile("output.txt", ios::binary);
    if (!outfile) { cerr << "Failed to open output.txt\n"; close(client_sock); close(listen_sock); return 1; }

    const char ack[] = "ACK";

    while (true) {
        uint32_t header_net;
        ssize_t h = readn(client_sock, &header_net, sizeof(header_net));
        if (h == 0) { // client closed connection
            cout << "Client closed connection (no more headers).\n";
            break;
        }
        if (h < 0) { perror("read header"); break; }
        if (h != (ssize_t)sizeof(header_net)) { cerr << "Partial header read\n"; break; }

        uint32_t chunk_len = ntohl(header_net);
        if (chunk_len == 0) { // optional end marker if client sends zero-length header
            cout << "Received end marker (0). Finishing.\n";
            break;
        }

        uint32_t remaining = chunk_len;
        char buffer[BUFFER_SIZE];
        while (remaining > 0) {
            size_t to_read = (remaining > BUFFER_SIZE) ? BUFFER_SIZE : remaining;
            ssize_t r = readn(client_sock, buffer, to_read);
            if (r <= 0) { perror("read chunk"); goto cleanup; }
            outfile.write(buffer, r);
            if (!outfile) { cerr << "Write to file failed\n"; goto cleanup; }
            remaining -= r;
        }

        cout << "Received chunk of " << chunk_len << " bytes and saved.\n";

        if (writen(client_sock, ack, strlen(ack)) < 0) {
            perror("send ack");
            break;
        }
    }

cleanup:
    outfile.close();
    close(client_sock);
    close(listen_sock);
    cout << "Server closed.\n";
    return 0;
}
