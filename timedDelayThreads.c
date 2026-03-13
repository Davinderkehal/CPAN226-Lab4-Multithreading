/*
Author: Davinder Kehal
Course: CPAN226
Lab 4: Multithreading and Network Concurrency
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#define sleep(x) Sleep(1000 * (x))
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <arpa/inet.h>
#define SOCKET int
#define INVALID_SOCKET -1
#define SOCKET_ERROR -1
#endif

#define PORT 8080

typedef struct {
    SOCKET client_socket;
    int client_id;
} ClientData;

void* handle_client(void* arg) {
    ClientData* data = (ClientData*)arg;
    SOCKET client_socket = data->client_socket;
    int client_id = data->client_id;

    char *message = "HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nContent-Length: 13\r\nConnection: close\r\n\r\nHello Client!";

    printf("[Server] Handling client %d in a new thread...\n", client_id);
    printf("[Server] Processing request for 5 seconds...\n");

    sleep(5);

    send(client_socket, message, (int)strlen(message), 0);
    printf("[Server] Response sent to client %d. Closing connection.\n", client_id);

#ifdef _WIN32
    closesocket(client_socket);
#else
    close(client_socket);
#endif

    free(data);
    return NULL;
}

int main() {
#ifdef _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        printf("WSAStartup failed.\n");
        return 1;
    }
#endif

    SOCKET server_socket, client_socket;
    struct sockaddr_in server_addr, client_addr;
    int client_count = 0;

#ifdef _WIN32
    int addr_len = sizeof(client_addr);
#else
    socklen_t addr_len = sizeof(client_addr);
#endif

    server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket == INVALID_SOCKET) {
        printf("Failed to create socket.\n");
        return 1;
    }

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    if (bind(server_socket, (struct sockaddr *)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        printf("Bind failed.\n");
        return 1;
    }

    if (listen(server_socket, 5) == SOCKET_ERROR) {
        printf("Listen failed.\n");
        return 1;
    }

    printf("Server listening on port %d...\n", PORT);
    printf("NOTE: This server is MULTITHREADED. It can handle multiple clients concurrently.\n\n");

    while (1) {
        client_socket = accept(server_socket, (struct sockaddr *)&client_addr, &addr_len);

        if (client_socket != INVALID_SOCKET) {
            client_count++;

            ClientData* data = malloc(sizeof(ClientData));
            if (data == NULL) {
                printf("Memory allocation failed.\n");
#ifdef _WIN32
                closesocket(client_socket);
#else
                close(client_socket);
#endif
                continue;
            }

            data->client_socket = client_socket;
            data->client_id = client_count;

            pthread_t thread_id;
            if (pthread_create(&thread_id, NULL, handle_client, data) != 0) {
                printf("Failed to create thread for client %d.\n", client_count);
#ifdef _WIN32
                closesocket(client_socket);
#else
                close(client_socket);
#endif
                free(data);
                continue;
            }

            pthread_detach(thread_id);
        }
    }

#ifdef _WIN32
    closesocket(server_socket);
    WSACleanup();
#else
    close(server_socket);
#endif

    return 0;
}