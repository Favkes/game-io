#include "websocket.hpp"
#include "game/server.hpp"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <string>
#include <sys/socket.h>
#include <openssl/evp.h> // SHA-1
#include <poll.h> // multiplex ws conn
#include <sys/eventfd.h> // flag files
#include <unistd.h> // close(), read(), write()


constexpr size_t CLIENT_WS_MESSAGE_BUFFER_SIZE = 512;
constexpr size_t CLIENT_WS_MAX_PAYLOAD_SIZE = 65536;    // 64KiB


// NOTE: This entire function was written by ChatGPT and NOT reviewed
std::string calculateWebSocketAccept(const std::string& ws_key) {
    // add 258EAFA5-E914-47DA-95CA-C5AB0DC85B11
    // calculate SHA-1
    // encode in base64 (20 bytes of the hash)

    const std::string input = ws_key + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";

    unsigned char hash[EVP_MAX_MD_SIZE];
    unsigned int hash_size = 0;

    if (EVP_Digest(input.data(), input.size(), hash, &hash_size,
                    EVP_sha1(), nullptr) != 1 || hash_size != 20) {
        return {};
    }

    unsigned char encoded[29]; // 28 Base64 digits + '\0'
    const int size = EVP_EncodeBlock(encoded, hash, 20);

    return std::string(reinterpret_cast<const char*>(encoded), size);
}


void handleWebSocket(int clientSocket, game::GameServer& gameServer) {
    char incoming_buffer[CLIENT_WS_MESSAGE_BUFFER_SIZE];

    int actorEventFd = eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC);
    if (actorEventFd == -1) {
        std::cerr << clientSocket << " encountered unexpected error creating actorEventFd, leaving.\n";
        return;
    }

    auto actor = gameServer.registerConnection(actorEventFd);
    if (!actor) {
        close(actorEventFd);
        std::cerr << "\n";
        return;
    }

    pollfd fds[2] = {
        {clientSocket, POLLIN, 0},
        {actorEventFd, POLLIN, 0}
    };


    uint8_t FIN, OPCODE, MASKED, PAYLOAD_LEN;
    std::string incoming_total;

    bool header2B_unprocessed = true,
         headerPayloadSize_unprocessed = true;

    size_t payload_size_B_len;
    uint64_t payload_size;
    size_t mask_offset, payload_offset;
    char mask_value[4];

    bool running = true;

    while (running) {
        int ready = poll(fds, 2, -1);  // -1 for no time limit
        if (ready < 0) {
            if (errno == EINTR) continue; // if interrupted by signal -> continue listening
            std::cerr << clientSocket << " encountered unexpected poll error. Breaking websocket loop.\n";
            break;
        }

        // incoming client packet
        if (fds[0].revents & POLLIN) {
            ssize_t n = recv(clientSocket, incoming_buffer, sizeof incoming_buffer, 0);
            if (n < 0) {
                // fprintf(stderr, "%d encountered an error %d, disconnecting gracefully.\n", clientSocket, n);
                std::cerr << clientSocket << " encountered an error " << n << ", diconnecting gracefully.\n";
                break;
            }
            if (n == 0) {
                printf("%d left.\n", clientSocket);
                break;
            }
            incoming_total.append(incoming_buffer, n);

            while (incoming_total.size() && running) {
                if (header2B_unprocessed) {
                    // if first 2 bytes of header not through -> wait for them
                    if (incoming_total.size() < 2) break;

                    // take apart first 2 bytes of header
                    uint8_t byte0 = static_cast<uint8_t>(incoming_total[0]);
                    uint8_t byte1 = static_cast<uint8_t>(incoming_total[1]);

                    // structure: [ FXXX OOOO | MPPP PPPP ]
                    FIN         = (byte0 >> 7) & 0x01;
                    OPCODE      =  byte0       & 0x0F;
                    MASKED      = (byte1 >> 7) & 0x01;
                    PAYLOAD_LEN =  byte1       & 0x7F;

                    // OPCODE: 0x01-text, 0x02-bin, 0x08-close, 0x09-ping, 0x0A-pong

                    if (!MASKED) {
                        std::cout << clientSocket << " attempted sending unmasked payload and was disconnected.\n";
                        running = false;
                        break;
                    }

                    payload_size_B_len = 0;
                    if (PAYLOAD_LEN == 126) {
                        payload_size_B_len = 2;
                    } else if (PAYLOAD_LEN == 127) {
                        payload_size_B_len = 8;
                    }

                    header2B_unprocessed = false;

                    mask_offset = 2 + payload_size_B_len;
                    payload_offset = 2 + payload_size_B_len + (MASKED ? 4 : 0);
                }

                if (headerPayloadSize_unprocessed) {
                    // if required rest of header not through -> wait for it
                    if (incoming_total.size() < 2 + payload_size_B_len + (MASKED ? 4 : 0)) break;

                    // load the rest of the payload size bytes into the `payload_size` value
                    payload_size = payload_size_B_len ? 0 : PAYLOAD_LEN;
                    for (size_t i=0; i<payload_size_B_len; i++) {
                        payload_size = (payload_size << 8) | static_cast<uint8_t>(incoming_total[2 + i]);
                    }

                    // drop connection if client declares too large payload
                    if (CLIENT_WS_MAX_PAYLOAD_SIZE < payload_size) {
                        std::cout << clientSocket << " attempted sending payload of size " << payload_size << " and was disconnected.\n";
                        running = false;
                        break;
                    }

                    // load the mask if it exists
                    if (MASKED) {
                        for (size_t i=0; i<4; i++) {
                            mask_value[i] = incoming_total[mask_offset + i];
                        }
                    }

                    headerPayloadSize_unprocessed = false;
                }


                // if required rest of payload not through -> wait for it
                if (incoming_total.size() < payload_offset + payload_size) break;

                // unmask the whole payload
                for (size_t i=0; i<payload_size; i++) {
                    incoming_total[payload_offset + i] ^= mask_value[i % 4];
                }

                // process the payload 
                if (FIN && OPCODE == 0x01) {
                    // pass to gameserver logic
                    actor->enqueueAction(
                        incoming_total.substr(payload_offset, payload_size)
                    );
                }

                // handle graceful conn close
                if (FIN && OPCODE == 0x08) {
                    // [Fx1 RSVx3 OPCODEx4 | MASKx1 LENGTHx7 ]
                    unsigned char frame_base[] = {0b1'000'1000, 0b0'0000000};

                    std::string frame;
                    frame.push_back(static_cast<char>(frame_base[0]));
                    frame.push_back(static_cast<char>(payload_size));
                    frame.append(incoming_total, payload_offset, payload_size);
                    send(clientSocket, frame.data(), frame.size(), MSG_NOSIGNAL);

                    running = false;
                    break;
                }

                // set up for next packet
                incoming_total.erase(0, payload_offset + payload_size);
                header2B_unprocessed = true;
                headerPayloadSize_unprocessed = true;
            }
        }

        // outgoing game state packet
        if (fds[1].revents & POLLIN) {
            // TODO
        }
    }

    // graceful exit
    gameServer.unregisterConnection(actor);
    close(actorEventFd);
}
