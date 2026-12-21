#include "Core/Architecture/Settings.hpp"
#include <vector>

struct HeightMap2D {
    static constexpr uint32_t SIZE = 1024; //BLOCKS_LENGTH;
    std::vector<float32_t> height;
    std::vector<float32_t> slope;
    std::vector<float32_t> moisture;
    std::vector<float32_t> waterFlow;
    std::vector<uint8_t> biomeId;
    std::vector<uint8_t> surfaceType;

    HeightMap2D() {
        height.resize(SIZE * SIZE);
        slope.resize(SIZE * SIZE);
        moisture.resize(SIZE * SIZE);
        waterFlow.resize(SIZE * SIZE);
        biomeId.resize(SIZE * SIZE);
        surfaceType.resize(SIZE * SIZE);
    }
};

