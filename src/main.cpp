#include "net/server.hpp"
#include "game/server.hpp"
#include <thread>
#include <functional> // for std::ref() to pass references instead of copies to threads


int main() {
    game::GameServer gameServer{};

    std::thread serverNetThread(net::runServer, std::ref(gameServer));
    std::thread serverGameThread(game::runServer, std::ref(gameServer));

    serverNetThread.join();
    serverGameThread.join();
}
