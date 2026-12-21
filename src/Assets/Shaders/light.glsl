vec3 computeLighting(HitInfo hit, vec3 viewDir, SurfaceMaterial mat) {
    vec3 linearAlbedo = pow(max(mat.albedo, vec3(0.0)), vec3(2.2));

    vec3 sunDir = normalize(vec3(0.40, -0.50, 0.85));
    float sunFactor = max(dot(hit.normal, sunDir), 0.0);

    // Всякий эмбиентный свет
    vec3 hemiAmbient = mix(vec3(0.22, 0.24, 0.30), vec3(0.55, 0.62, 0.72), hit.normal.z * 0.5 + 0.5);
    vec3 totalDiffuse = hemiAmbient + vec3(1.15, 1.10, 1.00) * sunFactor;
    vec3 totalSpecular = vec3(0.0);

    for (int i = 0; i < u_lightCount; i++) {
        vec3 lightPos   = u_lightPosRad[i].xyz;
        float maxRadius = u_lightPosRad[i].w;
        vec3 lightColor = pow(max(u_lightColInt[i].rgb, vec3(0.0)), vec3(2.2));
        float intensity = u_lightColInt[i].w;

        vec3 toLight = lightPos - hit.hitPos;
        float r = length(toLight);
        if (r > maxRadius) continue;

        vec3 L = toLight / r;
        float NdotL = max(dot(hit.normal, L), 0.0);
        if (NdotL <= 0.0) continue;

        ivec3 lightVoxel = ivec3(floor(lightPos));
        HitInfo shadow = raycastVoxel(hit.hitPos + hit.normal * 0.002, L);
        if (shadow.hit && shadow.distance < r && shadow.mapPos != lightVoxel) {
            continue;
        }

        float window = 1.0 - (r / maxRadius);
        float attenuation = (intensity / (1.0 + 0.25 * r * r)) * (window * window);
        vec3 radiance = lightColor * attenuation;

        totalDiffuse += radiance * NdotL;

        vec3 H = normalize(L + viewDir);
        float spec = pow(max(dot(hit.normal, H), 0.0), mat.shininess);
        totalSpecular += radiance * spec * 0.5;
    }

    vec3 hdrColor = linearAlbedo * (totalDiffuse + mat.emissive) + totalSpecular;

    const float k = 1.2;
    const float whitePoint = 4.5;
    vec3 mapped = log(vec3(1.0) + k * hdrColor) / log(1.0 + k * whitePoint);
    mapped = clamp(mapped, 0.0, 1.0);

    return pow(mapped, vec3(1.0 / 2.2));
}