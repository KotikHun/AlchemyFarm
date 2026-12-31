#pragma once

#include <SFML/Graphics.hpp>
#include <array>
#include <string>
#include <vector>
#include "core/GameConstants.hpp"
#include "core/InteractionFeedback.hpp"
#include "world/Tile.hpp"
#include "player/Player.hpp"
#include "items/Inventory.hpp"
#include "world/WorldObject.hpp"
#include "world/Tree.hpp"
#include "world/DroppedItem.hpp"

class SkillSystem;

// ============================================
// ХАРАКТЕРИСТИКИ КУЛЬТУР (OCP-таблица)
// ============================================
struct CropSpec {
    CropType type = CropType::Berry;
    std::string harvestItemId;
    int harvestCount = 2;
    std::string seedItemId;
    int seedDropChancePct = 30;
    int harvestXp = 5;
    std::vector<int> stageByDay; // Индекс = daysGrown -> plantStage (1..4)

    int stageForDay(int days) const;
};

// ============================================
// ИГРОВОЙ МИР (КАРТА — ЧИСТАЯ МОДЕЛЬ ДАННЫХ И ПРАВИЛ)
// ============================================
// Отрисовка выделена в WorldRenderer, генерация — в WorldGenerator.

struct World {
    struct GardenPlot {
        int id = 0;
        int x0 = 0;
        int y0 = 0;
        int x1 = 0;
        int y1 = 0;
        bool unlocked = false;
        const char* name = "";
    };

    static const std::array<GardenPlot, 4>& getGardenPlots();
    static bool isPlotUnlocked(int plotId);
    static const CropSpec& getCropSpec(CropType type);

    static constexpr int WIDTH = 52;
    static constexpr int HEIGHT = 46;
    static constexpr float TILE_SIZE = GameConst::TILE_SIZE;

    std::array<std::array<Tile, WIDTH>, HEIGHT> map;
    std::vector<WorldObject> objects;
    std::vector<Tree> trees;

    World();
    void generateNewMap(int seed = 0);
    void updateGrowth();

    WorldObject* getObjectAt(int tx, int ty);
    bool removeObjectAt(int tx, int ty);
    static bool isBorderForestTile(int tx, int ty);
    bool hasTreeNear(int tx, int ty, int radius) const;

    std::vector<sf::FloatRect> getObstacles() const;

    void interact(Player& player,
                  const std::string& itemId,
                  Inventory& inv,
                  std::vector<DroppedItem>& droppedItems,
                  bool isRaining = false,
                  SkillSystem* skills = nullptr,
                  InteractionFeedback* feedback = nullptr);
};
