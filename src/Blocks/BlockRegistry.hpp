#pragma once
#include <array>
#include <memory>
#include <cassert>

#include "Core/Architecture/MathTypes.hpp"
#include "Core/Architecture/Voxel.hpp"
#include "Core/Architecture/VoxelGrid.hpp"
#include "Core/Architecture/BoxUV.hpp"

#include "Blocks/BlockBehavior.hpp"
#include "Blocks/BasicBlocks.hpp"
#include "Blocks/LogicBlocks.hpp"

class BlockRegistry {
private:
    static constexpr size_t BLOCK_COUNT = static_cast<size_t>(BlockId::Count);
    std::array<std::unique_ptr<BlockBehavior>, BLOCK_COUNT> _behaviors;

    template <typename T, typename... Args>
    void registerBlock(BlockId id, Args&&... args) {
        size_t index = static_cast<size_t>(id);
        assert(index < BLOCK_COUNT);
        _behaviors[index] = std::make_unique<T>(std::forward<Args>(args)...);
    }

public:
    BlockRegistry() {
        registerBlock<AirBehavior>(BlockId::Air);
        registerBlock<SolidConductiveBlockBehavior>(BlockId::SolidConductive);
        registerBlock<SolidNonConductiveBlockBehavior>(BlockId::SolidNonConductive);
        registerBlock<WireBehavior>(BlockId::Wire);
        registerBlock<GeneratorBehavior>(BlockId::Generator);
        registerBlock<LeverBehavior>(BlockId::Lever);
        registerBlock<ButtonBehavior>(BlockId::Button);
        registerBlock<LampBehavior>(BlockId::Lamp);
    }

    const BlockBehavior& get(BlockId id) const {
        size_t index = static_cast<size_t>(id);
        if (index >= BLOCK_COUNT || !_behaviors[index]) {
            return *_behaviors[static_cast<size_t>(BlockId::Air)];
        }
        return *_behaviors[index];
    }

};
