#pragma once

typedef unsigned char uint8_t;
typedef unsigned short uint16_t;
typedef unsigned int uint32_t;

typedef signed char int8_t;
typedef signed short int16_t;
typedef signed int int32_t;

typedef float float32_t;
typedef double float64_t;
typedef long double float80_t;

constexpr uint32_t highestBitIndex(uint32_t x) {
    uint32_t r = 0;
    if (x >= (1U << 16)) { x >>= 16; r += 16; }
    if (x >= (1U << 8))  { x >>= 8;  r += 8;  }
    if (x >= (1U << 4))  { x >>= 4;  r += 4;  }
    if (x >= (1U << 2))  { x >>= 2;  r += 2;  }
    if (x >= (1U << 1))  {           r += 1;  }
    return r;
}

constexpr uint32_t sqrt2pow(uint32_t x) {
    return x >> (highestBitIndex(x) >> 1);
}

constexpr uint32_t BLOCKS_WIDTH = 128; //1024;
constexpr uint32_t BLOCKS_LENGTH = 128; //1024;
constexpr uint32_t BLOCKS_HEIGHT = 64; //256;
constexpr uint32_t MAX_LIGHTS = 64;

constexpr uint32_t WORLD_TEXTURE_SIDE = sqrt2pow(BLOCKS_HEIGHT * BLOCKS_LENGTH * BLOCKS_WIDTH);
static_assert(WORLD_TEXTURE_SIDE * WORLD_TEXTURE_SIDE == BLOCKS_HEIGHT * BLOCKS_LENGTH * BLOCKS_WIDTH);

