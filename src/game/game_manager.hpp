#pragma once

#include "game/actor.hpp"
#include "game/server.hpp"
#include "game/game_state.hpp"

#include <cstdint> // uint64_t
#include <memory> // std::shared_ptr, std::make_shared


namespace game {
    std::uint64_t createPlayer(game::GameState& gameState);
    int erasePlayer(game::GameState& gameState, std::uint64_t playerId);

    // std::shared_ptr<game::Actor> createPlayerActor(game::GameServer& gameServer, int eventFd);
    // int erasePlayerActor(game::GameState& gameState, std::shared_ptr<game::Actor>);
}
