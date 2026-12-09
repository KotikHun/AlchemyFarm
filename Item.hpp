#pragma once

#include <string>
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

inline std::string getQualityName(ItemQuality q)
{
    switch (q)
    {
    case ItemQuality::Silver: return "Серебряное качество (+25%)";
    case ItemQuality::Gold:   return "Золотое качество (+50%)";
    default:                  return "Обычное качество";
    }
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
