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

#define BUFFER_SIZE 4096

typedef struct {
    char method[16];
    char hostname[256];
    char path[2048];
} HttpRequest;

int extract_server_address(const char *request, HttpRequest *parsed_request);
static int copy_match(const char *source, regmatch_t match, char *destination, size_t dest_size);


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
    // don't we need to free the structure that is storing proxy_server_address?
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

    printf("Proxy server is listening on port 8080...\n");

    int client_socketId = accept(proxy_server_socketId, NULL, NULL);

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
        
        HttpRequest parsed_request;
        memset(&parsed_request, 0, sizeof(parsed_request));
        if (extract_server_address(buffer, &parsed_request) != 0) {
            fprintf(stderr, "Could not extract hostname from request\n");
            close(client_socketId);
            close(proxy_server_socketId);
            return 1;
        }

        // now we need to use getaddrinfo
        struct addrinfo hints, *res;
        int status;

        memset(&hints, 0, sizeof(hints));
        hints.ai_family = AF_INET;
        hints.ai_socktype = SOCK_STREAM;

        if((status=getaddrinfo(parsed_request.hostname, "80", &hints, &res)) != 0) {
            fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(status));
            return 2;
        }

        // // create a socket and connect to the server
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
        
        printf("Connected to remote server: %s\n", parsed_request.hostname);
        char http_request[2048];

        snprintf(http_request, sizeof(http_request), "%s %s HTTP/1.1\r\nHost: %s \r\nConnection: close\r\n\r\n", parsed_request.method, parsed_request.path, parsed_request.hostname);
        printf("%s: Is this final http request/n", http_request);
        
        send(remote_server_socketId, http_request, strlen(http_request), 0);

        int bytes_received_from_remote_server;
        while((bytes_received_from_remote_server = recv(remote_server_socketId, buffer, sizeof(buffer) - 1, 0)) > 0) {
            buffer[bytes_received_from_remote_server] = '\0';
            send(client_socketId, buffer, bytes_received_from_remote_server, 0);
        }
        freeaddrinfo(res);
    } else {
        perror("Proxy server recv failed");
    }

    close(client_socketId);
    close(proxy_server_socketId);
    return 0;
}

void handle_client(int client_fd) {

}

// function to handle_client(client_fd)
// smaller function to parse the request, connect upstream, forward the request, relay the response
// parse the request data into method, host, port, path and headers

static int copy_match(const char *source, regmatch_t match, char *destination, size_t dest_size)
{
    if (match.rm_so < 0) return -1;

    size_t length_payload = (size_t)(match.rm_eo - match.rm_so);
    if (length_payload >= dest_size) return -1;

    memcpy(destination, source + match.rm_so, length_payload);
    destination[length_payload] = '\0';
    return 0;
}

int extract_server_address(const char *request, HttpRequest *parsed_request) {
    regex_t regex;
    regmatch_t matches[4];

    const char *webaddress_pattern = "^([A-Z]+)[[:space:]]+/https?://([^/[:space:]]+)(/[^[:space:]]*)?[[:space:]]+HTTP/[0-9.]+";

    int regex_status = regcomp(&regex, webaddress_pattern, REG_EXTENDED);
    if (regex_status != 0) {
        char error_message[128];
        regerror(regex_status, &regex, error_message, sizeof(error_message));
        fprintf(stderr, "Regex compilation failed: %s\n", error_message);
        return -1;
    }

    int result = regexec(&regex, request, 4, matches, 0);

    if (result != 0) {
        regfree(&regex);
        return -1;
    }

    HttpRequest temp_parsed_request;
    memset(&temp_parsed_request, 0, sizeof(temp_parsed_request));

    if (copy_match(request, matches[1], temp_parsed_request.method, sizeof(temp_parsed_request.method)) != 0 || copy_match(request, matches[2], temp_parsed_request.hostname, sizeof(temp_parsed_request.hostname)) != 0)
    {
        regfree(&regex);
        return -1;
    }

    strcpy(temp_parsed_request.path, "/");
    if (matches[3].rm_so >= 0 && copy_match(request, matches[3], temp_parsed_request.path, sizeof(temp_parsed_request.path)) != 0) {
        regfree(&regex);
        return -1;
    }

    *parsed_request = temp_parsed_request;
    printf("%s %s %s", parsed_request->hostname, parsed_request->method, parsed_request->path);
    return 0;
}