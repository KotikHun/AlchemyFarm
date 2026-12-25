#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include "items/Item.hpp"

// ============================================
// БАЗА ПРЕДМЕТОВ
// ============================================
// Загружает items.json и предоставляет доступ
// к данным предметов по id.

struct ItemDatabase {
    std::vector<ItemData> items;
    std::unordered_map<std::string, int> idToIndex;  // "hoe" -> 0
    std::vector<CraftingRecipe> craftingRecipes;

    // Загрузить из файла. true = успех.
    bool loadFromFile(const std::string& path);

    // Загрузить рецепты верстака из recipes.json. true = успех.
    bool loadCraftingRecipes(const std::string& path);

    // Найти данные предмета по id. nullptr = не найден.
    const ItemData* find(const std::string& id) const;

    // Максимальный размер стека (если не найден — fallback).
    int getMaxStack(const std::string& id, int fallback = 99) const;

    // Является ли предмет устанавливаемой мебелью.
    bool isFurniture(const std::string& id) const;
};