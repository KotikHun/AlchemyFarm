#include "items/StorageSystem.hpp"
#include <algorithm>

namespace {
    // Общий помощник переноса стека src в диапазон слотов [rangeStart, rangeEnd)
    bool transferToSlotRange(Inventory& dstInv, int rangeStart, int rangeEnd, Item& src, int maxStack)
    {
        bool movedAny = false;
        // 1. Сначала дополняем существующие стеки того же id и качества
        for (int i = rangeStart; i < rangeEnd; i++)
        {
            Item& slot = dstInv.slots[i];
            if (slot.id == src.id && slot.quality == src.quality && slot.count < maxStack)
            {
                int space = maxStack - slot.count;
                int toMove = std::min(src.count, space);
                slot.count += toMove;
                src.count -= toMove;
                movedAny = true;
                if (src.count <= 0)
                {
                    src = Item{};
                    return true;
                }
            }
        }
        // 2. Потом ищем пустые слоты
        for (int i = rangeStart; i < rangeEnd; i++)
        {
            Item& slot = dstInv.slots[i];
            if (slot.isEmpty())
            {
                slot = src;
                src = Item{};
                return true;
            }
        }
        return movedAny;
    }
}

bool StorageSystem::transferToChest(Inventory& srcInv,
                                    int srcSlot,
                                    Chest& chest,
                                    const ItemDatabase& itemDB,
                                    std::vector<FloatingText>& floatingTexts,
                                    sf::Vector2f playerPos)
{
    Item src = srcInv.getSlot(srcSlot);
    if (src.isEmpty()) return false;

    if (chest.type == "shipping_bin")
    {
        const ItemData* itmData = itemDB.find(src.id);
        if (src.id == "hoe" || src.id == "watering_can" || src.id == "axe" || src.id == "pickaxe" ||
            (itmData && (itmData->isTool || itmData->sellPrice <= 0)))
        {
            FloatingText ft;
            ft.text = "Инструменты нельзя продавать! Они нужны для работы.";
            ft.position = playerPos;
            ft.color = sf::Color(255, 120, 120);
            ft.timer = 1.8f;
            floatingTexts.push_back(ft);
            return false;
        }
    }

    int maxStack = 99;
    const ItemData* d = itemDB.find(src.id);
    if (d && d->maxStack > 0) maxStack = d->maxStack;

    bool moved = transferToSlotRange(chest.inventory, 0, chest.slotCount, src, maxStack);
    srcInv.setSlot(srcSlot, src);
    return moved;
}

bool StorageSystem::transferToPlayer(Chest& chest, int chestSlot, Inventory& playerInv, const ItemDatabase& itemDB)
{
    Item src = chest.inventory.getSlot(chestSlot);
    if (src.isEmpty()) return false;

    int maxStack = 99;
    const ItemData* d = itemDB.find(src.id);
    if (d && d->maxStack > 0) maxStack = d->maxStack;

    bool moved = transferToSlotRange(playerInv, 0, Inventory::SIZE, src, maxStack);
    chest.inventory.setSlot(chestSlot, src);
    return moved;
}

bool StorageSystem::transferBetweenHotbarAndBackpack(Inventory& inv, int srcSlot, const ItemDatabase& itemDB)
{
    if (srcSlot < 0 || srcSlot >= Inventory::SIZE) return false;
    Item src = inv.getSlot(srcSlot);
    if (src.isEmpty()) return false;

    int maxStack = 99;
    const ItemData* d = itemDB.find(src.id);
    if (d && d->maxStack > 0) maxStack = d->maxStack;

    bool moved = false;
    if (srcSlot < Inventory::HOTBAR_SIZE)
    {
        // Из хотбара -> в рюкзак (9..35)
        moved = transferToSlotRange(inv, Inventory::HOTBAR_SIZE, Inventory::SIZE, src, maxStack);
    }
    else
    {
        // Из рюкзака -> в хотбар (0..8)
        moved = transferToSlotRange(inv, 0, Inventory::HOTBAR_SIZE, src, maxStack);
    }

    inv.setSlot(srcSlot, src);
    return moved;
}

int StorageSystem::transferMatchingToChest(Inventory& srcInv, Chest& chest, const ItemDatabase& itemDB)
{
    if (chest.type == "shipping_bin") return 0;
    int totalMoved = 0;

    for (int s = 0; s < Inventory::SIZE; ++s)
    {
        Item src = srcInv.getSlot(s);
        if (src.isEmpty()) continue;

        const ItemData* d = itemDB.find(src.id);
        if (src.id == "hoe" || src.id == "watering_can" || src.id == "axe" || src.id == "pickaxe" ||
            (d && d->isTool))
        {
            continue;
        }

        bool hasMatch = false;
        for (int c = 0; c < chest.slotCount; ++c)
        {
            const Item& cs = chest.inventory.getSlot(c);
            if (!cs.isEmpty() && cs.id == src.id)
            {
                hasMatch = true;
                break;
            }
        }
        if (!hasMatch) continue;

        int maxStack = 99;
        if (d && d->maxStack > 0) maxStack = d->maxStack;

        int before = src.count;
        if (transferToSlotRange(chest.inventory, 0, chest.slotCount, src, maxStack))
        {
            totalMoved += (before - src.count);
            srcInv.setSlot(s, src);
        }
    }

    return totalMoved;
}
