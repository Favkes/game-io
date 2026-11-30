#include "server.hpp"
#include "net/http.hpp"
#include "net/websocket.hpp"
#include "game/server.hpp"

#include <cstdio>
#include <cstring>
#include <map>
#include <sstream>  // loading files as strings
#include <string>

#include <sys/socket.h>
#include <unistd.h>
#include <thread>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <cstdlib>


constexpr size_t CLIENT_MESSAGE_BUFFER_SIZE = 512;


static void socketThread(int clientSocket, game::GameServer& gameServer)
{
    char incoming_buffer[CLIENT_MESSAGE_BUFFER_SIZE];
    int n;

    std::string incoming_total;



    while (1) {
        // in
        // bzero(incoming_buffer, sizeof incoming_buffer);
        
        n = recv(clientSocket, incoming_buffer, sizeof incoming_buffer, 0);
        if (n < 0) {
            fprintf(stderr, "%d encountered an error %d, disconnecting gracefully.\n", clientSocket, n);
            break;
        }
        if (n == 0) {
            printf("%d left.\n", clientSocket);
            break;
        }

        incoming_total.append(incoming_buffer, n);
        
        auto header_eof = incoming_total.find("\r\n\r\n");
        if (header_eof == std::string::npos) {
            continue;
        }

        std::string packet_content = incoming_total.substr(0, header_eof + 4);
        incoming_total = incoming_total.substr(header_eof + 4);

        printf("%d said: %s\n", clientSocket, packet_content.c_str());


        auto first_line = packet_content.substr(0, packet_content.find("\r\n"));
        std::istringstream line(first_line);

        std::string method, path, version;
        if (!(line >> method >> path >> version)) {
            if (send_response(
                    clientSocket,
                    HttpResponse{
                        .body = "Invalid request",
                        .content_type = "text/plain; charset=utf-8",
                        .status = "400 Bad Request"
                    }
                ) < 0) {
                printf("Send to %d failed.\n", clientSocket);
            }
            fprintf(stderr, "Invalid request, closing connection.\n");
            break;
        }
        // method == "GET", path == "/", version == "HTTP/1.1" (for example)



        // parse headers
        std::map<std::string, std::string> headers = {};
        auto headers_str = packet_content.substr(packet_content.find("\r\n") + 2);
        char* state = nullptr;
        for (char* token = strtok_r(headers_str.data(), "\r\n", &state);
             token != nullptr;
             token = strtok_r(nullptr, "\r\n", &state)) {
            std::string line = std::string(token);

            if (const auto splitter = line.find(":"); 
                splitter != std::string::npos) { // headers
                
                std::string key = line.substr(0, splitter);
                std::string val = line.substr(splitter + 1);
                if (val.starts_with(" ")) val = val.substr(1);

                headers[key] = val;
                // printf(">>%s: %s<\n", key.data(), val.data());
            }
            else {  // not headers
            }

        }



        HttpResponse response;

        if (method == "GET") {
            if (path == "/ws") {
                const auto connection = isGETConnectionUpgrade(headers);
                const auto ws_key = map_get(headers, "Sec-WebSocket-Key");
                const auto ws_ver = map_get(headers, "Sec-WebSocket-Version");
                const auto upgrade = map_get(headers, "Upgrade");
                
                if (
                       version == "HTTP/1.1" 
                    && connection 
                    && upgrade 
                    && *upgrade == "websocket" && ws_ver == "13" 
                    && ws_key
                ) {
                    // puts("Rozpoznano próbę websocket.");
                    const auto accept = calculateWebSocketAccept(*ws_key);

                    if (!accept.empty()) {
                        response.status = "101 Switching Protocols";
                        response.additional_headers["Upgrade"] = "websocket";
                        response.additional_headers["Connection"] = "Upgrade";
                        response.additional_headers["Sec-WebSocket-Accept"] = accept;
                    }
                }
            }
            else {
                response = handleGet(path);
            }
        }
        else {
            response.body = "Method Not Allowed";
            response.status = "405 Method Not Allowed";
            response.additional_headers["Allow"] = "GET";

            fprintf(stderr, "HTTP request method \"%s\" is not supported. Closing connection.\n", method.c_str());
        }


        if (send_response(clientSocket, response) < 0) {
            printf("Send to %d failed.\n", clientSocket);
        }
        else if (response.status == "101 Switching Protocols") {
            handleWebSocket(clientSocket, std::ref(gameServer));
        }

        break;
    }

    close(clientSocket);
    // pthread_exit(NULL); // supposedly not required
}


namespace net {
int runServer(game::GameServer& gameServer) {
    int serverSocket, newSocket;
    struct sockaddr_in serverAddr;
    memset(&serverAddr, 0, sizeof serverAddr);

    struct sockaddr_storage serverStorage;
    socklen_t addr_size;

    //Create the socket. 
    serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    int port = 1101;

    int reuse = 1;
    if (setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof reuse) == -1) {
        perror("setsockopt : ");
        goto leave;
    }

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

    // pthread_t thread_id;

    while (2137)
    {
        // Accept call creates a new socket for the incoming connection
        addr_size = sizeof serverStorage;
        newSocket = accept(
            serverSocket, 
            (struct sockaddr *) &serverStorage, 
            &addr_size
        );

        std::thread worker(socketThread, newSocket, std::ref(gameServer));
        worker.detach();
    }

    leave:
        close(serverSocket);
        // TODO: make the server thread return an exit code instead of killing the whole process
        exit(EXIT_FAILURE);
    return 0;
}
}
