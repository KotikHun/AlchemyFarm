#pragma once

#include <array>
#include <string>
#include "items/Item.hpp"

enum class InventoryTab {
    Backpack,
    Crafting,
    Journal,
    Skills,
    Stats
};

// ============================================
// ИНВЕНТАРЬ ИГРОКА
// ============================================
// 36 слотов: 0-8 хотбар, 9-35 рюкзак.
// Слот = Item (id + count). Пустой = id "".

struct Inventory {
    static constexpr int SIZE = 36;
    static constexpr int HOTBAR_SIZE = 9;

    std::array<Item, SIZE> slots;

    // Добавить предмет с учетом качества. true = уместилось.
    bool addItem(const std::string& id, int count, int maxStack, ItemQuality quality = ItemQuality::Normal);

    // Убрать предмет (умно: сначала обычные, затем серебряные, затем золотые).
    bool removeItem(const std::string& id, int count);

    // Убрать предмет строго указанного качества.
    bool removeItemWithQuality(const std::string& id, int count, ItemQuality quality);

    // Убрать count штук из конкретного слота инвентаря.
    bool removeFromSlot(int index, int count);

    // Сколько всего в инвентаре (всех качеств) и конкретного качества.
    int countItem(const std::string& id) const;
    int countItemWithQuality(const std::string& id, ItemQuality quality) const;

    // Получить слот (для UI и т.д.).
    const Item& getSlot(int index) const;

    // Установить слот (для drag&drop позже).
    void setSlot(int index, const Item& item);
};