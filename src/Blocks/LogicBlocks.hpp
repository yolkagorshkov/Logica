#pragma once
#include <vector>

#include "Blocks/BlockBehavior.hpp"
#include "Core/Architecture/BoxUV.hpp"

class LeverBehavior : public BlockBehavior {
private:
    std::vector<AABB> _shapeOn;
    std::vector<AABB> _shapeOff;

public:
    LeverBehavior();
    const std::vector<AABB>& getShapeBoxes(const Voxel& v) const override;
    bool isMovableByPiston(const Voxel& v) const override;
    const uint32_t getStateCount() const override;
};

class ButtonBehavior : public BlockBehavior {
private:
    std::vector<AABB> _shapeOn;
    std::vector<AABB> _shapeOff;

public:
    ButtonBehavior();
    const std::vector<AABB>& getShapeBoxes(const Voxel& v) const override;
    bool isMovableByPiston(const Voxel& v) const override;
    const uint32_t getStateCount() const override;
};