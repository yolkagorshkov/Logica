#include "Blocks/BlockRegistry.hpp"

#include <array>
#include <memory>
#include <cassert>

#include "Blocks/BasicBlocks.hpp"
#include "Blocks/LogicBlocks.hpp"


template <typename T, typename... Args>
void BlockRegistry::registerBlock(BlockId id, Args&&... args) {
    size_t index = static_cast<size_t>(id);
    assert(index < BLOCK_COUNT);
    _behaviors[index] = std::make_unique<T>(std::forward<Args>(args)...);
}

BlockRegistry::BlockRegistry() {
    auto registerBlock = [this](BlockId id, std::unique_ptr<BlockBehavior> behavior) {
        std::size_t index = static_cast<std::size_t>(id);
        assert(index < BLOCK_COUNT);
        _behaviors[index] = std::move(behavior);
    };

    registerBlock(BlockId::Air,                std::make_unique<AirBehavior>());
    registerBlock(BlockId::SolidConductive,    std::make_unique<SolidConductiveBlockBehavior>());
    registerBlock(BlockId::SolidNonConductive, std::make_unique<SolidNonConductiveBlockBehavior>());
    registerBlock(BlockId::Wire,               std::make_unique<WireBehavior>());
    registerBlock(BlockId::Generator,          std::make_unique<GeneratorBehavior>());
    registerBlock(BlockId::Lever,              std::make_unique<LeverBehavior>());
    registerBlock(BlockId::Button,             std::make_unique<ButtonBehavior>());
    registerBlock(BlockId::Lamp,               std::make_unique<LampBehavior>());
}

const BlockBehavior& BlockRegistry::get(BlockId id) const {
    std::size_t index = static_cast<std::size_t>(id);
    if (index >= BLOCK_COUNT || !_behaviors[index]) {
        return *_behaviors[static_cast<std::size_t>(BlockId::Air)];
    }
    return *_behaviors[index];
}