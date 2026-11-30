#pragma once

#include <cstdint> // uint64_t
#include <queue>
#include <string>
#include <mutex>
#include <nlohmann/json.hpp>
#include <optional>


using json = nlohmann::json;


namespace game {
    class Actor {
    public:
        Actor(std::uint64_t playerId, int eventFd);
        void enqueueAction(std::string clientPayload);
        std::optional<json> popAction();
        std::uint64_t getPlayerId();

    private:
        std::uint64_t playerId;
        int eventFd;

        std::queue<json> playerActionsQ;
        std::mutex actionsMutex;

        json parseClientJSON(std::string clientPayload);
    };
}
