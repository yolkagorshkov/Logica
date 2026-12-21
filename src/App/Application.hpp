#pragma once
#include "Core/Architecture/Settings.hpp"
#include "Core/Architecture/MathTypes.hpp"
#include "Core/Architecture/Voxel.hpp"
#include "Core/Architecture/VoxelGrid.hpp"
#include "Core/Architecture/LightManager.hpp"
#include "Core/Architecture/BoxUV.hpp"
#include "Core/Architecture/Raycast.hpp"

#include "Render/Camera.hpp"
#include "Render/RaymarchRenderer.hpp"
#include "Render/HUDRenderer.hpp"

#include <SFML/Graphics.hpp>


class Application {
private:
    sf::RenderWindow _window;
    VoxelGrid _grid;
    BlockRegistry _registry;
    //SimulationEngine _sim; // будет потом, когда добавлю механизмы
    Camera _camera;
    RaymarchRenderer _renderer;
    HUDRenderer _hud;
    LightManager _lightManager;
    
    BlockId _selectedBlock = BlockId::Wire;
    sf::Time _tickAccumulator = sf::Time::Zero;
    const sf::Time _TICK_DURATION = sf::seconds(1.0f / 20.0f); // 20 tps

    bool _mouseCaptured = false;

    void _setMouseCaptured(bool captured) {
        _mouseCaptured = captured;
        _window.setMouseCursorVisible(!captured);
        _window.setMouseCursorGrabbed(false); // Сброс, чтобы Win32 заново выставил ClipCursor
        if (captured) {
            _window.setMouseCursorGrabbed(true);
            auto sz = _window.getSize();
            sf::Mouse::setPosition(
                {static_cast<int>(sz.x / 2), static_cast<int>(sz.y / 2)},
                _window
            );
        }
    }
public:
    Application(uint32_t resolutionX, uint32_t resolutionY) :
    _grid(BLOCKS_WIDTH, BLOCKS_LENGTH, BLOCKS_HEIGHT),
    _window(sf::VideoMode({resolutionX, resolutionY}), "Logica!"),
    _camera(vec3f(5, 0.5, 3)),
    _renderer(resolutionX, resolutionY, _grid.gridSize(), _registry),
    _hud(_renderer, {BlockId::SolidConductive,
                     BlockId::SolidNonConductive,
                     BlockId::Wire,
                     BlockId::Generator,
                     BlockId::Lever,
                     BlockId::Button,
                     BlockId::Lamp}) {
        
        _grid.set(vec3i(4, 6, 5), Voxel(BlockId::SolidConductive));
        _grid.set(vec3i(6, 6, 5), Voxel(BlockId::SolidConductive));
        _grid.set(vec3i(5, 6, 5), Voxel(BlockId::Wire, N, 0, 57));
        _grid.set(vec3i(5, 7, 7), Voxel(BlockId::Lever, N, 0, 0));
        _grid.set(vec3i(5, 8, 7), Voxel(BlockId::Lever, N, 0, 1));
        _grid.set(vec3i(5, 4, 5), Voxel(BlockId::Generator));
        _grid.set(vec3i(6, 4, 5), Voxel(BlockId::Lamp, N, 0, 1));
        _grid.set(vec3i(7, 4, 5), Voxel(BlockId::Wire, N, 1, 43));
        _grid.set(vec3i(8, 4, 5), Voxel(BlockId::Lamp, N, 0, 0));
        _grid.set(vec3i(9, 4, 5), Voxel(BlockId::Button, N, 0, 0));
        _grid.set(vec3i(10, 4, 5), Voxel(BlockId::Button, N, 0, 1));
    }

    void run() {
        sf::Clock clock;

        _window.requestFocus();
        _setMouseCaptured(true);


        while (_window.isOpen()){
            sf::Time deltaTime = clock.restart();

            if (deltaTime > sf::seconds(0.25f)) deltaTime = sf::seconds(0.25f); // на случай зависаний

            _tickAccumulator += deltaTime;

            sf::Vector2f mouseDelta{0.f, 0.f};
            while (const std::optional event = _window.pollEvent()) {
                if (event->is<sf::Event::Closed>()) _window.close(); // закрытие

                if (event->is<sf::Event::FocusGained>()) {
                    _setMouseCaptured(true);
                }
                if (event->is<sf::Event::FocusLost>()) {
                    _setMouseCaptured(false);
                }

                if (const auto* rawMouse = event->getIf<sf::Event::MouseMovedRaw>()) { // поворот головы
                    if (_window.hasFocus()) {
                        mouseDelta.x += static_cast<float>(rawMouse->delta.x) * _camera.getSensetivity();
                        mouseDelta.y += static_cast<float>(rawMouse->delta.y) * _camera.getSensetivity();
                    }
                }
                if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()){ // закрытие на эскейп
                    if (keyPressed->code == sf::Keyboard::Key::Escape) _window.close();
                }

                if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) { // 1-9 и 0 для хотбара
                    if (keyPressed->code == sf::Keyboard::Key::Escape) _window.close();

                    // Клавиши 1..9 -> слоты 0..8, клавиша 0 -> слот 9
                    using Key = sf::Keyboard::Key;
                    if (keyPressed->code >= Key::Num1 && keyPressed->code <= Key::Num9) {
                        _hud.selectSlot(static_cast<size_t>(keyPressed->code) - static_cast<size_t>(Key::Num1));
                    } else if (keyPressed->code == Key::Num0) {
                        _hud.selectSlot(9);
                    }
                }

                if (const auto* wheel = event->getIf<sf::Event::MouseWheelScrolled>()) { // колесико для хотбара
                    _hud.scrollSlot(wheel->delta > 0.f ? -1 : 1);
                }

                if (const auto* mouseBtn = event->getIf<sf::Event::MouseButtonPressed>()) {
                    if (_window.hasFocus()) {
                        CrosshairRaycastHit clickHit = Raycast::cast(_grid, _registry, _camera.getPos(), _camera.getForward(), 12.0f);
                        if (clickHit.hit) {
                            if (mouseBtn->button == sf::Mouse::Button::Left) {
                                _grid.set(clickHit.voxelPos, Voxel(BlockId::Air));
                                _lightManager.removeLight(clickHit.voxelPos);
                            } else if (mouseBtn->button == sf::Mouse::Button::Right) {
                                vec3i placePos = clickHit.voxelPos + toVec3i(clickHit.dir);
                                if (_grid.inBounds(placePos) && _grid.get(placePos).id == BlockId::Air) {
                                    BlockId chosen = _hud.getSelectedBlock();
                                    _grid.set(placePos, Voxel(chosen));

                                    if (chosen == BlockId::Generator) {
                                        _lightManager.addOrUpdateLight(placePos, vec3f(1.0f, 0.45f, 0.2f), 8.0f, 4.5f);
                                    }
                                }
                            }
                        }
                    }
                }
                
            }

            if (_mouseCaptured && _window.hasFocus()) {
                auto sz = _window.getSize();
                sf::Mouse::setPosition(
                    {static_cast<int>(sz.x / 2), static_cast<int>(sz.y / 2)},
                    _window
                );
            }

            _camera.rotate(-mouseDelta.x, -mouseDelta.y);

            
            
            while (_tickAccumulator >= _TICK_DURATION) {
                _tickAccumulator -= _TICK_DURATION;
                // тут чета с симуляцией

                vec3f moveInput{0.f, 0.f, 0.f};
                if (_window.hasFocus()) { // Чтобы не убегал пока закрыто окно
                    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space))  moveInput.z += 1.f;
                    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LShift)) moveInput.z -= 1.f;

                    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W))      moveInput.y += 1.f;
                    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S))      moveInput.y -= 1.f;

                    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D))      moveInput.x += 1.f;
                    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A))      moveInput.x -= 1.f;
                }

                _camera.updateMovement(moveInput, _TICK_DURATION.asSeconds());
            }

            float32_t interpolationAlpha = _tickAccumulator / _TICK_DURATION;

            _window.clear(sf::Color(30, 30, 30)); // Темно-серый фон

            vec3f renderCamPos = _camera.getInterpolatedPos(interpolationAlpha);
            CrosshairRaycastHit crosshairHit = Raycast::cast(_grid, _registry, renderCamPos, _camera.getForward(), 12.0f);

            _renderer.render(_window, _grid, _camera, interpolationAlpha, crosshairHit, _lightManager);
            _hud.render(_window);
            

            _window.display();
        }
    }
};