#include "game/server.hpp"
#include "game/game_manager.hpp"

#include <sys/eventfd.h>
#include <iostream>
#include <thread> // sleep_until


namespace game {
    GameServer::GameServer() {
        GameState gameState{};
    }

    int GameServer::tick() {
        // for actor in actors process inputs (Round Robin)
        int actioncount = 0;
        for (int i = 0; i < MAX_ACTIONS_PER_ACTOR_PER_TICK; i++) {
            bool all_empty = true;
            for (auto actor : playerActors) {
                auto action = actor->popAction();

                if (action.has_value()) {
                    actioncount++;
                    // ...
                    all_empty = false;
                    std::cout << "Now handling '" << action << "' action.\n";
                }
            }
            // break early if nothing to do
            if (all_empty) break;
        }
        if (actioncount) {
            std::cout << "---------------------\n";
        }
        // world physics step
        // collision resolutions
        // publishing snapshots
        
        return 0;
    }

    // Creates a new Player Actor instance in GameServer (along with its new Player instance in GameState), and returns that instance.
    std::shared_ptr<game::Actor> GameServer::createPlayerActor(int eventFd) {
        // create Player in gamestate, grab it's id
        std::uint64_t playerId = game::createPlayer(gameState);

        // create new Actor linked to Player by id and socket thread by Fd, return it's shared_ptr
        return std::make_shared<game::Actor>(playerId, eventFd);
    }


    void GameServer::erasePlayerActor(std::shared_ptr<game::Actor> actor) {
        std::lock_guard<std::mutex> lock(playerActorsMutex);
        // playerActors.erase(remove(playerActors.begin(), playerActors.end(), actor), playerActors.end());
        std::erase(playerActors, actor); // cpp20+
    }

    // Initiates a new player connection.
    std::shared_ptr<game::Actor> GameServer::registerConnection(int eventFd) {
        auto actor = createPlayerActor(eventFd);

        std::lock_guard<std::mutex> lock(playerActorsMutex);
        playerActors.push_back(actor);

        return actor;
    }


    void GameServer::unregisterConnection(const std::shared_ptr<game::Actor>& actor) {
        std::lock_guard<std::mutex> lock(playerActorsMutex);

        // remove Player instance
        game::erasePlayer(gameState, actor->getPlayerId());

        // remove Actor instance
        erasePlayerActor(actor);
    }


    int runServer(GameServer& gameServer) {
        while (gameServer.running) {
            auto tickStart = std::chrono::steady_clock::now();

            if (int code = gameServer.tick(); code != 0) {
                std::cerr << "Gameserver encountered an error: '" << code << "', aborting.\n";
            }

            std::this_thread::sleep_until(tickStart + TICK_DURATION);
        }
        return 0;
    }
}
