#pragma once

// ============================================
// ТАЙЛ КАРТЫ И ТИПЫ ПОВЕРХНОСТИ / КУЛЬТУР
// ============================================
enum class TileType {
    Grass    = 0,
    Farmland = 1,
    Water    = 2,
    Path     = 3,
    Fence    = 4
};

enum class CropType {
    Berry     = 0,
    Chamomile = 1
};

struct Tile {
    TileType type = TileType::Grass;       // поверхность (трава, грядка, вода, тропинка, забор)
    int plantStage = 0;                    // 0 = пусто, 1 = семена, 2 = росток, 3 = куст, 4 = спелый урожай
    CropType cropType = CropType::Berry;   // культура (ягоды или ромашка)
    bool watered = false;                  // полито ли
    int daysGrown = 0;                     // сколько дней растёт
    int variant = 0;                       // случайный вариант для разнообразия
    bool overgrown = false;                // заросла ли грядка (если пустовала 5 дней -> нужна мотыга)
    int emptyDays = 0;                     // счётчик дней без посадки
    int plotId = -1;                       // -1 = вне участков, 0..3 = огородные загоны
};
