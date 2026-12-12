#pragma once
#include "player/Player.hpp"
#include "items/Inventory.hpp"
#include "world/World.hpp"
#include "world/House.hpp"
#include "items/Chest.hpp"
#include "world/Furniture.hpp"
#include "alchemy/AlchemySystem.hpp"
#include "core/SoundManager.hpp"
#include "items/ItemDatabase.hpp"
#include "ui/FloatingText.hpp"
#include "items/PlacementSystem.hpp"
#include "player/SkillSystem.hpp"
#include <SFML/Graphics.hpp>
#include <vector>
#include <string>

class PlayerInteractionController
{
public:
    static bool handleUseAction(Player& player,
                                Inventory& inv,
                                int activeSlot,
                                World& world,
                                House& house,
                                std::vector<Chest>& chests,
                                std::vector<Furniture>& furniture,
                                Chest* nearbyChest,
                                int nearbyFurnitureIdx,
                                AlchemySystem& alchemy,
                                PlacementSystem& placement,
                                SoundManager& sound,
                                const ItemDatabase& itemDB,
                                std::vector<FloatingText>& floatingTexts,
                                std::vector<DroppedItem>& droppedItems,
                                bool& isTransitioningSleep,
                                bool isTransitioningWake,
                                float& fadeTarget,
                                struct SleepReport& sleepReport,
                                bool isRaining = false,
                                SkillSystem* skills = nullptr);

    static bool handleDropItem(Player& player,
                               Inventory& inv,
                               int activeSlot,
                               std::vector<DroppedItem>& droppedItems);

    static bool handleConsumeOrUseItem(Player& player,
                                       Inventory& inv,
                                       int activeSlot,
                                       World& world,
                                       House& house,
                                       std::vector<Chest>& chests,
                                       std::vector<Furniture>& furniture,
                                       PlacementSystem& placement,
                                       const ItemDatabase& itemDB,
                                       std::vector<FloatingText>& floatingTexts,
                                       SkillSystem* skills = nullptr);
};
