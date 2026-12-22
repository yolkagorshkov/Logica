#pragma once
#include <array>
#include <cstddef>
#include <memory>

#include "Blocks/BlockBehavior.hpp"
#include "Core/Architecture/Voxel.hpp"

class BlockRegistry {
private:
    static constexpr size_t BLOCK_COUNT = static_cast<size_t>(BlockId::Count);
    std::array<std::unique_ptr<BlockBehavior>, BLOCK_COUNT> _behaviors;

    template <typename T, typename... Args>
    void registerBlock(BlockId, Args&&...);

public:
    BlockRegistry();

    const BlockBehavior& get(BlockId) const;
};
