#pragma once
#include <SFML/Graphics.hpp>

#include "Blocks/BlockRegistry.hpp"
#include "Core/Architecture/LightManager.hpp"
#include "Core/Architecture/Settings.hpp"
#include "Core/Architecture/VoxelGrid.hpp"
#include "Render/Camera.hpp"
#include "Render/HUDRenderer.hpp"
#include "Render/RaymarchRenderer.hpp"

class Application {
private:
    sf::RenderWindow _window;
    VoxelGrid _grid;
    BlockRegistry _registry;
    Camera _camera;
    RaymarchRenderer _renderer;
    HUDRenderer _hud;
    LightManager _lightManager;

    bool _mouseCaptured;

    sf::Time _tickAccumulator = sf::Time::Zero;
    const sf::Time _TICK_DURATION = sf::seconds(1.0f / 20.0f); // 20 tps

    void _setMouseCaptured(bool captured);

public:
    Application(uint32_t resolutionX, uint32_t resolutionY);

    void run();
};