#version 130

#define MAX_LIGHTS 64
#define MAX_BLOCKS 16
#define MAX_STATES 64
#define GRIDSIZE 0.01
#define TILE_SIZE 10

uniform sampler2D u_worldTex;
uniform vec2 u_resolution;
uniform ivec3 u_gridSize;

uniform vec3 u_camPos;
uniform vec3 u_camForward;
uniform vec3 u_camRight;
uniform vec3 u_camUp;
uniform float u_focalLength;

// Источники света
uniform int u_lightCount;
uniform vec4 u_lightPosRad[MAX_LIGHTS];
uniform vec4 u_lightColInt[MAX_LIGHTS];

// Таблица материалов (загружается 1 раз при старте)
uniform vec4 u_matColorShine[MAX_BLOCKS];
uniform vec4 u_matEmissive[MAX_BLOCKS];

// Таблица геометрии AABB (загружается 1 раз при старте)
uniform sampler2D u_shapeLookupTex; // Размер 64 x 16 (X = state, Y = id)
uniform sampler2D u_shapeBoxesTex;  // Размер N x 1  (2 текселя на AABB)

// Атлас текстурок
uniform sampler2D u_atlasTex;  // Общий атлас всех PNG
uniform sampler2D u_boxUVsTex; // 12 x totalBoxes (RGBA32F)

// Прицел
uniform bool u_hasHit;
uniform ivec3 u_hitPos;

struct Voxel {
    uint id;
    uint power;
    uint facing;
    uint state;
};

struct HitInfo {
    bool hit;
    ivec3 mapPos;
    vec3 normal;
    vec3 hitPos;
    float distance;
    Voxel voxel;
    vec2 uv;       // Локальные UV грани [0..1]
    int boxIdx;    // Индекс попавшего AABB (строка в u_boxUVsTex)
    int face;      // Номер грани 0..5
    int swapMask;  // 6-битная маска swapUV для этого AABB
    float edgeDist;
};

struct SurfaceMaterial {
    vec3 albedo;
    float shininess;
    float emissive;
    bool unlit;
};

Voxel getVoxel(ivec3 pos) {
    int index = pos.x + pos.y * u_gridSize.x + pos.z * u_gridSize.x * u_gridSize.y;
    int texWidth = textureSize(u_worldTex, 0).x;
    ivec2 uv = ivec2(index % texWidth, index / texWidth);
    uvec4 raw = uvec4(round(texelFetch(u_worldTex, uv, 0) * 255.0));
    return Voxel(raw.r, raw.g, raw.b, raw.a);
}