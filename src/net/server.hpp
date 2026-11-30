#pragma once


// forward declaration
namespace game {
    class GameServer;
}

namespace net {
    int runServer(game::GameServer& gameServer);
}
