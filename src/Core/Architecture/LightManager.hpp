#pragma once
#include <SFML/Graphics.hpp>
#include "Core/Architecture/MathTypes.hpp"
#include "Core/Architecture/Settings.hpp"
#include "Core/Architecture/BoxUV.hpp"

struct GpuLight {
    sf::Glsl::Vec4 posAndRadius;     // xyz = центр блока (x + 0.5), w = радиус источника
    sf::Glsl::Vec4 colorAndIntensity;// rgb = цвет, w = яркость
};

class LightManager {
private:
    std::vector<GpuLight> _lights;
    std::vector<vec3i> _positions;
    std::unordered_map<vec3i, size_t, Vec3iHash> _indexMap;
    mutable bool _dirty = true;

public:
    void addOrUpdateLight(vec3i pos, vec3f color, float radius, float intensity) {
        GpuLight data{
            {pos.x + 0.5f, pos.y + 0.5f, pos.z + 0.5f, radius}, // в центре вокселя
            {color.x, color.y, color.z, intensity}
        };

        auto it = _indexMap.find(pos);
        if (it != _indexMap.end()) _lights[it->second] = data; // кидаем новый в ан_мап
            
        else if (_lights.size() < MAX_LIGHTS) {
            size_t idx = _lights.size();
            _lights.push_back(data);
            _positions.push_back(pos);
            _indexMap[pos] = idx;
        }
        _dirty = true;
    }

    void removeLight(vec3i pos) {
        auto it = _indexMap.find(pos);
        if (it == _indexMap.end()) return;

        size_t idx = it->second;
        size_t lastIdx = _lights.size() - 1;

        if (idx != lastIdx) {
            // источники гомогенны, так что можно кинуть в дырку последний
            _lights[idx] = _lights[lastIdx];
            _positions[idx] = _positions[lastIdx];
            _indexMap[_positions[idx]] = idx;
        }

        _lights.pop_back();
        _positions.pop_back();
        _indexMap.erase(it);
        _dirty = true;
    }

    bool isDirty() const { return _dirty; }
    void clearDirty() const { _dirty = false; }
    const std::vector<GpuLight>& getLights() const { return _lights; }

};

