#include<stdio.h>
#include<stdlib.h>
#include<sys/socket.h>
#include<netinet/in.h>
#include<string.h>
#include <arpa/inet.h>
#include <fcntl.h> 
#include <unistd.h> 
#include<pthread.h>
//gcc program.c -lpthread -Wall -o outfile Remember to link pthread bib

char client_message[256];
char buffer[256];

void * socketThread(void *arg)
{
    int newSocket = *((int *)arg);
    char client_message_local[256];
    // char message_out[256];
    int n;

    while (1) {
        // in
        bzero(client_message_local, sizeof client_message_local);
        
        n = recv(newSocket, client_message_local, sizeof client_message_local, 0);
        printf("%d: %s\n", newSocket, client_message_local);

        if (send(newSocket, client_message_local, strlen(client_message_local), 0) < 0) {
            printf("Send to %d failed.\n", newSocket);
        }
    }

    close(newSocket);
    pthread_exit(NULL);
}

int main(){
    int serverSocket, newSocket;
    struct sockaddr_in serverAddr;
    memset(&serverAddr, 0, sizeof serverAddr);

    struct sockaddr_storage serverStorage;
    socklen_t addr_size;

    //Create the socket. 
    serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    int port = 1100;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);
    serverAddr.sin_addr.s_addr = htonl(INADDR_ANY);

    //Bind the address struct to the socket 
    if (bind(serverSocket, (struct sockaddr *) &serverAddr, sizeof(serverAddr))) {
        perror("Cannot bind : ");
        goto leave;
    }

    if(listen(serverSocket,10)==0)
        printf("Listening\n");
    else {
        perror("Error : ");
        goto leave;
    }

    pthread_t thread_id;

    while (2137)
    {
        // Accept call creates a new socket for the incoming connection
        addr_size = sizeof serverStorage;
        newSocket = accept(
            serverSocket, 
            (struct sockaddr *) &serverStorage, 
            &addr_size
        );

        if( pthread_create(&thread_id, NULL, socketThread, &newSocket) != 0 )
            printf("Failed to create thread\n");

        pthread_detach(thread_id);
        //pthread_join(TODO);?
    }

    leave:
        close(serverSocket);
        exit(EXIT_FAILURE);
    return 0;
}
