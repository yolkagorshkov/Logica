#pragma once
#include <cstddef>
#include <cmath>
#include "Core/Architecture/Settings.hpp"
#include "Core/Architecture/MathTypes.hpp"
#include <SFML/Graphics.hpp>

enum Face : uint8_t {
    PosX = 0, // E (+X)
    NegX = 1, // W (-X)
    PosY = 2, // N (+Y)
    NegY = 3, // S (-Y)
    PosZ = 4, // U (+Z)
    NegZ = 5  // D (-Z)
};

// Прямоугольник внутри конкретной PNG-текстуры (в пикселях)
struct FaceUV {
    int x = 0, y = 0;   // Левый верхний угол грани в PNG
    int w = 1, h = 1;   // Размер грани в пикселях
    bool flipU  = false;
    bool flipV  = false;
    bool swapUV = false; // Поворот UV на 90° (нужно для W/E креста, перекладины и веток провода)
};

using BoxUV = std::array<FaceUV, 6>;

struct AABB {
    vec3f min, max;
    BoxUV uv{};
    TextureId texOff = TextureId::Inherit;
    TextureId texOn  = TextureId::Inherit;
};


// Крестообразная развертка (блоки и их товарищи)
//       N (w x h)
// W(hxl) U(wxl) E(hxl)
//       S (w x h)
//       D (w x l)
// Кубы: (10,10,10) -> 30x40 | Генератор: (10,10,6) -> 22x32 | Основание рычага: (10,10,3) -> 16x26
inline BoxUV makeCrossUVs(int w, int l, int h) {
    BoxUV uv{};
    uv[Face::PosZ] = {h,     h,         w, l, false, false, false}; // U
    uv[Face::PosY] = {h,     0,         w, h, false, true,  false}; // N (перевернут по V при сгибе)
    uv[Face::NegY] = {h,     h + l,     w, h, false, false, false}; // S
    uv[Face::NegZ] = {h,     2 * h + l, w, l, false, false, false}; // D
    uv[Face::NegX] = {0,     h,         h, l, true,  true,  true};  // W (лежит на боку)
    uv[Face::PosX] = {h + w, h,         h, l, false, true,  true};  // E (лежит на боку)
    return uv;
}

// 2. Развертка штыря/перекладины (# T # # / = = = = / # T # #):
// Для 8x12: cap = 2, len = 8. longAxis: 0 = X (перекладина), 2 = Z (штырь)
inline BoxUV makeRodUVs(int cap, int len, int longAxis) {
    BoxUV uv{};
    FaceUV topCap{cap, 0,         cap, cap};
    FaceUV botCap{cap, cap + len, cap, cap};

    if (longAxis == 2) { // Вытянут вдоль Z (LeverRod)
        uv[Face::PosZ] = topCap;
        uv[Face::NegZ] = botCap;
        uv[Face::NegX] = {0 * cap, cap, cap, len, false, false, false};
        uv[Face::PosY] = {1 * cap, cap, cap, len, false, false, false};
        uv[Face::PosX] = {2 * cap, cap, cap, len, false, false, false};
        uv[Face::NegY] = {3 * cap, cap, cap, len, false, false, false};
    } else { // Вытянут вдоль X (LeverBar)
        uv[Face::PosX] = topCap;
        uv[Face::NegX] = botCap;
        uv[Face::PosY] = {0 * cap, cap, cap, len, false, false, true};
        uv[Face::PosZ] = {1 * cap, cap, cap, len, false, false, true};
        uv[Face::NegY] = {2 * cap, cap, cap, len, false, false, true};
        uv[Face::NegZ] = {3 * cap, cap, cap, len, false, false, true};
    }
    return uv;
}

// Провод. С ним все ясно: треш
inline BoxUV makeWireUVs(FaceUV capRect, FaceUV sideRect, int branchAxis) {
    BoxUV uv{};
    if (branchAxis == -1) {
        uv.fill(capRect);
        return uv;
    }

    FaceUV sideRot = sideRect;
    sideRot.swapUV = true;

    if (branchAxis == 0) { // Ветка X (E/W)
        uv[Face::PosX] = capRect;  uv[Face::NegX] = capRect;
        uv[Face::PosY] = sideRect; uv[Face::NegY] = sideRect;
        uv[Face::PosZ] = sideRect; uv[Face::NegZ] = sideRect;
    } else if (branchAxis == 1) { // Ветка Y (N/S)
        uv[Face::PosY] = capRect;  uv[Face::NegY] = capRect;
        uv[Face::PosX] = sideRect; uv[Face::NegX] = sideRect;
        uv[Face::PosZ] = sideRot;  uv[Face::NegZ] = sideRot;
    } else { // Ветка Z (U/D)
        uv[Face::PosZ] = capRect;  uv[Face::NegZ] = capRect;
        uv[Face::PosX] = sideRot;  uv[Face::NegX] = sideRot;
        uv[Face::PosY] = sideRot;  uv[Face::NegY] = sideRot;
    }
    return uv;
}