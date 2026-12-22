#pragma once
#include <array>
#include <vector>

#include "Blocks/BlockBehavior.hpp"
#include "Core/Architecture/BoxUV.hpp"

class AirBehavior : public BlockBehavior {
public:
    AirBehavior();
    const uint32_t getStateCount() const override;
};

class SolidConductiveBlockBehavior : public BlockBehavior {
private:
    std::vector<AABB> _shapeBox;

public:
    SolidConductiveBlockBehavior();
    bool isConductive(const Voxel& v) const override;
    const uint32_t getStateCount() const override;
    const std::vector<AABB>& getShapeBoxes(const Voxel& v) const override;
};

class SolidNonConductiveBlockBehavior : public BlockBehavior {
private:
    std::vector<AABB> _shapeBox;

public:
    SolidNonConductiveBlockBehavior();
    const uint32_t getStateCount() const override;
    const std::vector<AABB>& getShapeBoxes(const Voxel& v) const override;
};

class WireBehavior : public BlockBehavior {
private:
    std::array<std::vector<AABB>, (1 << 6)> _shapes;

public:
    WireBehavior();
    const std::vector<AABB>& getShapeBoxes(const Voxel& v) const override;
    bool isMovableByPiston(const Voxel& v) const override;
    const uint32_t getStateCount() const override;
};

class GeneratorBehavior : public BlockBehavior {
private:
    std::vector<AABB> _shapeBox;

public:
    GeneratorBehavior();
    const uint32_t getStateCount() const override;
    const std::vector<AABB>& getShapeBoxes(const Voxel& v) const override;
};

class LampBehavior : public BlockBehavior {
private:
    std::vector<AABB> _shapeBox;

public:
    LampBehavior();
    const uint32_t getStateCount() const override;
    const std::vector<AABB>& getShapeBoxes(const Voxel& v) const override;
};