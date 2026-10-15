#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <string.h>
#include <arpa/inet.h>
#include <stdlib.h>
#include <fcntl.h> // for open
#include <unistd.h> // for close
#include<pthread.h>

void * clientThread(void *arg)
{
    printf("In thread\n");

    pthread_exit(NULL);
}

int main(){
    char buffer[256];
    int clientSocket;
    struct sockaddr_in serverAddr;
    memset(&serverAddr, 0, sizeof serverAddr);

    socklen_t addr_size;

    // Create the socket. 
    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    //Configure settings of the server address
    serverAddr.sin_family = AF_INET;
    int port = 1100;
    serverAddr.sin_port = htons(port);
    serverAddr.sin_addr.s_addr = inet_addr("127.0.0.1");

    //Connect the socket to the server using the address
    addr_size = sizeof serverAddr;
    connect(clientSocket, (struct sockaddr *) &serverAddr, addr_size);

    int n;
    char message_outgoing[256];
    char message_incoming[256];

    while (1) {
        // out
        bzero(message_outgoing, sizeof message_outgoing);
        printf("message > ");
        scanf("%s", message_outgoing);
        if( send(clientSocket, message_outgoing, strlen(message_outgoing), 0) < 0) {
            printf("Send failed\n");
        }

        // in
        bzero(message_incoming, sizeof message_incoming);
        n = recv(clientSocket, message_incoming, sizeof message_incoming, 0);
        printf("server: %s\n", message_incoming);
    }

    leave:
        close(clientSocket);

    return 0;
}
