#include "Blocks/LogicBlocks.hpp"

// --- LeverBehavior ---

LeverBehavior::LeverBehavior() {
    _shapeOn = {
        AABB{{0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 0.3f}, makeCrossUVs(10, 10, 3),
             TextureId::LeverBasement, TextureId::LeverBasement},

        AABB{{0.40f, 0.40f, 0.0f}, {0.6f, 0.6f, 0.5f}, makeRodUVs(2, 5, 2),
             TextureId::LeverRod, TextureId::LeverRod},

        AABB{{0.1f, 0.40f, 0.5f}, {0.9f, 0.6f, 0.7f}, makeRodUVs(2, 8, 0),
             TextureId::LeverBar, TextureId::LeverBar}
    };

    _shapeOff = {
        AABB{{0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 0.3f}, makeCrossUVs(10, 10, 3),
             TextureId::LeverBasement, TextureId::LeverBasement},

        AABB{{0.40f, 0.40f, 0.3f}, {0.6f, 0.6f, 0.8f}, makeRodUVs(2, 5, 2),
             TextureId::LeverRod, TextureId::LeverRod},

        AABB{{0.1f, 0.40f, 0.8f}, {0.9f, 0.6f, 1.0f}, makeRodUVs(2, 8, 0),
             TextureId::LeverBar, TextureId::LeverBar}
    };

    _material = {{1.0f, 1.0f, 1.0f}, 32.0f, 0.0f, GlowMode::None,
                 TextureId::LeverBasement, TextureId::LeverBasement};
}

const std::vector<AABB>& LeverBehavior::getShapeBoxes(const Voxel& v) const {
    return v.state ? _shapeOn : _shapeOff;
}

bool LeverBehavior::isMovableByPiston(const Voxel&) const {
    return false;
}

const uint32_t LeverBehavior::getStateCount() const {
    return 2;
}

// --- ButtonBehavior ---

ButtonBehavior::ButtonBehavior() {
    _shapeOn = {
        AABB{{0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 0.6f}, makeCrossUVs(10, 10, 6),
             TextureId::ButtonBasement, TextureId::ButtonBasement},

        AABB{{0.2f, 0.2f, 0.6f}, {0.8f, 0.8f, 0.9f}, makeCrossUVs(6, 6, 3),
             TextureId::ButtonButton, TextureId::ButtonButton}
    };

    _shapeOff = {
        AABB{{0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 0.6f}, makeCrossUVs(10, 10, 6),
             TextureId::ButtonBasement, TextureId::ButtonBasement},

        AABB{{0.2f, 0.2f, 0.4f}, {0.8f, 0.8f, 0.7f}, makeCrossUVs(6, 6, 3),
             TextureId::ButtonButton, TextureId::ButtonButton}
    };

    _material = {{1.0f, 1.0f, 1.0f}, 32.0f, 0.0f, GlowMode::None,
                 TextureId::ButtonBasement, TextureId::ButtonBasement};
}

const std::vector<AABB>& ButtonBehavior::getShapeBoxes(const Voxel& v) const {
    return v.state ? _shapeOn : _shapeOff;
}

bool ButtonBehavior::isMovableByPiston(const Voxel&) const {
    return false;
}

const uint32_t ButtonBehavior::getStateCount() const {
    return 2;
}