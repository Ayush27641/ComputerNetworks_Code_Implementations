#include <iostream>
#include <unistd.h>
#include <arpa/inet.h>
#include <cstring>
#include <fstream>
using namespace std;

#define PORT 8080
#define BUFFER_SIZE 1024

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
    const int num_chunks = 10; 
    ifstream infile("sample.txt", ios::binary);
    if (!infile) { perror("open sample.txt"); return 1; }

    infile.seekg(0, ios::end);
    uint64_t filesize = infile.tellg();
    infile.seekg(0, ios::beg);

    if (filesize == 0) { cerr << "Empty file\n"; return 1; }

    uint64_t base = filesize / num_chunks;
    uint64_t remainder = filesize % num_chunks;

    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) { perror("socket"); return 1; }

    struct sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

    if (connect(sockfd, (struct sockaddr*)&addr, sizeof(addr)) < 0) { perror("connect"); close(sockfd); return 1; }
    cout << "Connected to server. File size: " << filesize << " bytes. Sending in " << num_chunks << " chunks.\n";

    char buffer[BUFFER_SIZE];
    bool stop = false;

    for (int i = 0; i < num_chunks && !stop; ++i) {
        uint64_t this_len = (i < num_chunks - 1) ? base : (base + remainder);
        if (this_len == 0) continue;
        if (this_len > 0xFFFFFFFFULL) { cerr << "Chunk too large for 4-byte header.\n"; stop = true; break; }

        uint32_t chunk_len32 = (uint32_t)this_len;
        uint32_t header_net = htonl(chunk_len32);
        if (writen(sockfd, &header_net, sizeof(header_net)) != (ssize_t)sizeof(header_net)) {
            perror("send header");
            stop = true; break;
        }

        uint32_t remaining = chunk_len32;
        while (remaining > 0) {
            size_t to_read = (remaining > BUFFER_SIZE) ? BUFFER_SIZE : remaining;
            infile.read(buffer, to_read);
            streamsize got = infile.gcount();
            if (got <= 0) { cerr << "Unexpected EOF while reading file\n"; stop = true; break; }
            if (writen(sockfd, buffer, got) != got) {
                perror("send chunk data");
                stop = true; break;
            }
            remaining -= got;
        }
        if (stop) break;

        // wait for ACK ("ACK" is 3 bytes)
        memset(buffer, 0, sizeof(buffer));
        ssize_t r = readn(sockfd, buffer, 3);
        if (r <= 0) { perror("read ack"); stop = true; break; }
        cout << "Chunk " << i << " (" << chunk_len32 << " bytes) acknowledged: " << string(buffer, r) << "\n";
    }

    // optionally tell server no more chunks:
    if (!stop) {
        uint32_t zero = 0;
        uint32_t zero_net = htonl(zero);
        writen(sockfd, &zero_net, sizeof(zero_net));
    }

    shutdown(sockfd, SHUT_WR);
    close(sockfd);
    infile.close();
    cout << "Client finished.\n";
    return 0;
}
