#include "Blocks/BasicBlocks.hpp"

// --- AirBehavior ---

AirBehavior::AirBehavior() {
    _material = {{0.0f, 0.0f, 0.0f}, 1.0f, 0.0f, GlowMode::None};
}

const uint32_t AirBehavior::getStateCount() const {
    return 1;
}

// --- SolidConductiveBlockBehavior ---

SolidConductiveBlockBehavior::SolidConductiveBlockBehavior() {
    _shapeBox = {
        AABB{{0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}, makeCrossUVs(10, 10, 10)}
    };
    // Матовый серый камень
    _material = {{1.0f, 1.0f, 1.0f}, 8.0f, 0.0f, GlowMode::None,
                 TextureId::SolidConductive, TextureId::SolidConductive};
}

bool SolidConductiveBlockBehavior::isConductive(const Voxel&) const {
    return true;
}

const uint32_t SolidConductiveBlockBehavior::getStateCount() const {
    return 1;
}

const std::vector<AABB>& SolidConductiveBlockBehavior::getShapeBoxes(const Voxel&) const {
    return _shapeBox;
}

// --- SolidNonConductiveBlockBehavior ---

SolidNonConductiveBlockBehavior::SolidNonConductiveBlockBehavior() {
    _shapeBox = {
        AABB{{0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}, makeCrossUVs(10, 10, 10)}
    };
    // Гладкий светлый диэлектрик с выраженным бликом
    _material = {{1.0f, 1.0f, 1.0f}, 48.0f, 0.0f, GlowMode::None,
                 TextureId::SolidNonConductive, TextureId::SolidNonConductive};
}

const uint32_t SolidNonConductiveBlockBehavior::getStateCount() const {
    return 1;
}

const std::vector<AABB>& SolidNonConductiveBlockBehavior::getShapeBoxes(const Voxel&) const {
    return _shapeBox;
}

// --- WireBehavior ---

WireBehavior::WireBehavior() {
    // Красный проводник, ярко светится при подаче сигнала
    _material = {{1.0f, 1.0f, 1.0f}, 16.0f, 0.0f, GlowMode::ByPower,
                 TextureId::WireOff, TextureId::WireOn};

    const FaceUV wireCap{0, 0, 4, 4};
    const FaceUV wireSide{5, 0, 3, 4}; // width = 3 (вдоль провода), height = 4 (B-L-L-B поперёк)

    for (int mask = 0; mask < (1 << 6); mask++) {
        _shapes[mask].push_back(AABB{{0.3f, 0.3f, 0.3f}, {0.7f, 0.7f, 0.7f},
                                makeWireUVs(wireCap, wireSide, -1)});

        if (mask & Direction::E) _shapes[mask].push_back(AABB{{0.7f, 0.3f, 0.3f}, {1.0f, 0.7f, 0.7f},
                                                              makeWireUVs(wireCap, wireSide, 0)});
        if (mask & Direction::W) _shapes[mask].push_back(AABB{{0.0f, 0.3f, 0.3f}, {0.3f, 0.7f, 0.7f},
                                                              makeWireUVs(wireCap, wireSide, 0)});

        if (mask & Direction::N) _shapes[mask].push_back(AABB{{0.3f, 0.7f, 0.3f}, {0.7f, 1.0f, 0.7f},
                                                              makeWireUVs(wireCap, wireSide, 1)});
        if (mask & Direction::S) _shapes[mask].push_back(AABB{{0.3f, 0.0f, 0.3f}, {0.7f, 0.3f, 0.7f},
                                                              makeWireUVs(wireCap, wireSide, 1)});

        if (mask & Direction::U) _shapes[mask].push_back(AABB{{0.3f, 0.3f, 0.7f}, {0.7f, 0.7f, 1.0f},
                                                              makeWireUVs(wireCap, wireSide, 2)});
        if (mask & Direction::D) _shapes[mask].push_back(AABB{{0.3f, 0.3f, 0.0f}, {0.7f, 0.7f, 0.3f},
                                                              makeWireUVs(wireCap, wireSide, 2)});
    }
}

const std::vector<AABB>& WireBehavior::getShapeBoxes(const Voxel& v) const {
    return _shapes[v.state & 0x3F];
}

bool WireBehavior::isMovableByPiston(const Voxel&) const {
    return false;
}

const uint32_t WireBehavior::getStateCount() const {
    return 64;
}

// --- GeneratorBehavior ---

GeneratorBehavior::GeneratorBehavior() {
    _shapeBox = {
        AABB{{0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 0.6f}, makeCrossUVs(10, 10, 6)}
    };
    // Генератор светится постоянно (baseEmissive = 1.6)
    _material = {{1.0f, 1.0f, 1.0f}, 24.0f, 1.6f, GlowMode::None,
                 TextureId::Generator, TextureId::Generator};
}

const uint32_t GeneratorBehavior::getStateCount() const {
    return 1;
}

const std::vector<AABB>& GeneratorBehavior::getShapeBoxes(const Voxel&) const {
    return _shapeBox;
}

// --- LampBehavior ---

LampBehavior::LampBehavior() {
    _shapeBox = {
        AABB{{0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}, makeCrossUVs(10, 10, 10)}
    };
    // Тёплый янтарный цвет, загорается при v.state > 0
    _material = {{1.0f, 1.0f, 1.0f}, 20.0f, 0.0f, GlowMode::ByState,
                 TextureId::LampOff, TextureId::LampOn};
}

const uint32_t LampBehavior::getStateCount() const {
    return 1;
}

const std::vector<AABB>& LampBehavior::getShapeBoxes(const Voxel&) const {
    return _shapeBox;
}