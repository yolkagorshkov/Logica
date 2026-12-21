#pragma once
#include <algorithm>
#include <cmath>
#include "Core/Architecture/MathTypes.hpp"
#include "Core/Architecture/VoxelGrid.hpp"
#include "Blocks/BlockRegistry.hpp"

namespace Raycast { // буквально то же самое что в шейдере, только на плюсах

inline bool intersectAABB(const vec3f& origin, const vec3f& invDir,
                          const vec3f& bMin, const vec3f& bMax,
                          float& tNear, float& tFar) {
    float tx1 = (bMin.x - origin.x) * invDir.x;
    float tx2 = (bMax.x - origin.x) * invDir.x;
    float ty1 = (bMin.y - origin.y) * invDir.y;
    float ty2 = (bMax.y - origin.y) * invDir.y;
    float tz1 = (bMin.z - origin.z) * invDir.z;
    float tz2 = (bMax.z - origin.z) * invDir.z;

    tNear = std::max({std::min(tx1, tx2), std::min(ty1, ty2), std::min(tz1, tz2)});
    tFar  = std::min({std::max(tx1, tx2), std::max(ty1, ty2), std::max(tz1, tz2)});
    return tNear <= tFar && tFar > 0.0f;
}

inline Direction getBoxHitDirection(const vec3f& p, const vec3f& bMin, const vec3f& bMax) {
    vec3f center   = (bMin + bMax) * 0.5f;
    vec3f halfSize = (bMax - bMin) * 0.5f;
    float px = (p.x - center.x) / std::max(halfSize.x, 1e-5f);
    float py = (p.y - center.y) / std::max(halfSize.y, 1e-5f);
    float pz = (p.z - center.z) / std::max(halfSize.z, 1e-5f);

    float ax = std::abs(px), ay = std::abs(py), az = std::abs(pz);
    if (ax >= ay && ax >= az) return (px > 0.0f) ? Direction::E : Direction::W;
    if (ay >= az)             return (py > 0.0f) ? Direction::N : Direction::S;
    return (pz > 0.0f) ? Direction::U : Direction::D;
}

inline CrosshairRaycastHit cast(const VoxelGrid& grid, const BlockRegistry& registry,
                                const vec3f& origin, const vec3f& dir, float maxDist = 12.0f) {
    CrosshairRaycastHit res{};

    auto safeInv = [](float v) { return std::abs(v) > 1e-8f ? (1.0f / v) : 1e30f; };
    vec3f invDir{safeInv(dir.x), safeInv(dir.y), safeInv(dir.z)};

    vec3i gs = grid.gridSize();
    vec3f gridMax{static_cast<float>(gs.x), static_cast<float>(gs.y), static_cast<float>(gs.z)};

    float tWorldNear = 0.0f, tWorldFar = 0.0f;
    if (!intersectAABB(origin, invDir, {0.0f, 0.0f, 0.0f}, gridMax, tWorldNear, tWorldFar)) {
        return res;
    }

    float tOffset = std::max(tWorldNear + 1e-4f, 0.0f);
    if (tOffset > maxDist) return res;

    vec3f startPos = origin + dir * tOffset;
    startPos.x = std::clamp(startPos.x, 1e-4f, gridMax.x - 1e-4f);
    startPos.y = std::clamp(startPos.y, 1e-4f, gridMax.y - 1e-4f);
    startPos.z = std::clamp(startPos.z, 1e-4f, gridMax.z - 1e-4f);

    vec3i mapPos{
        static_cast<int32_t>(std::floor(startPos.x)),
        static_cast<int32_t>(std::floor(startPos.y)),
        static_cast<int32_t>(std::floor(startPos.z))
    };

    vec3i stepDir{
        (dir.x > 0.0f) ? 1 : (dir.x < 0.0f ? -1 : 0),
        (dir.y > 0.0f) ? 1 : (dir.y < 0.0f ? -1 : 0),
        (dir.z > 0.0f) ? 1 : (dir.z < 0.0f ? -1 : 0)
    };

    vec3f deltaDist{std::abs(invDir.x), std::abs(invDir.y), std::abs(invDir.z)};
    vec3f sideDist{
        (stepDir.x > 0 ? (mapPos.x + 1.0f - startPos.x) : (startPos.x - mapPos.x)) * deltaDist.x,
        (stepDir.y > 0 ? (mapPos.y + 1.0f - startPos.y) : (startPos.y - mapPos.y)) * deltaDist.y,
        (stepDir.z > 0 ? (mapPos.z + 1.0f - startPos.z) : (startPos.z - mapPos.z)) * deltaDist.z
    };
    if (stepDir.x == 0) sideDist.x = 1e30f;
    if (stepDir.y == 0) sideDist.y = 1e30f;
    if (stepDir.z == 0) sideDist.z = 1e30f;

    int maxSteps = static_cast<int>(maxDist * 3.0f) + 8;
    float tVoxelEnter = tOffset;

    for (int i = 0; i < maxSteps; ++i) {
        if (!grid.inBounds(mapPos) || tVoxelEnter > maxDist) break;

        Voxel v = grid.get(mapPos);
        if (v.id != BlockId::Air) {
            const auto& boxes = registry.get(v.id).getShapeBoxes(v);
            vec3f base{static_cast<float>(mapPos.x), static_cast<float>(mapPos.y), static_cast<float>(mapPos.z)};

            float bestT = maxDist + 1.0f;
            Direction bestDir = Direction::U;
            bool hitSubBox = false;

            for (const AABB& b : boxes) {
                vec3f bMin = base + b.min;
                vec3f bMax = base + b.max;
                float tNear = 0.0f, tFar = 0.0f;
                if (intersectAABB(origin, invDir, bMin, bMax, tNear, tFar)) {
                    float tHit = std::max(tNear, 0.0f);
                    if (tHit <= maxDist && tHit < bestT) {
                        bestT = tHit;
                        bestDir = getBoxHitDirection(origin + dir * tHit, bMin, bMax);
                        hitSubBox = true;
                    }
                }
            }

            if (hitSubBox) {
                res.hit = true;
                res.voxelPos = mapPos;
                res.distance = bestT;
                res.dir = bestDir;
                return res;
            }
        }

        if (sideDist.x <= sideDist.y && sideDist.x <= sideDist.z) {
            tVoxelEnter = tOffset + sideDist.x;
            sideDist.x += deltaDist.x;
            mapPos.x += stepDir.x;
        } else if (sideDist.y <= sideDist.z) {
            tVoxelEnter = tOffset + sideDist.y;
            sideDist.y += deltaDist.y;
            mapPos.y += stepDir.y;
        } else {
            tVoxelEnter = tOffset + sideDist.z;
            sideDist.z += deltaDist.z;
            mapPos.z += stepDir.z;
        }
    }

    return res;
}

} // namespace Raycast закрывается