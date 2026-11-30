#include "game_manager.hpp"


// Creates a new Player instance in GameState, and returns its `id`.
std::uint64_t game::createPlayer(game::GameState& gameState) {
    std::lock_guard<std::mutex> lock(gameState.playersMutex);
    game::Player player{};
    gameState.players.insert({player.id, player});
    return player.id;
}

int game::erasePlayer(game::GameState& gameState, std::uint64_t playerId) {
    std::lock_guard<std::mutex> lock(gameState.playersMutex);
    return gameState.players.erase(playerId) == 1 ? 0 : -1;
}
