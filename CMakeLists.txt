cmake_minimum_required(VERSION 3.20)

project(GameIO LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenSSL REQUIRED)
find_package(Threads REQUIRED)
find_package(nlohmann_json REQUIRED)

add_executable(server
    src/main.cpp

    src/net/server.cpp
    src/net/http.cpp
    src/net/websocket.cpp

    src/game/server.cpp
    src/game/game_state.cpp
    src/game/game_manager.cpp
    src/game/actor.cpp
    src/game/player/player.cpp
)

target_include_directories(server PRIVATE
    src/net
    src/game
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(server PRIVATE
    OpenSSL::Crypto
    Threads::Threads
    nlohmann_json::nlohmann_json
)

target_compile_options(server PRIVATE
    -Wall -Wextra -Werror
)
