#include<stdio.h>
#include<stdlib.h>
#include<sys/socket.h>
#include<netinet/in.h>
#include<string.h>
#include <arpa/inet.h>
#include <fcntl.h> 
#include <unistd.h> 
#include<pthread.h>

#include <thread>
#include <string>
#include <iostream>
#include <format>   // format()
#include <string_view>
#include <sstream>  // loading files as strings
#include <fstream>  // loading files as strings
#include <bits/stdc++.h> // strtok()
#include <vector>
#include <filesystem> // paths logic
#include <algorithm> // any_of(), find()
#include <map>
//gcc program.c -lpthread -Wall -o outfile Remember to link pthread bib


#define CLIENT_MESSAGE_SIZE 512
char client_message[CLIENT_MESSAGE_SIZE];
// char buffer[256];


namespace fs = std::filesystem;
const fs::path ROOT_DIR = fs::canonical("public");
const std::map<std::string, std::string> MIME_TYPES{
    {".html", "text/html; charset=utf-8"},
    {".css", "text/css"},
    {".json", "application/json"},
    {".gif", "image/gif"},
    {".png", "image/png"},
    {".jpg", "image/jpeg"},
    {".jpeg", "image/jpeg"}
};


bool isExtensionLegal(std::string ext) {
    const auto it = MIME_TYPES.find(ext);
    return (it != MIME_TYPES.end());
}
std::optional<std::string> getExtensionMIMEType(std::string ext) {
    const auto it = MIME_TYPES.find(ext);
    if (it == MIME_TYPES.end()) {
        return std::nullopt;
    }
    return it->second;
}



std::optional<std::string> getFileContents(fs::path path) {
    std::ifstream t(path.string());
    if (!t) return std::nullopt;

    std::stringstream buffer;
    buffer << t.rdbuf();
    return buffer.str();
}

struct HttpResponse {
    std::string body = "";
    std::string content_type = "text/html; charset=utf-8";

    std::string status = "404 Not Found";
    std::map<std::string, std::string> additional_headers = {};
};

HttpResponse handleGet(std::string path_str) {
    const bool has_bad_byte = std::any_of(
        path_str.begin(), path_str.end(),
        [](unsigned char c) { return c <= 0x20 || c == 0x7F; }
    );
    if (
        !path_str.starts_with("/") || 
        path_str.starts_with("//") || 
        path_str.find("\\") != std::string::npos || 
        has_bad_byte
    ) {
        return HttpResponse{
            .status = "400 Bad Request"
        };
    }

    fs::path relpath = ROOT_DIR / fs::path(path_str).relative_path();

    // make sure the path does not escape ROOT_DIR
    std::error_code ec;
    const fs::path resolved = fs::canonical(relpath, ec);
    if (ec) return {};
    const auto relative = resolved.lexically_relative(ROOT_DIR);
    if (relative.empty() || *relative.begin() == "..") {
        return {};
    }

    if (fs::is_regular_file(resolved)) { // handle file fetch
        if (auto content_type = getExtensionMIMEType(resolved.extension().string())) {
            if (auto body = getFileContents(resolved)) {
                return HttpResponse{
                    .body = *body,
                    .content_type = *content_type,
                    .status = "200 OK"
                };
            }
            // couldn't open file stream -> nullopt
        }
        return {};
    }

    else if (fs::is_directory(resolved)) { // handle directory fetch
        if (!path_str.ends_with("/")) {
            return HttpResponse{
                .body = "",
                .status = "302 Found",
                .additional_headers = {{"Location", path_str + "/"}}
            };
        }
        // see if there's an index.html
        fs::path index_path = resolved / fs::path("index.html");
        if (fs::is_regular_file(index_path)) {
            auto content_type = getExtensionMIMEType(index_path.extension().string());
            if (auto body = getFileContents(index_path); body && content_type) {
                return HttpResponse{
                    .body = *body,
                    .content_type = *content_type,
                    .status = "200 OK"
                };
            }
            // couldn't open file stream or file not in legal MIME types -> nullopt
        }
        // if no index.html in that directory -> fetch nothing
        return {};
    }

    else { // handle nothing to serve
        return {};
    }
}


int send_response(
    int socket,
    HttpResponse response
) {
    std::string additional_headers = "";
    for (auto header : response.additional_headers) {
        additional_headers += std::format("{}: {}\r\n", header.first, header.second);
    }

    std::string outgoing_packet = std::format(
        "HTTP/1.1 {}\r\n"
        "Connection: close\r\n"
        "{}"
        "Content-Type: {}\r\n"
        "Content-Length: {}\r\n"
        "\r\n"
        "{}",

        response.status,
        additional_headers,
        response.content_type,
        response.body.size(), 
        response.body
    );
    return send(socket, outgoing_packet.c_str(), outgoing_packet.size(), 0);
}



void socketThread(int clientSocket)
{
    // int newSocket = *((int *)arg);
    char incoming_buffer[CLIENT_MESSAGE_SIZE];
    // char message_out[256];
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


        HttpResponse response;

        if (method == "GET") {
            response = handleGet(path);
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
        break;
    }

    close(clientSocket);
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

        std::thread worker(socketThread, newSocket);
        worker.detach();

        // if( pthread_create(&thread_id, NULL, socketThread, &newSocket) != 0 )
        //     printf("Failed to create thread\n");

        // pthread_detach(thread_id);
        //pthread_join(TODO);?
    }

    leave:
        close(serverSocket);
        exit(EXIT_FAILURE);
    return 0;
}
