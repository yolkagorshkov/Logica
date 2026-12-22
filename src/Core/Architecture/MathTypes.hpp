#pragma once
#include <cstddef>
#include <cmath>
#include <string_view>
#include "Core/Architecture/Settings.hpp"
#include <SFML/Graphics.hpp>


class vec3i {
public:
    int32_t x, y, z;
    vec3i(int32_t _x, int32_t _y, int32_t _z) : x(_x), y(_y), z(_z) {}
    vec3i operator+(const vec3i& other) {
        return vec3i(this->x + other.x, this->y + other.y, this->z + other.z);
    }
    vec3i operator-(const vec3i& other) const {
        return vec3i(this->x - other.x, this->y - other.y, this->z - other.z);
    }
    vec3i operator*(const int32_t& scalar) const {
        return vec3i(scalar * this->x, scalar * this->y, scalar * this->z);
    }

    vec3i& operator+=(const vec3i& other) {
        (*this) = (*this) + other;
        return (*this);
    }
    vec3i& operator-=(const vec3i& other) {
        (*this) = (*this) - other;
        return (*this);
    }
    vec3i& operator*=(const uint32_t& scalar) {
        (*this) = (*this) * scalar;
        return (*this);
    }
    
    bool operator==(const vec3i& other) const {
        return (this->x == other.x) && (this->y == other.y) && (this->z == other.z);
    }
    bool operator!=(const vec3i& other) const {
        return (this->x != other.x) || (this->y != other.y) || (this->z != other.z);
    }

    operator sf::Glsl::Ivec3() const {
        return {x, y, z};
    }

};

struct Vec3iHash { // хитрый ксор хэш | нужно дополнительно проверить энтропию, но это потом
    std::size_t operator()(const vec3i& v) const noexcept {
        return (static_cast<size_t>(v.x) * 73856093u) ^
               (static_cast<size_t>(v.y) * 19349663u) ^
               (static_cast<size_t>(v.z) * 83492791u);
    }
};

inline uint32_t dot(const vec3i& v1, const vec3i& v2) {
    return v1.x * v2.x + v1.y * v2.y + v1.z * v2.z;
}

inline vec3i cross(const vec3i& v1, const vec3i& v2) {
    return vec3i(v1.y * v2.z - v1.z * v2.y,
                 v1.z * v2.x - v1.x * v2.z,
                 v1.x * v2.y - v1.y * v2.x);
}



class vec3f {
public:
    float32_t x, y, z;
    vec3f(const vec3f& other) {
        x = other.x;
        y = other.y;
        z = other.z;
    }
    vec3f(float32_t _x, float32_t _y, float32_t _z) : x(_x), y(_y), z(_z) {}
    vec3f operator+(const vec3f& other) const {
        return vec3f(this->x + other.x, this->y + other.y, this->z + other.z);
    }
    vec3f operator-(const vec3f& other) const {
        return vec3f(this->x - other.x, this->y - other.y, this->z - other.z);
    }
    vec3f operator*(const float32_t& scalar) const {
        return vec3f(scalar * this->x, scalar * this->y, scalar * this->z);
    }

    vec3f& operator+=(const vec3f& other) {
        (*this) = (*this) + other;
        return (*this);
    }
    vec3f& operator-=(const vec3f& other) {
        (*this) = (*this) - other;
        return (*this);
    }
    vec3f& operator*=(const float32_t& scalar) {
        (*this) = (*this) * scalar;
        return (*this);
    }

    vec3f normalize() const;

    operator sf::Glsl::Vec3() const {
        return {x, y, z};
    }
};

inline float32_t dot(const vec3f& v1, const vec3f& v2) {
    return v1.x * v2.x + v1.y * v2.y + v1.z * v2.z;
}

inline float32_t abssq(const vec3f& v) {
    return dot(v, v);
}

inline float32_t abs(const vec3f& v) {
    return std::sqrt(dot(v, v));
}

inline vec3f vec3f::normalize() const {
    float32_t len = abs(*this);
    if (len == 0.0f) return {0.0f, 0.0f, 0.0f};
    float32_t invLen = 1.0f / len;
    return {x * invLen, y * invLen, z * invLen};
}

inline vec3f cross(const vec3f& v1, const vec3f& v2) {
    return vec3f(v1.y * v2.z - v1.z * v2.y,
                 v1.z * v2.x - v1.x * v2.z,
                 v1.x * v2.y - v1.y * v2.x);
}


enum Direction : uint8_t {
    N = 0b00000001,
    S = 0b00000010,
    W = 0b00000100,
    E = 0b00001000,
    U = 0b00010000,
    D = 0b00100000
};
static_assert(sizeof(Direction) == 1);

inline vec3i toVec3i(Direction dir) {
    switch (dir){
        case N: return vec3i(0, 1, 0);
        case S: return vec3i(0, -1, 0);
        case W: return vec3i(-1, 0, 0);
        case E: return vec3i(1, 0, 0);
        case U: return vec3i(0, 0, 1);
        case D: return vec3i(0, 0, -1);
        default: return vec3i(0, 0, 0);
    }
}

inline vec3f toVec3f(Direction dir) {
    switch (dir){
        case N: return vec3f(0, 1, 0);
        case S: return vec3f(0, -1, 0);
        case W: return vec3f(-1, 0, 0);
        case E: return vec3f(1, 0, 0);
        case U: return vec3f(0, 0, 1);
        case D: return vec3f(0, 0, -1);
        default: return vec3f(0, 0, 0);
    }
}

inline Direction opposite(Direction dir) {
    switch (dir){
        case N: return S;
        case S: return N;
        case W: return E;
        case E: return W;
        case U: return D;
        case D: return U;

        default: return U;
    }
}

enum class TextureId : uint8_t {
    SolidConductive = 0,
    SolidNonConductive,

    LampOff,
    LampOn,

    Generator,

    LeverBasement,
    LeverRod,
    LeverBar,

    WireOff,
    WireOn,

    ButtonBasement,
    ButtonButton,

    Count,
    Inherit = 255 // Взять текстуру из BlockMaterial родительского блока
};


inline constexpr std::array<std::string_view, static_cast<std::size_t>(TextureId::Count)> texFiles = {
    "./src/Assets/Textures/SolidConductive.png",
    "./src/Assets/Textures/SolidNonConductive.png",

    "./src/Assets/Textures/LampOff.png",
    "./src/Assets/Textures/LampOn.png",

    "./src/Assets/Textures/Generator.png",

    "./src/Assets/Textures/LeverBasement.png",
    "./src/Assets/Textures/LeverRod.png",
    "./src/Assets/Textures/LeverBar.png",

    "./src/Assets/Textures/WireOff.png",
    "./src/Assets/Textures/WireOn.png",

    "./src/Assets/Textures/ButtonBasement.png",
    "./src/Assets/Textures/ButtonButton.png"
};

static_assert([] {
    for (std::string_view path : texFiles) {
        if (path.empty()) return false;
    }
    return true;
}(), "Missing texture path in texFiles!");

inline std::string TextureFile(std::size_t id) {
    return std::string(texFiles.at(id));
}

inline std::string TextureFile(TextureId id) {
    return TextureFile(static_cast<std::size_t>(id));
}


struct CrosshairRaycastHit{
    vec3i voxelPos{0, 0, 0};
    float32_t distance = 0;
    Direction dir;
    bool hit = false;
};

