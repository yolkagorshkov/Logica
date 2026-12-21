#pragma once
#include <vector>
#include <cstring>

#include "Core/Architecture/Voxel.hpp"
#include "Core/Architecture/MathTypes.hpp"
#include "Core/Architecture/BoxUV.hpp"




class VoxelGrid {
private:
    std::size_t _sizeX, _sizeY, _sizeZ;
    std::vector<Voxel> _voxels;

    mutable std::vector<uint8_t> _gpuBuffer; // это для понимания. вообще можно сразу возвращать _voxels.data(); 
    mutable bool _dirty = true;

    inline std::size_t _pos(const vec3i& pos) const {
        return pos.z * (_sizeX * _sizeY) + pos.y * (_sizeX) + pos.x;
    }

public:
    VoxelGrid(std::size_t szx,
              std::size_t szy,
              std::size_t szz) : _sizeX(szx), _sizeY(szy), _sizeZ(szz) {

        _voxels.resize(_sizeX * _sizeY * _sizeZ);
        _gpuBuffer.resize(_sizeX * _sizeY * _sizeZ * 4);
    }

    vec3i gridSize() const {
        return {static_cast<int32_t>(_sizeX), static_cast<int32_t>(_sizeY), static_cast<int32_t>(_sizeZ)};
    }

    inline bool isDirty() const {
        return _dirty;
    }

    inline bool inBounds(const vec3i& pos) const {
    return pos.x >= 0 && pos.x < static_cast<int32_t>(_sizeX) &&
           pos.y >= 0 && pos.y < static_cast<int32_t>(_sizeY) &&
           pos.z >= 0 && pos.z < static_cast<int32_t>(_sizeZ);
    }

    inline Voxel get(const vec3i& pos) const {
        return inBounds(pos) ? _voxels[_pos(pos)] : Voxel{BlockId::Air};
    }

    void set(const vec3i& pos, const Voxel vox) {
        if (!inBounds(pos)) return;
        _voxels[_pos(pos)] = vox;
        _dirty = true;
    }

    const uint8_t* getPackedDataForGPU() const {
        if (_dirty) {
            
            for (int i = 0; i < _voxels.size(); i++) {
                uint32_t packed = _voxels[i].packToRGBA();
                std::memcpy(&_gpuBuffer[4 * i], &packed, sizeof(packed));
                static_assert(sizeof(packed) == 4);
            }
            _dirty = false;
        }
        return reinterpret_cast<const uint8_t*>(_gpuBuffer.data());
    }

    // Реализовать после
    CrosshairRaycastHit raycast(const vec3f& origin, const vec3f& dir, float32_t maxDist) {
        return {};
    }; 

};
