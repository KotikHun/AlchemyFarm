#pragma once

struct World;

// ============================================
// ГЕНЕРАТОР КАРТЫ ФЕРМЫ
// ============================================

class WorldGenerator {
public:
    static void generateFarm(World& world, int seed = 0);
};
