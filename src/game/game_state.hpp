#pragma once

#include <unordered_map>
#include <cstdint> // uint64_t
#include "player/player.hpp"
#include <mutex>


namespace game {
    class GameState {
    public:
        std::unordered_map<std::uint64_t, game::Player> players;
        std::mutex playersMutex;
    };
}
