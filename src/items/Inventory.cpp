#include "items/Inventory.hpp"

// ============================================
// ДОБАВИТЬ ПРЕДМЕТ (с учетом качества)
// ============================================
bool Inventory::addItem(const std::string& id, int count, int maxStack, ItemQuality quality)
{
    if (id.empty() || count <= 0) return false;
    if (maxStack <= 0) maxStack = 1;

    // 1. Сначала ищем стеки с тем же id И тем же качеством, где есть место
    for (auto& slot : slots)
    {
        if (slot.id == id && slot.quality == quality && slot.count < maxStack)
        {
            int space = maxStack - slot.count;
            int toAdd = (count < space) ? count : space;
            slot.count += toAdd;
            count -= toAdd;
            if (count <= 0) return true;
        }
    }

    // 2. Потом ищем пустые слоты
    for (auto& slot : slots)
    {
        if (slot.isEmpty())
        {
            int toAdd = (count < maxStack) ? count : maxStack;
            slot.id = id;
            slot.count = toAdd;
            slot.quality = quality;
            count -= toAdd;
            if (count <= 0) return true;
        }
    }

    // 3. Если осталось — вернуть false (не уместилось)
    return count <= 0;
}

// ============================================
// УБРАТЬ ПРЕДМЕТ (сначала обычные, потом серебро, потом золото)
// ============================================
bool Inventory::removeItem(const std::string& id, int count)
{
    if (id.empty() || count <= 0) return false;

    // Проверяем, хватает ли
    if (countItem(id) < count) return false;

    const ItemQuality order[3] = { ItemQuality::Normal, ItemQuality::Silver, ItemQuality::Gold };
    for (ItemQuality q : order)
    {
        for (auto& slot : slots)
        {
            if (slot.id == id && slot.quality == q && slot.count > 0)
            {
                int toRemove = (count < slot.count) ? count : slot.count;
                slot.count -= toRemove;
                count -= toRemove;

                if (slot.count <= 0)
                {
                    slot.id.clear();
                    slot.count = 0;
                    slot.quality = ItemQuality::Normal;
                }

                if (count <= 0) return true;
            }
        }
    }

    return count <= 0;
}

bool Inventory::removeItemWithQuality(const std::string& id, int count, ItemQuality quality)
{
    if (id.empty() || count <= 0) return false;
    if (countItemWithQuality(id, quality) < count) return false;

    for (auto& slot : slots)
    {
        if (slot.id == id && slot.quality == quality && slot.count > 0)
        {
            int toRemove = (count < slot.count) ? count : slot.count;
            slot.count -= toRemove;
            count -= toRemove;

            if (slot.count <= 0)
            {
                slot.id.clear();
                slot.count = 0;
                slot.quality = ItemQuality::Normal;
            }
            if (count <= 0) return true;
        }
    }
    return count <= 0;
}

bool Inventory::removeFromSlot(int index, int count)
{
    if (index < 0 || index >= SIZE || count <= 0) return false;
    Item& slot = slots[index];
    if (slot.isEmpty() || slot.count < count) return false;

    slot.count -= count;
    if (slot.count <= 0)
    {
        slot.id.clear();
        slot.count = 0;
        slot.quality = ItemQuality::Normal;
    }
    return true;
}

// ============================================
// ПОСЧИТАТЬ ПРЕДМЕТ
// ============================================
int Inventory::countItem(const std::string& id) const
{
    int total = 0;
    for (const auto& slot : slots)
    {
        if (slot.id == id)
            total += slot.count;
    }
    return total;
}

int Inventory::countItemWithQuality(const std::string& id, ItemQuality quality) const
{
    int total = 0;
    for (const auto& slot : slots)
    {
        if (slot.id == id && slot.quality == quality)
            total += slot.count;
    }
    return total;
}

// ============================================
// ДОСТУП К СЛОТУ
// ============================================
const Item& Inventory::getSlot(int index) const
{
    return slots[index];
}

// ============================================
// УСТАНОВИТЬ СЛОТ
// ============================================
void Inventory::setSlot(int index, const Item& item)
{
    slots[index] = item;
}