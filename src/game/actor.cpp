#include "actor.hpp"

// #include <utility> // std::move for strings


game::Actor::Actor(std::uint64_t playerId, int eventFd) 
: playerId(playerId), 
  eventFd(eventFd) 
{}

// Enqueues client payload received on the websocket connection to be further handled inside server logic.
void game::Actor::enqueueAction(std::string clientPayload) {
    std::lock_guard<std::mutex> lock(actionsMutex);
    playerActionsQ.push(
        game::Actor::parseClientJSON(clientPayload)
    );
}

// Parses client payload into json object structure
json game::Actor::parseClientJSON(std::string clientPayload) {
    json data = json::parse(clientPayload);
    return data;
}

std::optional<json> game::Actor::popAction() {
    std::lock_guard<std::mutex> lock(actionsMutex);
    if (playerActionsQ.empty()) {
        return std::nullopt;
    } else {
        auto action = playerActionsQ.front();
        playerActionsQ.pop();
        return action;
    }
}

std::uint64_t game::Actor::getPlayerId() {
    return playerId;
}