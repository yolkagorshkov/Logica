void main() {
    vec2 uv = (gl_FragCoord.xy - 0.5 * u_resolution) / (0.5 * u_resolution.y);
    
    vec3 rayDir = normalize(u_camForward * u_focalLength +
                            u_camRight * uv.x +
                            u_camUp * uv.y);

    HitInfo hit = raycastVoxel(u_camPos, rayDir);

    float skyFactor = clamp(rayDir.z * 0.5 + 0.5, 0.0, 1.0);
    vec3 skyColor = mix(vec3(0.65, 0.78, 0.95), vec3(0.25, 0.45, 0.85), skyFactor);
    vec3 fogColor = vec3(0.55, 0.68, 0.88);
    float sigma = 0.008; // Мягкий туман под размер сетки 128 блоков

    if (!hit.hit) {
        vec2 tIntersect = intersectAABB(u_camPos, rayDir, vec3(0.0), vec3(u_gridSize));

        // Проверяем, что луч действительно пересекает рабочую область спереди камеры
        if (tIntersect.x <= tIntersect.y && tIntersect.y > 0.0) {
            vec3 forwardIntersectPos = u_camPos + rayDir * tIntersect.y;
            vec3 distToLine = abs(forwardIntersectPos - round(forwardIntersectPos));
            float line = min(max(distToLine.x, distToLine.y),
                         min(max(distToLine.x, distToLine.z), max(distToLine.y, distToLine.z)));

            if (line <= GRIDSIZE) {
                float dist = length(forwardIntersectPos - u_camPos);
                vec3 gridCol = mix(fogColor, vec3(0.08, 0.08, 0.12), exp(-dist * sigma));
                gl_FragColor = vec4(gridCol, 1.0);
                return;
            }
        }

        gl_FragColor = vec4(skyColor, 1.0);
        return;
    }

    SurfaceMaterial mat = getSurfaceMaterial(hit);
    vec3 color = mat.unlit ? mat.albedo : computeLighting(hit, -rayDir, mat);

    // Туман войны
    color = mix(fogColor, color, exp(-hit.distance * sigma));
    gl_FragColor = vec4(color, 1.0);
}