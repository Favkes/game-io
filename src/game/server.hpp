#pragma once 

#include "game/game_state.hpp"
#include "game/actor.hpp"

#include <memory> // std::shared_ptr, std::make_shared
#include <vector>
#include <mutex>
#include <chrono> // precise clock


namespace game {
    constexpr int TPS = 20;
    constexpr auto TICK_DURATION = std::chrono::microseconds(1000000 / TPS);
    constexpr int MAX_ACTIONS_PER_ACTOR_PER_TICK = 20;

    class GameServer {
    public:
        game::GameState gameState;
        bool running = true;

        GameServer();
        int tick();

        std::shared_ptr<game::Actor> createPlayerActor(int eventFd);
        void erasePlayerActor(std::shared_ptr<game::Actor>);

        std::shared_ptr<game::Actor> registerConnection(int eventFd);
        void unregisterConnection(const std::shared_ptr<game::Actor>& actor);
    
    private:
        std::vector<std::shared_ptr<game::Actor>> playerActors;
        std::mutex playerActorsMutex;
    };
    int runServer(GameServer& gameServer);
}