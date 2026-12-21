#pragma once
#include <SFML/Graphics.hpp>
#include <vector>
#include <memory>
#include "Core/Architecture/Voxel.hpp"
#include "Render/RaymarchRenderer.hpp"

class HUDRenderer {
private:
    std::vector<BlockId> _hotbarBlocks;
    std::vector<std::unique_ptr<sf::RenderTexture>> _iconTextures;
    size_t _selectedSlot = 0;

    static constexpr float SLOT_SIZE = 58.f;
    static constexpr float ICON_SIZE = 50.f;
    static constexpr float SLOT_GAP  = 6.f;

public:
    HUDRenderer(const RaymarchRenderer& renderer, std::vector<BlockId> blocks)
        : _hotbarBlocks(std::move(blocks)) {
        for (BlockId id : _hotbarBlocks) {
            uint8_t state = (id == BlockId::Wire) ? (Direction::E | Direction::W) : 0;
            auto rt = std::make_unique<sf::RenderTexture>(
                renderer.renderBlockIcon(id, state, static_cast<uint32_t>(ICON_SIZE))
            );
            rt->setSmooth(false);
            _iconTextures.push_back(std::move(rt));
        }
    }

    void selectSlot(size_t index) {
        if (index < _hotbarBlocks.size()) _selectedSlot = index;
    }

    void scrollSlot(int delta) {
        if (_hotbarBlocks.empty()) return;
        int n = static_cast<int>(_hotbarBlocks.size());
        _selectedSlot = static_cast<size_t>((static_cast<int>(_selectedSlot) + delta % n + n) % n);
    }

    BlockId getSelectedBlock() const {
        return _hotbarBlocks.empty() ? BlockId::Air : _hotbarBlocks[_selectedSlot];
    }

    void render(sf::RenderWindow& window) const {
        sf::Vector2f winSize = window.getView().getSize();

        // перекрестие 
        sf::RectangleShape hBar({16.f, 2.f});
        hBar.setOrigin({8.f, 1.f});
        hBar.setPosition(winSize * 0.5f);
        hBar.setFillColor(sf::Color(255, 255, 255, 210));

        sf::RectangleShape vBar({2.f, 16.f});
        vBar.setOrigin({1.f, 8.f});
        vBar.setPosition(winSize * 0.5f);
        vBar.setFillColor(sf::Color(255, 255, 255, 210));

        window.draw(hBar);
        window.draw(vBar);

        // хотбар
        size_t count = _hotbarBlocks.size();
        if (count == 0) return;

        float totalW = count * SLOT_SIZE + (count - 1) * SLOT_GAP;
        float startX = (winSize.x - totalW) * 0.5f;
        float startY = winSize.y - SLOT_SIZE - 18.f;

        for (size_t i = 0; i < count; ++i) {
            float x = startX + i * (SLOT_SIZE + SLOT_GAP);
            bool active = (i == _selectedSlot);

            sf::RectangleShape slot({SLOT_SIZE, SLOT_SIZE});
            slot.setPosition({x, startY});
            slot.setFillColor(active ? sf::Color(55, 65, 85, 215) : sf::Color(20, 22, 30, 175));
            slot.setOutlineThickness(active ? 3.f : 1.f);
            slot.setOutlineColor(active ? sf::Color(255, 235, 110) : sf::Color(110, 120, 140, 180));
            window.draw(slot);

            sf::Sprite icon(_iconTextures[i]->getTexture());
            float pad = (SLOT_SIZE - ICON_SIZE) * 0.5f;
            icon.setPosition({x + pad, startY + pad});
            window.draw(icon);
        }
    }
};