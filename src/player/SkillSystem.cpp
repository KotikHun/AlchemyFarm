#include "player/SkillSystem.hpp"
#include <algorithm>
#include <cstdlib>

namespace {
    constexpr int XP_THRESHOLDS[SkillSystem::MAX_LEVEL] = {
        140,  // 0 -> 1
        320,  // 1 -> 2
        560,  // 2 -> 3
        860,  // 3 -> 4
        1220, // 4 -> 5
        1650, // 5 -> 6
        2150, // 6 -> 7
        2750, // 7 -> 8
        3450, // 8 -> 9
        4250  // 9 -> 10
    };
}

void SkillSystem::reset()
{
    for (auto& s : skills)
    {
        s.level = 0;
        s.xp = 0;
    }
    stats = FarmStats{};
}

const SkillProgress& SkillSystem::getSkill(SkillType type) const
{
    return skills[static_cast<int>(type)];
}

SkillProgress& SkillSystem::getSkill(SkillType type)
{
    return skills[static_cast<int>(type)];
}

int SkillSystem::getLevel(SkillType type) const
{
    return skills[static_cast<int>(type)].level;
}

int SkillSystem::getXp(SkillType type) const
{
    return skills[static_cast<int>(type)].xp;
}

int SkillSystem::getXpForNextLevel(int currentLevel) const
{
    if (currentLevel >= MAX_LEVEL) return 0;
    int idx = std::clamp(currentLevel, 0, MAX_LEVEL - 1);
    return XP_THRESHOLDS[idx];
}

bool SkillSystem::addXp(SkillType type, int amount, int& outNewLevel)
{
    if (amount <= 0) return false;
    SkillProgress& sp = getSkill(type);
    if (sp.level >= MAX_LEVEL)
    {
        outNewLevel = sp.level;
        return false;
    }

    sp.xp += amount;
    bool leveledUp = false;
    while (sp.level < MAX_LEVEL)
    {
        int need = getXpForNextLevel(sp.level);
        if (sp.xp >= need)
        {
            sp.xp -= need;
            sp.level++;
            leveledUp = true;
        }
        else
        {
            break;
        }
    }

    if (sp.level >= MAX_LEVEL)
    {
        sp.xp = 0;
    }

    outNewLevel = sp.level;
    return leveledUp;
}

float SkillSystem::getSilverCropChance() const
{
    // Более сложный баланс: от 5% на 0 ур. до 20% на 10 ур.
    return 0.05f + 0.015f * static_cast<float>(getLevel(SkillType::Herbalism));
}

float SkillSystem::getGoldCropChance() const
{
    // От 0% на 0 ур. до 10% на 10 ур.
    return 0.01f * static_cast<float>(getLevel(SkillType::Herbalism));
}

ItemQuality SkillSystem::rollCropQuality() const
{
    int roll = std::rand() % 1000;
    int goldCutoff = static_cast<int>(getGoldCropChance() * 1000.f);
    int silverCutoff = goldCutoff + static_cast<int>(getSilverCropChance() * 1000.f);

    if (roll < goldCutoff) return ItemQuality::Gold;
    if (roll < silverCutoff) return ItemQuality::Silver;
    return ItemQuality::Normal;
}

float SkillSystem::getHerbalismEnergySaveChance() const
{
    // До 20% шанса не потратить энергию при поливе/вскопке/посадке
    return 0.02f * static_cast<float>(getLevel(SkillType::Herbalism));
}

float SkillSystem::getForagingBonusDropChance() const
{
    // До 25% шанса получить +1 доп. ресурс с дерева/камня/пня
    return 0.025f * static_cast<float>(getLevel(SkillType::Foraging));
}

float SkillSystem::getForagingEnergySaveChance() const
{
    // До 20% шанса сберечь энергию при рубке/добыче
    return 0.02f * static_cast<float>(getLevel(SkillType::Foraging));
}

float SkillSystem::getDoubleBrewChance() const
{
    // До 15% шанса сварить 2 зелья вместо 1
    return 0.015f * static_cast<float>(getLevel(SkillType::Alchemy));
}

float SkillSystem::getPotionUpgradeChance() const
{
    // До 20% шанса повысить качество сваренного зелья на 1 ступень
    return 0.02f * static_cast<float>(getLevel(SkillType::Alchemy));
}

std::string SkillSystem::getSkillName(SkillType type)
{
    switch (type)
    {
    case SkillType::Herbalism: return "Травничество";
    case SkillType::Foraging:  return "Собирательство";
    case SkillType::Alchemy:   return "Алхимия";
    default:                   return "Навык";
    }
}
