#pragma once
#include "world/TimeSystem.hpp"
#include "player/Player.hpp"
#include "items/Inventory.hpp"
#include "world/World.hpp"
#include "world/House.hpp"
#include "items/Chest.hpp"
#include "world/Furniture.hpp"
#include "alchemy/AlchemySystem.hpp"
#include "core/SoundManager.hpp"
#include "ui/FloatingText.hpp"
#include "items/ItemDatabase.hpp"
#include "ui/SleepReportUI.hpp"
#include "quests/QuestManager.hpp"
#include "core/SaveManager.hpp"
#include "player/SkillSystem.hpp"
#include <vector>

class DayNightCycle
{
public:
    static void sleepInBed(bool fullRest,
                           bool& isTransitioningSleep,
                           bool isTransitioningWake,
                           float& fadeTarget,
                           SleepReport& sleepReport,
                           SoundManager& sound);

    static void triggerSleep(bool fullRest,
                             SleepReport& sleepReport,
                             TimeSystem& timeSystem,
                             Player& player,
                             std::vector<Chest>& chests,
                             const ItemDatabase& itemDB,
                             bool& isInventoryOpen,
                             AlchemySystem& alchemy,
                             Chest* nearbyChest,
                             bool& isSleepNextHovered,
                             SkillSystem* skills = nullptr);

    static void wakeUpFromSleep(SleepReport& sleepReport,
                                TimeSystem& timeSystem,
                                World& world,
                                House& house,
                                Player& player,
                                QuestManager& quests,
                                Inventory& inv,
                                std::vector<Chest>& chests,
                                std::vector<Furniture>& furniture,
                                AlchemySystem& alchemy,
                                std::vector<FloatingText>& floatingTexts,
                                int currentSaveSlot,
                                std::vector<SaveSlotInfo>& cachedSaveSlots,
                                SkillSystem* skills = nullptr);
};
