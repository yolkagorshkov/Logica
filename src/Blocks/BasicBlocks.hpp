#pragma once
#include "Core/Architecture/BoxUV.hpp"
#include "Core/Architecture/MathTypes.hpp"
#include "Core/Architecture/Voxel.hpp"
#include "Core/Architecture/VoxelGrid.hpp"
#include "Blocks/BlockBehavior.hpp"

class AirBehavior : public BlockBehavior {
public:
    AirBehavior() {
        _material = {{0.0f, 0.0f, 0.0f}, 1.0f, 0.0f, GlowMode::None};
    }
    const uint32_t getStateCount() const override {
        return 1;
    }
};

class SolidConductiveBlockBehavior : public BlockBehavior {
private:
    std::vector<AABB> _shapeBox = {AABB{{0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}, makeCrossUVs(10, 10, 10)}};
public:
    SolidConductiveBlockBehavior() {
        // Матовый серый камень
        _material = {{1.0f, 1.0f, 1.0f}, 8.0f, 0.0f, GlowMode::None,
                     TextureId::SolidConductive, TextureId::SolidConductive};
    }
    bool isConductive(const Voxel&) const override { return true; }

    const uint32_t getStateCount() const override {
        return 1;
    }

    const std::vector<AABB>& getShapeBoxes(const Voxel& v) const override {
        return _shapeBox;
    }
};

class SolidNonConductiveBlockBehavior : public BlockBehavior {
private:
    std::vector<AABB> _shapeBox = {AABB{{0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}, makeCrossUVs(10, 10, 10)}};
public:
    SolidNonConductiveBlockBehavior() {
        // Гладкий светлый диэлектрик с выраженным бликом
        _material = {{1.0f, 1.0f, 1.0f}, 48.0f, 0.0f, GlowMode::None,
                     TextureId::SolidNonConductive, TextureId::SolidNonConductive};
    }

    const uint32_t getStateCount() const override {
        return 1;
    }

    const std::vector<AABB>& getShapeBoxes(const Voxel& v) const override {
        return _shapeBox;
    }
};

class WireBehavior : public BlockBehavior {
private:
    std::array<std::vector<AABB>, (1 << 6)> _shapes;
public:
    WireBehavior() {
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

    const std::vector<AABB>& getShapeBoxes(const Voxel& v) const override {
        return _shapes[v.state & 0x3F];
    }
    bool isMovableByPiston(const Voxel&) const override { return false; }

    const uint32_t getStateCount() const override {
        return 64;
    }
};

class GeneratorBehavior : public BlockBehavior {
private:
    std::vector<AABB> _shapeBox = {AABB{{0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 0.6f}, makeCrossUVs(10, 10, 6)}};
public:
    GeneratorBehavior() {
        // Генератор светится постоянно и прикольно(baseEmissive = 1.6)
        _material = {{1.0f, 1.0f, 1.0f}, 24.0f, 1.6f, GlowMode::None,
                     TextureId::Generator, TextureId::Generator};
    }

    const uint32_t getStateCount() const override {
        return 1;
    }

    const std::vector<AABB>& getShapeBoxes(const Voxel& v) const override {
        return _shapeBox;
    }
};

class LampBehavior : public BlockBehavior {
private:
    std::vector<AABB> _shapeBox = {AABB{{0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}, makeCrossUVs(10, 10, 10)}};
public:
    LampBehavior() {
        // Тёплый янтарный цвет, загорается при v.state > 0
        _material = {{1.0f, 1.0f, 1.0f}, 20.0f, 0.0f, GlowMode::ByState,
                     TextureId::LampOff, TextureId::LampOn};
    }

    const uint32_t getStateCount() const override {
        return 1;
    }

    const std::vector<AABB>& getShapeBoxes(const Voxel& v) const override {
        return _shapeBox;
    }
};