#pragma once
#include <glad/glad.h>
#include <SFML/Graphics.hpp>

#include "Core/Architecture/BoxUV.hpp"
#include "Core/Architecture/MathTypes.hpp"
#include "Core/Architecture/LightManager.hpp"
#include "Core/Architecture/VoxelGrid.hpp"

#include "Render/Camera.hpp"
#include "Render/ShaderLoader.hpp"
#include "Blocks/BlockRegistry.hpp"






class RaymarchRenderer {
private:
    sf::Shader _sh;
    sf::Texture _worldTexture; // 1024х1024 "картинка", при помощи которой воксели передадутся в vram
    //sf::Texture _atlasTexture;
    sf::RectangleShape _screenQuad;
    GLuint _atlasTex = 0;
    GLuint _boxUVsTex = 0;
    GLuint _shapeLookupTex = 0;
    GLuint _shapeBoxesTex  = 0;

    

public:
    RaymarchRenderer(uint32_t width, uint32_t height,
        const vec3i& gridSize, const BlockRegistry& registry) { //const LightManager& lightManager) {
        
        if (!gladLoadGL()) throw std::runtime_error("Failed to initialize GLAD");
        
        // ЛОямбдочка для запихивания в 2D float-текстуру без 
        auto createFloatTexture = [](GLuint& texId, int width, int height, const float* data) {
            glGenTextures(1, &texId);
            glBindTexture(GL_TEXTURE_2D, texId);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, width, height, 0, GL_RGBA, GL_FLOAT, data);
        };

        // СКЛЕЙКА ФАЙЛОВ ШЕЙДЕРА
        loadCombinedShader(_sh, {
            "./src/Assets/Shaders/common.glsl",
            "./src/Assets/Shaders/raycast.glsl",
            "./src/Assets/Shaders/materials.glsl",
            "./src/Assets/Shaders/light.glsl",
            "./src/Assets/Shaders/main.frag"
        });


        // ЗАГРУЗКА И СКЛЕЙКА ФАЙЛОВ ТЕКСТУРОК
        constexpr size_t TEX_COUNT = static_cast<size_t>(TextureId::Count);

        std::array<sf::Image, TEX_COUNT> images;
        std::array<sf::Vector2i, TEX_COUNT> atlasOffsets{};
        unsigned totalWidth = 0;
        unsigned maxHeight  = 1;

        for (size_t i = 0; i < TEX_COUNT; ++i) {
            if (!images[i].loadFromFile(texFiles[i])) {
                throw std::runtime_error("Failed to load texture: " + TextureFile(i));
            }
            atlasOffsets[i] = {static_cast<int>(totalWidth), 0};
            totalWidth += images[i].getSize().x;
            maxHeight   = std::max(maxHeight, images[i].getSize().y);
        }

        sf::Image atlas({totalWidth, maxHeight}, sf::Color::Magenta);
        for (size_t i = 0; i < TEX_COUNT; ++i) {
            if (!atlas.copy(images[i], {static_cast<unsigned>(atlasOffsets[i].x), 0u})) {
                throw std::runtime_error("Failed to copy texture to atlas: " + TextureFile(i));
            }
        }

        glGenTextures(1, &_atlasTex);
        glBindTexture(GL_TEXTURE_2D, _atlasTex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8,
                    static_cast<GLsizei>(totalWidth), static_cast<GLsizei>(maxHeight),
                    0, GL_RGBA, GL_UNSIGNED_BYTE, atlas.getPixelsPtr());


        


        
        // uint32_t side = sqrt(width * height);
        if (!_worldTexture.resize({WORLD_TEXTURE_SIDE, WORLD_TEXTURE_SIDE}, false)) {
            throw std::runtime_error("Failed to resize world texture");
        }
        


        _worldTexture.setSmooth(false);
        _worldTexture.setRepeated(false);
        _screenQuad.setSize({static_cast<float>(width), static_cast<float>(height)});

        // привязка постоянных характеристик
        _sh.setUniform("u_worldTex", _worldTexture);
        _sh.setUniform("u_resolution", _screenQuad.getSize());
        _sh.setUniform("u_gridSize", gridSize);

        constexpr size_t BLOCK_COUNT = static_cast<size_t>(BlockId::Count);
        std::array<sf::Glsl::Vec4, BLOCK_COUNT> matColorShine;
        std::array<sf::Glsl::Vec4, BLOCK_COUNT> matEmissive;

        for (size_t i = 0; i < BLOCK_COUNT; ++i) {
            const BlockMaterial& m = registry.get(static_cast<BlockId>(i)).getMaterial();
            matColorShine[i] = {m.baseColor.x, m.baseColor.y, m.baseColor.z, m.shininess};
            matEmissive[i]   = {m.baseEmissive, static_cast<float>(m.glowMode), 0.0f, 0.0f};
        }

        _sh.setUniformArray("u_matColorShine", matColorShine.data(), BLOCK_COUNT);
        _sh.setUniformArray("u_matEmissive",   matEmissive.data(),   BLOCK_COUNT);

        constexpr size_t MAX_STATES  = 64; // Достаточно для 64 масок провода (0..63)

        std::vector<float> boxesData; // По 8 float на каждый AABB
        std::vector<float> boxUVsData; // По 12 * 4 = 48 float на каждый AABB
        std::vector<float> lookupData(BLOCK_COUNT * MAX_STATES * 4, 0.0f);

        size_t actualBlocks = static_cast<size_t>(BlockId::Count);

        for (size_t id = 0; id < actualBlocks; ++id) {
            const BlockBehavior& behavior = registry.get(static_cast<BlockId>(id));
            size_t stateCount = behavior.getStateCount(); // У Wire = 64, у Lever = 2, у кубов = 1

            for (size_t st = 0; st < MAX_STATES; ++st) {
                size_t texelOffset = (id * MAX_STATES + st) * 4;

                if (st >= stateCount) {
                    size_t zeroOffset = (id * MAX_STATES + 0) * 4;
                    lookupData[texelOffset + 0] = lookupData[zeroOffset + 0]; // оффсет для симметрии чтобы не сдохнуть
                    lookupData[texelOffset + 1] = lookupData[zeroOffset + 1];
                    continue;
                }

                Voxel dummy{};
                dummy.id = static_cast<BlockId>(id);
                dummy.state = static_cast<uint8_t>(st);

                const std::vector<AABB>& boxes = behavior.getShapeBoxes(dummy);
                int startIndex = static_cast<int>(boxesData.size() / 8); // Индекс AABB
                int boxCount   = static_cast<int>(boxes.size());

                

                // Внутри цикла по боксам (тут я раньше заполнял boxesData):
                const BlockMaterial& mat = behavior.getMaterial();
                for (const AABB& b : boxes) {
                    TextureId tOff = (b.texOff == TextureId::Inherit) ? mat.texOff : b.texOff;
                    TextureId tOn  = (b.texOn  == TextureId::Inherit) ? mat.texOn  : b.texOn;

                    uint32_t swapMask = 0;
                    for (int f = 0; f < 6; ++f) {
                        if (b.uv[f].swapUV) swapMask |= (1u << f);
                    }

                    boxesData.push_back(b.min.x);
                    boxesData.push_back(b.min.y);
                    boxesData.push_back(b.min.z);
                    boxesData.push_back(static_cast<float>(swapMask));

                    boxesData.push_back(b.max.x);
                    boxesData.push_back(b.max.y);
                    boxesData.push_back(b.max.z);
                    boxesData.push_back(0.0f);

                    // Записываем 6 граней для Off, затем 6 граней для On
                    auto pushStateUVs = [&](TextureId tid) {
                        sf::Vector2i off = atlasOffsets[static_cast<size_t>(tid)];
                        for (int f = 0; f < 6; ++f) {
                            const FaceUV& fu = b.uv[f];
                            float sx = static_cast<float>(off.x + fu.x + (fu.flipU ? fu.w : 0));
                            float sy = static_cast<float>(off.y + fu.y + (fu.flipV ? fu.h : 0));
                            float sw = static_cast<float>(fu.flipU ? -fu.w : fu.w);
                            float sh = static_cast<float>(fu.flipV ? -fu.h : fu.h);
                            boxUVsData.push_back(sx);
                            boxUVsData.push_back(sy);
                            boxUVsData.push_back(sw);
                            boxUVsData.push_back(sh);
                        }
                    };
                    pushStateUVs(tOff);
                    pushStateUVs(tOn);
                }

                
                lookupData[texelOffset + 0] = static_cast<float>(startIndex);
                lookupData[texelOffset + 1] = static_cast<float>(boxCount);
            }
        }


        // После цикла создаем текстуру 12 x totalBoxes:
        int totalBoxTexels = static_cast<int>(boxesData.size() / 4);
        int totalBoxes = static_cast<int>(boxesData.size() / 8);

        
        createFloatTexture(_shapeLookupTex, MAX_STATES, BLOCK_COUNT, lookupData.data());
        createFloatTexture(_shapeBoxesTex,  totalBoxTexels, 1, boxesData.data());
        createFloatTexture(_boxUVsTex, 12, totalBoxes, boxUVsData.data());
        glBindTexture(GL_TEXTURE_2D, 0);



        // Загрузка текстурок

        
        sf::Shader::bind(&_sh);
        glUniform1i(glGetUniformLocation(_sh.getNativeHandle(), "u_shapeLookupTex"), 4);
        glUniform1i(glGetUniformLocation(_sh.getNativeHandle(), "u_shapeBoxesTex"), 5);
        glUniform1i(glGetUniformLocation(_sh.getNativeHandle(), "u_atlasTex"), 6);
        glUniform1i(glGetUniformLocation(_sh.getNativeHandle(), "u_boxUVsTex"), 7);
        sf::Shader::bind(nullptr);

    }

    ~RaymarchRenderer() {
        glDeleteTextures(1, &_shapeLookupTex);
        glDeleteTextures(1, &_shapeBoxesTex);
        glDeleteTextures(1, &_atlasTex);
        glDeleteTextures(1, &_boxUVsTex);
    }

    void onResize(sf::RenderWindow& window, uint32_t width, uint32_t height) {
        sf::Vector2f size{static_cast<float32_t>(width), static_cast<float32_t>(height)};
        _screenQuad.setSize(size);
        _sh.setUniform("u_resolution", _screenQuad.getSize());

        // Обновление области видимости SFML, чтобы не корежило
        window.setView(sf::View(sf::FloatRect({0.f, 0.f}, size)));
    }

    sf::RenderTexture renderBlockIcon(BlockId id, uint8_t previewState = 0, uint32_t size = 50) const {
        sf::Shader previewSh;
        if (!previewSh.loadFromFile("./src/Assets/Shaders/previews.frag", sf::Shader::Type::Fragment)) {
            throw std::runtime_error("Failed to load preview.frag");
        }

        sf::RenderTexture rt({size, size});
        rt.clear(sf::Color::Transparent);

        previewSh.setUniform("u_iconSize", sf::Glsl::Vec2{static_cast<float32_t>(size), static_cast<float32_t>(size)});
        previewSh.setUniform("u_blockId", static_cast<int32_t>(id));
        previewSh.setUniform("u_blockState", static_cast<int32_t>(previewState));

        sf::Shader::bind(&previewSh);
        glUniform1i(glGetUniformLocation(previewSh.getNativeHandle(), "u_shapeLookupTex"), 4);
        glUniform1i(glGetUniformLocation(previewSh.getNativeHandle(), "u_shapeBoxesTex"), 5);
        glUniform1i(glGetUniformLocation(previewSh.getNativeHandle(), "u_atlasTex"), 6);
        glUniform1i(glGetUniformLocation(previewSh.getNativeHandle(), "u_boxUVsTex"), 7);
        sf::Shader::bind(nullptr);

        glActiveTexture(GL_TEXTURE4); glBindTexture(GL_TEXTURE_2D, _shapeLookupTex);
        glActiveTexture(GL_TEXTURE5); glBindTexture(GL_TEXTURE_2D, _shapeBoxesTex);
        glActiveTexture(GL_TEXTURE6); glBindTexture(GL_TEXTURE_2D, _atlasTex);
        glActiveTexture(GL_TEXTURE7); glBindTexture(GL_TEXTURE_2D, _boxUVsTex);
        glActiveTexture(GL_TEXTURE0);

        sf::RectangleShape quad({static_cast<float32_t>(size), static_cast<float32_t>(size)});
        sf::RenderStates states(sf::BlendNone);
        states.shader = &previewSh;
        rt.draw(quad, states);
        rt.display();
        return rt;
    }

    void render(sf::RenderWindow& window, const VoxelGrid& grid,
                const Camera& cam, const float32_t interpotationAlpha,
                const CrosshairRaycastHit& hit, const LightManager& lightManager) {

        if (grid.isDirty()) _worldTexture.update(grid.getPackedDataForGPU());

        _sh.setUniform("u_camPos", cam.getInterpolatedPos(interpotationAlpha));
        _sh.setUniform("u_camForward", cam.getForward());
        _sh.setUniform("u_camRight", cam.getRight());
        _sh.setUniform("u_camUp", cam.getUp());
        _sh.setUniform("u_focalLength", cam.getFocalLength());

        sf::Shader::bind(&_sh);

        glActiveTexture(GL_TEXTURE4);
        glBindTexture(GL_TEXTURE_2D, _shapeLookupTex);

        glActiveTexture(GL_TEXTURE5);
        glBindTexture(GL_TEXTURE_2D, _shapeBoxesTex);

        glActiveTexture(GL_TEXTURE6);
        glBindTexture(GL_TEXTURE_2D, _atlasTex);

        glActiveTexture(GL_TEXTURE7);
        glBindTexture(GL_TEXTURE_2D, _boxUVsTex);

        glActiveTexture(GL_TEXTURE0); 

        
        // свет
        int32_t countLights = static_cast<int>(lightManager.getLights().size());
        const auto& lights = lightManager.getLights();
        _sh.setUniform("u_lightCount", countLights);

        if (lightManager.isDirty()) {
            if (!lights.empty()) {
                std::vector<sf::Glsl::Vec4> posRad;
                std::vector<sf::Glsl::Vec4> colInt;
                posRad.reserve(lights.size());
                colInt.reserve(lights.size());
                for (const auto& light : lights) {
                    posRad.push_back(light.posAndRadius);
                    colInt.push_back(light.colorAndIntensity);
                }
                _sh.setUniformArray("u_lightPosRad", posRad.data(), posRad.size());
                _sh.setUniformArray("u_lightColInt", colInt.data(), colInt.size());
            }
            lightManager.clearDirty();
        }

        GLint vp[4];
        glGetIntegerv(GL_VIEWPORT, vp);
        sf::Vector2f actualSize{static_cast<float>(vp[2]), static_cast<float>(vp[3])};

        if (_screenQuad.getSize() != actualSize) {
            _screenQuad.setSize(actualSize);
            window.setView(sf::View(sf::FloatRect({0.f, 0.f}, actualSize)));
        }
        _sh.setUniform("u_resolution", actualSize);

        _sh.setUniform("u_hasHit", hit.hit);
        _sh.setUniform("u_hitPos", hit.voxelPos);

        window.draw(_screenQuad, &_sh);
    }
};