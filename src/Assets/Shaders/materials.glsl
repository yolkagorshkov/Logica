float getVoxelEdgeFactor(vec3 hitPos, vec3 normal) {
    vec3 localPos = fract(hitPos - normal * 0.001);
    vec3 distToEdge = min(localPos, 1.0 - localPos);
    float edge = max(min(distToEdge.x, distToEdge.y),
                 min(max(distToEdge.x, distToEdge.y), distToEdge.z));
    return smoothstep(0.0, 0.035, edge);
}

SurfaceMaterial getSurfaceMaterial(HitInfo hit) {
    SurfaceMaterial mat;
    mat.unlit = false;

    uint id = min(hit.voxel.id, uint(MAX_BLOCKS - 1));
    vec4 colShine = u_matColorShine[id];
    vec4 emParams = u_matEmissive[id];

    mat.shininess = colShine.a;
    mat.emissive  = emParams.x;

    // Вычисляем активность (GlowMode: 1 = ByPower для провода, 2 = ByState для лампы)
    float activeFactor = 0.0;
    if (emParams.y > 0.5 && emParams.y < 1.5) {
        activeFactor = float(hit.voxel.power) / 15.0;
    } else if (emParams.y >= 1.5) {
        activeFactor = max(float(hit.voxel.state > 0u), float(hit.voxel.power > 0u));
    }

    int colOffset = (activeFactor > 0.0) ? 6 : 0;
    vec4 rect = texelFetch(u_boxUVsTex, ivec2(colOffset + hit.face, hit.boxIdx), 0);

    vec2 uv = hit.uv;
    if (((uint(hit.swapMask) >> uint(hit.face)) & 1u) != 0u) {
        uv = uv.yx;
    }

    vec2 fpx   = rect.xy + uv * rect.zw;
    vec2 minPx = min(rect.xy, rect.xy + rect.zw);
    vec2 maxPx = max(rect.xy, rect.xy + rect.zw) - vec2(1.0);
    ivec2 px   = ivec2(clamp(floor(fpx), minPx, maxPx));

    vec3 texColor = texelFetch(u_atlasTex, px, 0).rgb;
    mat.albedo = texColor * colShine.rgb;

    if (u_hasHit && hit.mapPos == u_hitPos) {
        if (hit.edgeDist < 0.025) {
            mat.albedo = vec3(1.0, 0.94, 0.45);
            mat.unlit = true;
        } else {
            mat.albedo += vec3(0.06);
        }
    }

    return mat;
}