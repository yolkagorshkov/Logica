#pragma once
#include <vector>
#include "Core/Architecture/MathTypes.hpp"
#include "Core/Architecture/Voxel.hpp"
#include "Core/Architecture/VoxelGrid.hpp"
#include "Core/Architecture/BoxUV.hpp"

enum class GlowMode : uint8_t {
    None = 0,
    ByPower = 1, // Провод: опирается на voxel.power (0..15)
    ByState = 2  // Лампа: опирается на voxel.state / power
};

struct BlockMaterial {
    sf::Glsl::Vec3 baseColor{0.5f, 0.5f, 0.5f}; // Цвет (или множитель оттенка)
    float shininess = 8.0f;                      // Степень блеска в формуле Блинна-Фонга (4..64)
    float baseEmissive = 0.0f;                   // Базовое свечение
    GlowMode glowMode = GlowMode::None;
    TextureId texOff = TextureId::SolidConductive;
    TextureId texOn  = TextureId::SolidConductive;
};

class BlockBehavior {
protected:
    BlockMaterial _material;
public:
    virtual ~BlockBehavior() = default;

    virtual const BlockMaterial& getMaterial() const { return _material; }

    virtual const uint32_t getStateCount() const { return 0; }
    
    // Геометрия для CPU-рейкастинга (по умолчанию — полный куб)
    virtual const std::vector<AABB>& getShapeBoxes(const Voxel& v) const {
        static const std::vector<AABB> fullCube = { AABB{{0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}} };
        return fullCube;
    }

    virtual bool isConductive(const Voxel& v) const { return false; }
    virtual bool isMovableByPiston(const Voxel& v) const { return true; }

    // Слабый сигнал (питает провода и лампы) и сильный (заряжает соседние твердые блоки)
    virtual uint8_t getWeakPower(const VoxelGrid& grid, vec3i pos, Direction toSide) const { return 0; }
    virtual uint8_t getStrongPower(const VoxelGrid& grid, vec3i pos, Direction toSide) const { return 0; }

    // События жизненного цикла блока, потом будет
    /*virtual void onPlace(SimulationEngine& sim, Vec3i pos) const {}
    virtual void onInteract(SimulationEngine& sim, Vec3i pos) const {} // Клик ПКМ
    virtual void onNeighborChanged(SimulationEngine& sim, Vec3i pos, Vec3i neighborPos) const {}
    virtual void onScheduledTick(SimulationEngine& sim, Vec3i pos) const {}*/
};

