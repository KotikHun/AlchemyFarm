#pragma once

#include <array>
#include <string>
#include <vector>
#include <cmath>

// ============================================
// КАЧЕСТВО ПРЕДМЕТА (v2.2.0)
// ============================================
enum class ItemQuality {
    Normal = 0,
    Silver = 1,
    Gold   = 2
};

inline float getQualityMultiplier(ItemQuality q)
{
    switch (q)
    {
    case ItemQuality::Silver: return 1.25f;
    case ItemQuality::Gold:   return 1.50f;
    default:                  return 1.0f;
    }
}

inline float getPotionQualityMultiplier(ItemQuality q)
{
    switch (q)
    {
    case ItemQuality::Silver: return 1.10f;
    case ItemQuality::Gold:   return 1.20f;
    default:                  return 1.0f;
    }
}

inline int applyQualityPrice(int basePrice, ItemQuality q)
{
    if (basePrice <= 0) return 0;
    return static_cast<int>(std::round(static_cast<float>(basePrice) * getQualityMultiplier(q)));
}

inline std::string getQualityTag(ItemQuality q)
{
    switch (q)
    {
    case ItemQuality::Silver: return " [Серебро]";
    case ItemQuality::Gold:   return " [Золото]";
    default:                  return "";
    }
}

// ============================================
// ХАРАКТЕРИСТИКИ РАСХОДНИКОВ, ИКОНОК И МЕБЕЛИ
// ============================================
struct ConsumableSpec {
    bool isConsumable = false;
    float energy = 0.f;
    bool protectSleep = false;
    float regenTime = 0.f;
    float regenRate = 0.f;
    float speedTime = 0.f;
    float speedMult = 1.4f;
    int growthRadius = 0;
    bool returnsEmptyFlask = false;
    float floatingDuration = 1.6f;
    std::array<int, 3> floatingColor = { 255, 255, 255 };
    std::string customMessage;
};

struct IconSpec {
    std::string path;
    std::array<int, 3> fallbackColor = { 120, 120, 120 };
    std::string fallbackLetter = "?";
};

struct FurnitureSpec {
    bool isFurniture = false;
    bool insideOnly = false;
    bool passable = false;
    float width = 32.f;
    float height = 32.f;
    float obsOffsetX = 0.f;
    float obsOffsetY = 0.f;
    float obsWidth = 32.f;
    float obsHeight = 32.f;
    float originOffsetX = 0.f;
    float originOffsetY = 0.f;
    float sortOffsetY = 32.f;
    int tileWidth = 1;
    int tileHeight = 1;
    std::string interactPrompt;
};

struct CraftingIngredient {
    std::string itemId;
    int count = 1;
};

struct CraftingRecipe {
    std::string resultId;
    int resultCount = 1;
    std::string displayName;
    std::string costText;
    std::string missingText;
    std::string craftedMessage;
    std::array<int, 3> messageColor = { 255, 220, 100 };
    std::vector<CraftingIngredient> ingredients;
};

// ============================================
// ПРЕДМЕТ
// ============================================
// Данные о типе предмета (загружаются из items.json).
struct ItemData {
    std::string id;           // "hoe", "seeds"
    std::string name;         // "Мотыга", "Семена"
    int maxStack = 1;         // 1 или 99
    bool isTool = false;      // true = инструмент
    std::string category;     // "Инструмент", "Зелье", "Алхимия", "Мебель"
    std::string description;  // Подробное описание предмета
    std::string effects;      // Описание эффектов и применения
    int sellPrice = 0;        // Стоимость продажи в ящик сбыта (золото)

    IconSpec icon;
    ConsumableSpec consumable;
    FurnitureSpec furniture;
};

// ============================================
// КОНКРЕТНЫЙ ПРЕДМЕТ В СЛОТЕ
// ============================================
struct Item {
    std::string id;                              // "" = пусто
    int count = 0;                               // сколько (для стека)
    ItemQuality quality = ItemQuality::Normal;   // качество (Normal / Silver / Gold)

    bool isEmpty() const { return id.empty() || count <= 0; }
};
