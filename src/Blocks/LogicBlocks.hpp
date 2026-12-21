#pragma once
#include "Core/Architecture/BoxUV.hpp"
#include "Core/Architecture/MathTypes.hpp"
#include "Core/Architecture/Voxel.hpp"
#include "Core/Architecture/VoxelGrid.hpp"
#include "Blocks/BlockBehavior.hpp"

class LeverBehavior : public BlockBehavior {
private:
    std::vector<AABB> _shapeOn =  {AABB{{0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 0.3f}, makeCrossUVs(10, 10, 3),
                                   TextureId::LeverBasement, TextureId::LeverBasement},

                                   AABB{{0.40f, 0.40f, 0.0f}, {0.6f, 0.6f, 0.5f}, makeRodUVs(2, 5, 2),
                                   TextureId::LeverRod, TextureId::LeverRod},

                                   AABB{{0.1f, 0.40f, 0.5f}, {0.9f, 0.6f, 0.7f}, makeRodUVs(2, 8, 0),
                                   TextureId::LeverBar, TextureId::LeverBar}};

    std::vector<AABB> _shapeOff = {AABB{{0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 0.3f}, makeCrossUVs(10, 10, 3),
                                   TextureId::LeverBasement, TextureId::LeverBasement},

                                   AABB{{0.40f, 0.40f, 0.3f}, {0.6f, 0.6f, 0.8f}, makeRodUVs(2, 5, 2),
                                   TextureId::LeverRod, TextureId::LeverRod},

                                   AABB{{0.1f, 0.40f, 0.8f}, {0.9f, 0.6f, 1.0f}, makeRodUVs(2, 8, 0),
                                   TextureId::LeverBar, TextureId::LeverBar}};
public:
    LeverBehavior() {
        _material = {{1.0f, 1.0f, 1.0f}, 32.0f, 0.0f, GlowMode::None,
                     TextureId::LeverBasement, TextureId::LeverBasement};
    }

    const std::vector<AABB>& getShapeBoxes(const Voxel& v) const override {
        return v.state ? _shapeOn : _shapeOff;
    }
    bool isMovableByPiston(const Voxel&) const override { return false; }

    const uint32_t getStateCount() const override {
        return 2;
    }
};

class ButtonBehavior : public BlockBehavior {
private:
    std::vector<AABB> _shapeOn =  {AABB{{0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 0.6f}, makeCrossUVs(10, 10, 6),
                                   TextureId::ButtonBasement, TextureId::ButtonBasement},
                                    AABB{{0.2f, 0.2f, 0.6f}, {0.8f, 0.8f, 0.9f}, makeCrossUVs(6, 6, 3),
                                   TextureId::ButtonButton, TextureId::ButtonButton},
                                   };

    std::vector<AABB> _shapeOff = {AABB{{0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 0.6f}, makeCrossUVs(10, 10, 6),
                                   TextureId::ButtonBasement, TextureId::ButtonBasement},
                                    AABB{{0.2f, 0.2f, 0.4f}, {0.8f, 0.8f, 0.7f}, makeCrossUVs(6, 6, 3),
                                   TextureId::ButtonButton, TextureId::ButtonButton},
                                   };

public:
    ButtonBehavior() {
        _material = {{1.0f, 1.0f, 1.0f}, 32.0f, 0.0f, GlowMode::None,
                     TextureId::ButtonBasement, TextureId::ButtonBasement};
    }

    const std::vector<AABB>& getShapeBoxes(const Voxel& v) const override {
        return v.state ? _shapeOn : _shapeOff;
    }
    bool isMovableByPiston(const Voxel&) const override { return false; }

    const uint32_t getStateCount() const override {
        return 2;
    }

};