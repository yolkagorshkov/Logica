#pragma once
#include "Core/Architecture/MathTypes.hpp"
#include "Core/Architecture/BoxUV.hpp"

enum BlockId : uint8_t {
    Air = 0,
    SolidConductive,    // Обычный блок (проводит сигнал)
    SolidNonConductive, // Стекло (не проводит сигнал)
    Wire,               // Провод
    Generator,          // Постоянный источник (аналог красного факела)
    Lever,              // Рычаг
    Button,             // Кнопка
    //Repeater,           // Повторитель
    //Comparator,         // Компаратор
    Lamp,               // Лампа
    //Piston,             // Обычный поршень
    //StickyPiston,       // Липкий поршень
    //PistonHead,         // Выдвинутая головка поршня
    Count               // Счетчик блоков
};
static_assert(sizeof(BlockId) == 1);


struct Voxel {
    BlockId id = BlockId::Air;
    uint8_t power = 0; // [0..15]
    Direction facing = Direction::N; // Битмаска
    uint8_t state = 0; // Универсальный байт состояния:
                       // - для провода: 4-битная маска соседей (N, E, S, W)
                       // - для повторителя: биты 0..1 = задержка (0..3), бит 2 = заблокирован
                       // - для компаратора: бит 0 = режим вычитания
                       // - для поршня: бит 0 = выдвинут
                       // - для стройблоков/ламп: индекс краски (0..7)

    Voxel(BlockId _id = BlockId::Air, Direction _facing=Direction::N,
          uint8_t _power=0, uint8_t _state=0) :
          id(_id), facing(_facing), power(_power), state(_state) {} 

    uint32_t packToRGBA() const {
        // можно return std::bit_cast<uint32_t>(*this);
        uint8_t r = static_cast<uint8_t>(id);
        uint8_t g = power;
        uint8_t b = static_cast<uint8_t>(facing);
        uint8_t a = state;
        return (a << 24) | (b << 16) | (g << 8) | r;
    }
};
static_assert(sizeof(Voxel) == 4, "Voxel must be packed into 4 bytes");