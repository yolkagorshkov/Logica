#version 130

uniform sampler2D u_shapeLookupTex;
uniform sampler2D u_shapeBoxesTex;
uniform sampler2D u_atlasTex;
uniform sampler2D u_boxUVsTex;

uniform vec2 u_iconSize;
uniform int  u_blockId;
uniform int  u_blockState;

vec2 intersectAABB(vec3 ro, vec3 rd, vec3 bMin, vec3 bMax) {
    vec3 invDir = 1.0 / rd;
    vec3 t0 = (bMin - ro) * invDir;
    vec3 t1 = (bMax - ro) * invDir;
    vec3 tS = min(t0, t1);
    vec3 tB = max(t0, t1);
    return vec2(max(max(tS.x, tS.y), tS.z), min(min(tB.x, tB.y), tB.z));
}

vec3 getBoxNormal(vec3 p, vec3 bMin, vec3 bMax) {
    vec3 c = (bMin + bMax) * 0.5;
    vec3 h = max((bMax - bMin) * 0.5, vec3(1e-5));
    vec3 d = (p - c) / h;
    vec3 ad = abs(d);
    if (ad.x >= ad.y && ad.x >= ad.z) return vec3(sign(d.x), 0.0, 0.0);
    if (ad.y >= ad.z)                 return vec3(0.0, sign(d.y), 0.0);
    return vec3(0.0, 0.0, sign(d.z));
}

void getBoxFaceAndUV(vec3 p, vec3 bMin, vec3 bMax, vec3 n, out int face, out vec2 uv) {
    vec3 local = clamp((p - bMin) / max(bMax - bMin, vec3(1e-5)), 0.0, 1.0);
    if      (n.x >  0.5) { face = 0; uv = vec2(local.y, 1.0 - local.z); }
    else if (n.x < -0.5) { face = 1; uv = vec2(local.y, 1.0 - local.z); }
    else if (n.y >  0.5) { face = 2; uv = vec2(local.x, 1.0 - local.z); }
    else if (n.y < -0.5) { face = 3; uv = vec2(local.x, 1.0 - local.z); }
    else if (n.z >  0.5) { face = 4; uv = vec2(local.x, 1.0 - local.y); }
    else                 { face = 5; uv = vec2(local.x, local.y);       }
}

void main() {
    vec2 screenUV = (gl_FragCoord.xy / u_iconSize) * 2.0 - 1.0;

    // Огтогональная проекция осей -Y, +X, +Z для прикольного вида в 3/4
    vec3 rayDir   = normalize(vec3(-1.0, 1.0, -0.82));
    vec3 camRight = normalize(cross(rayDir, vec3(0.0, 0.0, 1.0)));
    vec3 camUp    = normalize(cross(camRight, rayDir));

    float halfExtent = 0.92;
    vec3 rayOrigin = vec3(0.5) - rayDir * 3.0
                   + camRight * (screenUV.x * halfExtent)
                   + camUp    * (screenUV.y * halfExtent);

    vec4 lookup = texelFetch(u_shapeLookupTex, ivec2(u_blockState, u_blockId), 0);
    int startBox = int(round(lookup.x));
    int boxCount = int(round(lookup.y));

    float bestT = 1e20;
    vec3 bestNormal = vec3(0.0);
    vec2 bestUV = vec2(0.0);
    int bestBoxIdx = 0, bestFace = 0, bestSwapMask = 0;
    bool hit = false;

    for (int b = 0; b < boxCount; b++) {
        int tx = (startBox + b) * 2;
        vec4 rawMin = texelFetch(u_shapeBoxesTex, ivec2(tx + 0, 0), 0);
        vec4 rawMax = texelFetch(u_shapeBoxesTex, ivec2(tx + 1, 0), 0);

        vec2 tBox = intersectAABB(rayOrigin, rayDir, rawMin.xyz, rawMax.xyz);
        if (tBox.x <= tBox.y && tBox.y > 0.0 && tBox.x < bestT) {
            bestT = max(tBox.x, 0.0);
            hit = true;
            vec3 p = rayOrigin + rayDir * bestT;
            bestNormal = getBoxNormal(p, rawMin.xyz, rawMax.xyz);
            getBoxFaceAndUV(p, rawMin.xyz, rawMax.xyz, bestNormal, bestFace, bestUV);
            bestBoxIdx = startBox + b;
            bestSwapMask = int(round(rawMin.w));
        }
    }

    if (!hit) {
        gl_FragColor = vec4(0.0);
        return;
    }

    vec4 rect = texelFetch(u_boxUVsTex, ivec2(bestFace, bestBoxIdx), 0);
    vec2 uv = (((uint(bestSwapMask) >> uint(bestFace)) & 1u) != 0u) ? bestUV.yx : bestUV;
    vec2 fpx = rect.xy + uv * rect.zw;
    ivec2 px = ivec2(clamp(floor(fpx), min(rect.xy, rect.xy + rect.zw),
                                       max(rect.xy, rect.xy + rect.zw) - vec2(1.0)));

    vec3 texColor = texelFetch(u_atlasTex, px, 0).rgb;

    // Свет чтобы было хоть что-то видно
    vec3 lightDir = normalize(vec3(0.45, -0.55, 0.85));
    float shade = 0.55 + 0.50 * max(dot(bestNormal, lightDir), 0.0);
    gl_FragColor = vec4(clamp(texColor * shade, 0.0, 1.0), 1.0);
}