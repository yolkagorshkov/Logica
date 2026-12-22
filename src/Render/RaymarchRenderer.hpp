#pragma once
#include <SFML/Graphics.hpp>
#include "Core/Architecture/MathTypes.hpp"

class BlockRegistry;
class VoxelGrid;
class Camera;
class LightManager;
enum BlockId : uint8_t;

class RaymarchRenderer {
private:
    sf::Shader _sh;
    sf::Texture _worldTexture;
    sf::RectangleShape _screenQuad;

    uint32_t _atlasTex = 0;
    uint32_t _boxUVsTex = 0;
    uint32_t _shapeLookupTex = 0;
    uint32_t _shapeBoxesTex  = 0;

public:
    RaymarchRenderer(uint32_t width, uint32_t height,
                     const vec3i& gridSize, const BlockRegistry& registry);
    ~RaymarchRenderer();

    void onResize(sf::RenderWindow& window, uint32_t width, uint32_t height);

    sf::RenderTexture renderBlockIcon(BlockId id, uint8_t previewState = 0, uint32_t size = 50) const;

    void render(sf::RenderWindow& window, const VoxelGrid& grid,
                const Camera& cam, float32_t interpolationAlpha,
                const CrosshairRaycastHit& hit, const LightManager& lightManager);
};