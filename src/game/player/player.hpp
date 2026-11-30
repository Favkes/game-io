#pragma once

#include <cstdint> // uint64_t


namespace game {
    class Player {
    public:
        std::uint64_t id;
        float pos_x = 0;
        float pos_y = 0;
    };
}
