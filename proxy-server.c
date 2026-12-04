#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <sys/socket.h>
#include <netinet/in.h>
#include <regex.h>
#include <sys/types.h>
#include <netdb.h>
#include <arpa/inet.h>

void extract_server_address(char *request, char *server_address);
int main() {
    int proxy_server_socketId = socket(AF_INET, SOCK_STREAM, 0);

    if (proxy_server_socketId < 0) {
        perror("Proxy server socket creation failed");
        return 1;
    }

    struct sockaddr_in proxy_server_address;
    memset(&proxy_server_address, 0, sizeof(proxy_server_address));

    proxy_server_address.sin_family = AF_INET;
    proxy_server_address.sin_addr.s_addr = INADDR_ANY;
    proxy_server_address.sin_port = htons(8080); // Proxy server will listen on port 8080

    // When a TCP connection closes, the side that performs the active close typically enters TIME_WAIT.
    // Because TCP needs to ensure that delayed packets from an old connection don't interfere with a new connection.
    int opt = 1;
    if (setsockopt(proxy_server_socketId, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("Proxy server setsockopt failed");
        close(proxy_server_socketId);
        return 1;
    }

    if (bind(proxy_server_socketId, (struct sockaddr*)&proxy_server_address, sizeof(proxy_server_address)) < 0) {
        perror("Proxy server bind failed");
        close(proxy_server_socketId);
        return 1;
    }

    if (listen(proxy_server_socketId, 1) < 0) {
        perror("Proxy server listen failed");
        close(proxy_server_socketId);
        return 1;
    }

    // NOTE: what is the difference between close and exit and is return appropriate way here?
    printf("Proxy server is listening on port 8080...\n");

    int client_socketId = accept(proxy_server_socketId, NULL, NULL);

    // I think we need to get here the reuse socket id function

    if (client_socketId < 0) {
        perror("Proxy server accept failed");
        close(proxy_server_socketId);
        return 1;
    }

    char buffer[1024];
    ssize_t bytes_received = recv(client_socketId, buffer, sizeof(buffer) - 1, 0);

    if (bytes_received > 0) {
        buffer[bytes_received] = '\0';
        printf("Received data from client: %s\n", buffer);
        
        // char server_address[256];
        // extract_server_address(buffer, server_address);
        char *server_address = "www.google.com";
        // now we need to use getaddrinfo
        struct addrinfo hints, *res, *p;
        int status;
        char ipstr[INET6_ADDRSTRLEN];

        memset(&hints, 0, sizeof(hints));
        hints.ai_family = AF_INET;
        hints.ai_socktype = SOCK_STREAM;

        if((status=getaddrinfo(server_address, "80", &hints, &res)) != 0) {
            fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(status));
            return 2;
        }

        // need to get atleast one address
        // create a socket and connect to the server
        int remote_server_socketId = socket(AF_INET, SOCK_STREAM, 0);
        if (remote_server_socketId < 0) {
            perror("Remote server socket creation failed");
            return 1;
        }

        if(connect(remote_server_socketId, res->ai_addr, res->ai_addrlen) < 0)
        {
            perror("Remote server connect failed");
            return 1;
        }
        
        printf("Connected to remote server: %s\n", server_address);
        char *http_request = "GET / HTTP/1.1\r\nHost: www.google.com\r\nConnection: close\r\n\r\n";
        send(remote_server_socketId, http_request, strlen(http_request), 0);
        recv(remote_server_socketId, buffer, sizeof(buffer) - 1, 0);
        printf("Received data from remote server: %s\n", buffer);
        // buffer is small so we need to loop and save the information

        freeaddrinfo(res);
    } else {
        perror("Proxy server recv failed");
    }

    close(client_socketId);
    close(proxy_server_socketId);
    return 0;
}

void extract_server_address(char *request, char *server_address) {
    regex_t regex;
    regmatch_t match;

    char *webaddress_pattern = "https?://[^ /]+";

    if (regcomp(&regex, webaddress_pattern, REG_EXTENDED) != 0) {
        perror("Regex compilation failed\n");
    }

    if (regexec(&regex, request, 1, &match, 0) == 0) {
        int start = match.rm_so;
        int end = match.rm_eo;

        snprintf(server_address, sizeof(server_address), "%.*s", end - start, request + start);
        printf("Extracted server address: %s\n", server_address);
    } else {
        perror("No match found\n");
    }

    regfree(&regex);
}