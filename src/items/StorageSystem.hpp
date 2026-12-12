#pragma once
#include "items/Inventory.hpp"
#include "items/Chest.hpp"
#include "items/ItemDatabase.hpp"
#include "ui/FloatingText.hpp"
#include <SFML/Graphics.hpp>
#include <vector>

class StorageSystem
{
public:
    static bool transferToChest(Inventory& srcInv,
                                int srcSlot,
                                Chest& chest,
                                const ItemDatabase& itemDB,
                                std::vector<FloatingText>& floatingTexts,
                                sf::Vector2f playerPos);

    static bool transferToPlayer(Chest& chest,
                                 int chestSlot,
                                 Inventory& playerInv,
                                 const ItemDatabase& itemDB);

    static bool transferBetweenHotbarAndBackpack(Inventory& inv,
                                                 int srcSlot,
                                                 const ItemDatabase& itemDB);

    // Перенести из инвентаря (слоты 0..35, кроме инструментов) все предметы, чей id уже есть в сундуке
    static int transferMatchingToChest(Inventory& srcInv,
                                       Chest& chest,
                                       const ItemDatabase& itemDB);
};
