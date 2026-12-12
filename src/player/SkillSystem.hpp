#pragma once

#include <string>
#include <array>
#include "items/Item.hpp"

// ============================================
// СИСТЕМА НАВЫКОВ И СТАТИСТИКИ ФЕРМЫ (v2.2.0)
// ============================================

enum class SkillType {
    Herbalism = 0, // Травничество (полив, посадка, сбор урожая)
    Foraging  = 1, // Собирательство (рубка дубов, пней, камней, сорняков)
    Alchemy   = 2  // Алхимия (помол порошков и варка зелий)
};

struct SkillProgress {
    int level = 0;
    int xp = 0;
};

struct FarmStats {
    int cropsPlanted = 0;
    int cropsHarvested = 0;
    int berriesHarvested = 0;
    int chamomileHarvested = 0;
    int treesChopped = 0;
    int rocksBroken = 0;
    int weedsCleared = 0;
    int powdersGround = 0;
    int potionsBrewed = 0;
    int potionsUsed = 0;
    int silverItemsFound = 0;
    int goldItemsFound = 0;
    int questsCompleted = 0;
    int itemsSoldCount = 0;
    int totalGoldEarned = 0;
    int totalGoldSpent = 0;
};

class SkillSystem {
public:
    static constexpr int MAX_LEVEL = 10;
    static constexpr int SKILL_COUNT = 3;

    std::array<SkillProgress, SKILL_COUNT> skills;
    FarmStats stats;

    SkillSystem() = default;

    void reset();

    const SkillProgress& getSkill(SkillType type) const;
    SkillProgress& getSkill(SkillType type);

    int getLevel(SkillType type) const;
    int getXp(SkillType type) const;
    int getXpForNextLevel(int currentLevel) const;

    // Добавить опыт. Возвращает true при повышении уровня и записывает новый уровень.
    bool addXp(SkillType type, int amount, int& outNewLevel);

    // Бонусы Травничества
    float getSilverCropChance() const;
    float getGoldCropChance() const;
    ItemQuality rollCropQuality() const;
    float getHerbalismEnergySaveChance() const;

    // Бонусы Собирательства
    float getForagingBonusDropChance() const;
    float getForagingEnergySaveChance() const;

    // Бонусы Алхимии
    float getDoubleBrewChance() const;
    float getPotionUpgradeChance() const;

    static std::string getSkillName(SkillType type);
};
