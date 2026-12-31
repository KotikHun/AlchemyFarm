#pragma once

#include <SFML/System/Clock.hpp>
#include <string>
#include <vector>
#include "world/Furniture.hpp"
#include "items/Chest.hpp"

struct World;
class House;
struct Player;
struct Inventory;
struct ItemDatabase;
struct FloatingText;
struct DroppedItem;

// ============================================
// СИСТЕМА РАЗМЕЩЕНИЯ И ДЕМОНТАЖА МЕБЕЛИ (логика)
// ============================================
// Отрисовка выделена в PlacementRenderer.

class PlacementSystem {
public:
    bool isPlacementValid(const std::string& itemId,
                          int tx,
                          int ty,
                          const House& house,
                          const World& world,
                          const Player& player,
                          const std::vector<Chest>& chests,
                          const std::vector<Furniture>& furniture,
                          const ItemDatabase& itemDB,
                          std::string* outReason = nullptr) const;

    bool tryPlaceFurnitureAt(const std::string& itemId,
                             int tx,
                             int ty,
                             House& house,
                             const World& world,
                             Player& player,
                             Inventory& inv,
                             std::vector<Chest>& chests,
                             std::vector<Furniture>& furniture,
                             std::vector<FloatingText>& floatingTexts,
                             const ItemDatabase& itemDB);

    bool tryPlaceFurniture(const std::string& itemId,
                           House& house,
                           const World& world,
                           Player& player,
                           Inventory& inv,
                           std::vector<Chest>& chests,
                           std::vector<Furniture>& furniture,
                           std::vector<FloatingText>& floatingTexts,
                           const ItemDatabase& itemDB);

    // Трекинг демонтажа (3 быстрых удара инструментом)
    int hitTargetType = 0; // 0 = none, 1 = chest, 2 = furniture
    size_t hitTargetIndex = 0;
    int hitCount = 0;
    sf::Clock hitTimer;

    bool tryPickupFurniture(const House& house,
                            Player& player,
                            Inventory& inv,
                            std::vector<Chest>& chests,
                            std::vector<Furniture>& furniture,
                            std::vector<FloatingText>& floatingTexts,
                            const ItemDatabase& itemDB,
                            Chest*& nearbyChest,
                            int& nearbyFurnitureIdx,
                            std::vector<DroppedItem>* droppedItems = nullptr);
};
