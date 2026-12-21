vec2 intersectAABB(vec3 rOrigin, vec3 rDirection, vec3 boxMin, vec3 boxMax) {
    vec3 invDir = 1.0 / rDirection;
    vec3 t0 = (boxMin - rOrigin) * invDir;
    vec3 t1 = (boxMax - rOrigin) * invDir;
    vec3 tSmaller = min(t0, t1);
    vec3 tBigger  = max(t0, t1);
    float tNear = max(max(tSmaller.x, tSmaller.y), tSmaller.z);
    float tFar  = min(min(tBigger.x, tBigger.y), tBigger.z);
    return vec2(tNear, tFar);
}

void getBoxFaceAndUV(vec3 hitPoint, vec3 boxMin, vec3 boxMax, vec3 normal, out int face, out vec2 uv) {
    vec3 local = clamp((hitPoint - boxMin) / max(boxMax - boxMin, vec3(1e-5)), 0.0, 1.0);
    if      (normal.x >  0.5) { face = 0; uv = vec2(local.y, 1.0 - local.z); } // PosX (E)
    else if (normal.x < -0.5) { face = 1; uv = vec2(local.y, 1.0 - local.z); } // NegX (W)
    else if (normal.y >  0.5) { face = 2; uv = vec2(local.x, 1.0 - local.z); } // PosY (N)
    else if (normal.y < -0.5) { face = 3; uv = vec2(local.x, 1.0 - local.z); } // NegY (S)
    else if (normal.z >  0.5) { face = 4; uv = vec2(local.x, 1.0 - local.y); } // PosZ (U)
    else                      { face = 5; uv = vec2(local.x, local.y);       } // NegZ (D)
}

// Вычисление нормали в точке попадания в конкретный AABB
vec3 getBoxNormal(vec3 hitPoint, vec3 boxMin, vec3 boxMax) {
    vec3 center = (boxMin + boxMax) * 0.5;
    vec3 halfSize = (boxMax - boxMin) * 0.5;
    vec3 p = (hitPoint - center) / max(halfSize, vec3(1e-5));
    vec3 ap = abs(p);

    if (ap.x >= ap.y && ap.x >= ap.z) return vec3(sign(p.x), 0.0, 0.0);
    if (ap.y >= ap.z)                 return vec3(0.0, sign(p.y), 0.0);
    return vec3(0.0, 0.0, sign(p.z));
}

float getBoxEdgeDist(vec3 hitPoint, vec3 boxMin, vec3 boxMax, vec3 normal) {
    vec3 d = min(hitPoint - boxMin, boxMax - hitPoint);
    vec3 an = abs(normal);
    if (an.x > 0.5) return min(d.y, d.z);
    if (an.y > 0.5) return min(d.x, d.z);
    return min(d.x, d.y);
}

HitInfo raycastVoxel(vec3 rayOrigin, vec3 rayDir) {
    HitInfo res;
    res.hit = false;

    vec3 gridMax = vec3(u_gridSize);
    vec2 worldBounds = intersectAABB(rayOrigin, rayDir, vec3(0.0), gridMax);

    // Луч вообще не пересекает рабочую область
    if (worldBounds.x > worldBounds.y || worldBounds.y < 0.0) {
        return res;
    }

    // Если камера снаружи коробки — прыгаем сразу на границу входа
    float tOffset = max(worldBounds.x + 1e-4, 0.0);
    vec3 startPos = rayOrigin + rayDir * tOffset;
    startPos = clamp(startPos, vec3(1e-4), gridMax - vec3(1e-4));

    int MAX_STEPS = u_gridSize.x + u_gridSize.y + u_gridSize.z + 4;
    ivec3 mapPos = ivec3(floor(startPos));
    ivec3 stepDir = ivec3(sign(rayDir));
    vec3 deltaDist = abs(vec3(1.0) / rayDir);
    vec3 sideDist = (sign(rayDir) * (vec3(mapPos) - startPos) + (sign(rayDir) * 0.5) + 0.5) * deltaDist;

    for (int i = 0; i < MAX_STEPS; i++) {
        if (any(lessThan(mapPos, ivec3(0))) || any(greaterThanEqual(mapPos, u_gridSize))) {
            break;
        }

        Voxel v = getVoxel(mapPos);
        if (v.id != 0u) {
            int id = clamp(int(v.id), 0, 15);
            int st = clamp(int(v.state), 0, 63);

            // 1. Читаем (startIndex, boxCount) за O(1) из текстуры lookup
            vec4 lookup = texelFetch(u_shapeLookupTex, ivec2(st, id), 0);
            int startBox = int(round(lookup.x));
            int boxCount = int(round(lookup.y));

            float bestT = 1e20;
            vec3 bestNormal = vec3(0.0);
            bool hitSubBox = false;
            vec3 voxelBase = vec3(mapPos);

            // 2. Проверяем все AABB данного состояния (1 для куба, 1..7 для провода, 3 для рычага)
            vec2 bestUV = vec2(0.0);
            int bestBoxIdx = 0;
            int bestFace = 0;
            int bestSwapMask = 0;
            float bestEdgeDist = 0;

            for (int b = 0; b < boxCount; b++) {
                int texelX = (startBox + b) * 2;
                vec4 rawMin = texelFetch(u_shapeBoxesTex, ivec2(texelX + 0, 0), 0);
                vec4 rawMax = texelFetch(u_shapeBoxesTex, ivec2(texelX + 1, 0), 0);

                vec3 bMin = voxelBase + rawMin.xyz;
                vec3 bMax = voxelBase + rawMax.xyz;

                

                vec2 tBox = intersectAABB(rayOrigin, rayDir, bMin, bMax);
                if (tBox.x <= tBox.y && tBox.y > 0.0) {
                    float tHit = max(tBox.x, 0.0);
                    if (tHit < bestT) {
                        bestT = tHit;
                        hitSubBox = true;
                        vec3 p = rayOrigin + rayDir * tHit;
                        bestNormal = getBoxNormal(p, bMin, bMax);
                        getBoxFaceAndUV(p, bMin, bMax, bestNormal, bestFace, bestUV);
                        bestBoxIdx = startBox + b;
                        bestSwapMask = int(round(rawMin.w));
                        bestEdgeDist = getBoxEdgeDist(p, bMin, bMax, bestNormal);
                    }
                }
            }

            if (hitSubBox) {
                res.hit = true;
                res.mapPos = mapPos;
                res.voxel = v;
                res.distance = bestT;
                res.hitPos = rayOrigin + rayDir * bestT;
                res.normal = bestNormal;
                res.uv = bestUV;
                res.boxIdx = bestBoxIdx;
                res.face = bestFace;
                res.swapMask = bestSwapMask;
                res.edgeDist = bestEdgeDist;
                return res;
            }
        }

        vec3 mask = vec3(lessThanEqual(sideDist.xyz, min(sideDist.yzx, sideDist.zxy)));
        sideDist += mask * deltaDist;
        mapPos += ivec3(mask) * stepDir;
    }

    return res;
}