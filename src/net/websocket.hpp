#pragma once

#include <string>


// forward declaration
namespace game {
    class GameServer;
}


std::string calculateWebSocketAccept(const std::string& ws_key);
void handleWebSocket(int clientSocket, game::GameServer& gameServer);