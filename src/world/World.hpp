#pragma once

#include <SFML/Graphics.hpp>
#include <array>
#include <vector>
#include <memory>
#include "world/Tile.hpp"
#include "player/Player.hpp"
#include "items/Inventory.hpp"
#include "world/WorldObject.hpp"
#include "world/Tree.hpp"
#include "world/DroppedItem.hpp"
#include "ui/FloatingText.hpp"

class SoundManager;
class SkillSystem;

// ============================================
// ИГРОВОЙ МИР (КАРТА)
// ============================================
// Хранит тайлы, водоем, объекты расчистки, деревья и посевы.

struct World {
    // Спрайт травы (атлас 8 вариантов 32x32)
    sf::Texture grassTexture;
    std::unique_ptr<sf::Sprite> grassSprite;

    // Спрайт тропинок (автотайл-атлас 192x96)
    sf::Texture pathTexture;
    std::unique_ptr<sf::Sprite> pathSprite;

    // Спрайт грядки
    sf::Texture farmlandTexture;
    std::unique_ptr<sf::Sprite> farmlandSprite;

    // Спрайт воды
    sf::Texture waterTexture;
    std::unique_ptr<sf::Sprite> waterSprite;

    // Спрайты декораций (камни, сорняки, пни)
    sf::Texture decorTexture;
    std::unique_ptr<sf::Sprite> decorSprite;

    // Спрайт дерева (Oak Tree 128x160)
    sf::Texture treeTexture;
    std::unique_ptr<sf::Sprite> treeSprite;

    // Спрайт саженца дуба (Sapling 32x32)
    sf::Texture saplingTexture;
    std::unique_ptr<sf::Sprite> saplingSprite;

    // Спрайт посевов ягод (Spring Crops, 4 стадии роста)
    sf::Texture cropsTexture;
    std::unique_ptr<sf::Sprite> cropsSprite;

    // Спрайт посевов ромашки (Chamomile, 4 стадии роста: 128x32)
    sf::Texture chamomileTexture;
    std::unique_ptr<sf::Sprite> chamomileSprite;

    // Спрайт лунки/присыпанного холмика для посаженных семян (32x32)
    sf::Texture seedMoundTexture;
    std::unique_ptr<sf::Sprite> seedMoundSprite;

    // Сглаженная присыпанная борозда под выросшим растением (32x32)
    sf::Texture furrowFillTexture;
    std::unique_ptr<sf::Sprite> furrowFillSprite;

    // Деревянный забор (16-вариантный автотайл 128x128)
    sf::Texture fenceTexture;
    std::unique_ptr<sf::Sprite> fenceSprite;

    // Заросшая грядка (64x32, 2 варианта поверх грядки)
    sf::Texture overgrownSoilTexture;
    std::unique_ptr<sf::Sprite> overgrownSoilSprite;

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

    // Сбалансированный размер фермы (52x46)
    static constexpr int WIDTH = 52;
    static constexpr int HEIGHT = 46;
    static constexpr float TILE_SIZE = 32.f;

    std::array<std::array<Tile, WIDTH>, HEIGHT> map;
    std::vector<WorldObject> objects;
    std::vector<Tree> trees;

    World();
    void generateNewMap(int seed = 0);

    void draw(sf::RenderWindow& window);
    void drawTrees(sf::RenderWindow& window, const Player& player);
    void drawTreesBehind(sf::RenderWindow& window, const Player& player);
    void drawTreesInFront(sf::RenderWindow& window, const Player& player);
    void drawSingleTree(sf::RenderWindow& window, const Tree& tr, const Player& player);
    void drawFencesBehind(sf::RenderWindow& window, const Player& player);
    void drawFencesInFront(sf::RenderWindow& window, const Player& player);
    void drawSingleFence(sf::RenderWindow& window, int tx, int ty);
    void updateGrowth();

    WorldObject* getObjectAt(int tx, int ty);
    bool removeObjectAt(int tx, int ty);
    static bool isBorderForestTile(int tx, int ty);
    bool hasTreeNear(int tx, int ty, int radius) const;

    std::vector<sf::FloatRect> getObstacles() const;

    void interact(Player& player, const std::string& itemId, Inventory& inv, std::vector<DroppedItem>& droppedItems, bool isRaining = false, SoundManager* sound = nullptr, SkillSystem* skills = nullptr, std::vector<FloatingText>* floatingTexts = nullptr);

    sf::IntRect getFarmlandRect(int x, int y) const;
    sf::IntRect getWaterRect(int x, int y) const;
};
