#include "items/InventoryController.hpp"
#include "items/StorageSystem.hpp"
#include "ui/UIUtils.hpp"

int InventoryController::getChestSlotUnderMouse(sf::Vector2i mousePos, const Chest* nearbyChest)
{
    bool chestOpen = (nearbyChest != nullptr && nearbyChest->isOpen);
    if (!chestOpen || nearbyChest == nullptr) return -1;

    float mx = static_cast<float>(mousePos.x);
    float my = static_cast<float>(mousePos.y);

    const float GRID_X = UI::CHEST_X + UI::GRID_OFFSET_X;
    const float GRID_Y = UI::CHEST_Y + 40.f;
    int rows = nearbyChest->slotCount / 9;

    for (int row = 0; row < rows; row++)
    {
        for (int col = 0; col < 9; col++)
        {
            float x = GRID_X + col * (UI::INV_SLOT_SIZE + UI::INV_SLOT_PADDING);
            float y = GRID_Y + row * (UI::INV_SLOT_SIZE + UI::INV_SLOT_PADDING);
            if (isInside(mx, my, x, y, UI::INV_SLOT_SIZE))
            {
                return row * 9 + col;
            }
        }
    }
    return -1;
}

int InventoryController::getSlotUnderMouse(sf::Vector2i mousePos, bool chestOpen)
{
    float mx = static_cast<float>(mousePos.x);
    float my = static_cast<float>(mousePos.y);

    const float GRID_X = UI::INV_X + UI::GRID_OFFSET_X;
    float GRID_Y = chestOpen ? (UI::INV_CHEST_Y + 38.f) : (UI::INV_Y + 22.f);

    // Слоты 9-35 (рюкзак)
    for (int row = 0; row < 3; row++)
    {
        for (int col = 0; col < 9; col++)
        {
            float x = GRID_X + col * (UI::INV_SLOT_SIZE + UI::INV_SLOT_PADDING);
            float y = GRID_Y + row * (UI::INV_SLOT_SIZE + UI::INV_SLOT_PADDING);
            if (isInside(mx, my, x, y, UI::INV_SLOT_SIZE))
            {
                return 9 + row * 9 + col;
            }
        }
    }

    // Хотбар 0-8
    float HOTBAR_Y = GRID_Y + 3.f * (UI::INV_SLOT_SIZE + UI::INV_SLOT_PADDING) + 14.f;
    for (int col = 0; col < 9; col++)
    {
        float x = GRID_X + col * (UI::INV_SLOT_SIZE + UI::INV_SLOT_PADDING);
        if (isInside(mx, my, x, HOTBAR_Y, UI::INV_SLOT_SIZE))
        {
            return col;
        }
    }

    return -1;
}

bool InventoryController::handleTabClicks(float mx, float my,
                                          InventoryTab& currentTab,
                                          int& journalCategory,
                                          int& journalPage,
                                          int totalJournalPotionPages,
                                          SoundManager& sound)
{
    // Клик по вкладкам сверху (5 вкладок с картинками)
    for (int t = 0; t < 5; ++t)
    {
        if (UI::getInventoryTabRect(t).contains({ mx, my }))
        {
            sound.playClick();
            currentTab = static_cast<InventoryTab>(t);
            return true;
        }
    }

    // Вкладка Дневника (категории справа + перелистывание страниц зелий)
    if (currentTab == InventoryTab::Journal)
    {
        for (int c = 0; c < 4; c++)
        {
            if (UI::getJournalCategoryRect(c).contains({ mx, my }))
            {
                journalCategory = c;
                sound.playClick();
                return true;
            }
        }
        if (journalCategory == 1)
        {
            if (UI::getJournalPrevPageRect().contains({ mx, my }))
            {
                if (journalPage > 0)
                {
                    journalPage--;
                    sound.playClick();
                }
                return true;
            }
            if (UI::getJournalNextPageRect().contains({ mx, my }))
            {
                if (journalPage < totalJournalPotionPages - 1)
                {
                    journalPage++;
                    sound.playClick();
                }
                return true;
            }
        }
        return true;
    }

    return false;
}

bool InventoryController::handleCraftingClick(float mx, float my,
                                             Inventory& inv,
                                             Player& player,
                                             SoundManager& sound,
                                             std::vector<FloatingText>& floatingTexts)
{
    for (int r = 0; r < 5; r++)
    {
        sf::FloatRect rect = UI::getCraftingRecipeRect(r);
        if (rect.contains({ mx, my }))
        {
            sf::Vector2f ppos = player.shape.getPosition();
            if (r == 0) // Сундук
            {
                if (inv.countItem("wood") >= 20)
                {
                    inv.removeItem("wood", 20);
                    inv.addItem("chest", 1, 99);
                    sound.playPop();
                    FloatingText ft;
                    ft.text = "+1 Сундук создан!";
                    ft.position = ppos;
                    ft.color = sf::Color(255, 220, 100);
                    ft.timer = 1.5f;
                    floatingTexts.push_back(ft);
                }
                else
                {
                    FloatingText ft;
                    ft.text = "Нужно 20 Древесины!";
                    ft.position = ppos;
                    ft.color = sf::Color(255, 100, 100);
                    ft.timer = 1.3f;
                    floatingTexts.push_back(ft);
                }
            }
            else if (r == 1) // Стол алхимика
            {
                if (inv.countItem("wood") >= 15 && inv.countItem("stone") >= 10)
                {
                    inv.removeItem("wood", 15);
                    inv.removeItem("stone", 10);
                    inv.addItem("alchemist_table", 1, 99);
                    sound.playPop();
                    FloatingText ft;
                    ft.text = "+1 Стол алхимика создан!";
                    ft.position = ppos;
                    ft.color = sf::Color(255, 215, 110);
                    ft.timer = 1.5f;
                    floatingTexts.push_back(ft);
                }
                else
                {
                    FloatingText ft;
                    ft.text = "Нужно 15 Дерева и 10 Камня!";
                    ft.position = ppos;
                    ft.color = sf::Color(255, 100, 100);
                    ft.timer = 1.3f;
                    floatingTexts.push_back(ft);
                }
            }
            else if (r == 2) // Уютная кровать
            {
                if (inv.countItem("wood") >= 25 && inv.countItem("fiber") >= 10)
                {
                    inv.removeItem("wood", 25);
                    inv.removeItem("fiber", 10);
                    inv.addItem("bed", 1, 99);
                    sound.playPop();
                    FloatingText ft;
                    ft.text = "+1 Кровать создана!";
                    ft.position = ppos;
                    ft.color = sf::Color(255, 200, 140);
                    ft.timer = 1.5f;
                    floatingTexts.push_back(ft);
                }
                else
                {
                    FloatingText ft;
                    ft.text = "Нужно 25 Дерева и 10 Волокна!";
                    ft.position = ppos;
                    ft.color = sf::Color(255, 100, 100);
                    ft.timer = 1.3f;
                    floatingTexts.push_back(ft);
                }
            }
            else if (r == 3) // Пустой флакон
            {
                if (inv.countItem("stone") >= 1)
                {
                    inv.removeItem("stone", 1);
                    inv.addItem("empty_flask", 1, 99);
                    sound.playPop();
                    FloatingText ft;
                    ft.text = "+1 Пустой флакон создан!";
                    ft.position = ppos;
                    ft.color = sf::Color(180, 240, 255);
                    ft.timer = 1.3f;
                    floatingTexts.push_back(ft);
                }
                else
                {
                    FloatingText ft;
                    ft.text = "Нужен 1 Камень!";
                    ft.position = ppos;
                    ft.color = sf::Color(255, 100, 100);
                    ft.timer = 1.3f;
                    floatingTexts.push_back(ft);
                }
            }
            else if (r == 4) // Семена
            {
                if (inv.countItem("berry") >= 1)
                {
                    inv.removeItem("berry", 1);
                    inv.addItem("seeds", 2, 99);
                    sound.playPop();
                    FloatingText ft;
                    ft.text = "+2 Семени получено!";
                    ft.position = ppos;
                    ft.color = sf::Color(160, 255, 160);
                    ft.timer = 1.3f;
                    floatingTexts.push_back(ft);
                }
                else
                {
                    FloatingText ft;
                    ft.text = "Нужна 1 Ягода!";
                    ft.position = ppos;
                    ft.color = sf::Color(255, 100, 100);
                    ft.timer = 1.3f;
                    floatingTexts.push_back(ft);
                }
            }
            return true;
        }
    }
    return false;
}

bool InventoryController::handleDragStart(float mx, float my,
                                          sf::Vector2i mousePixel,
                                          bool isShift,
                                          bool isInventoryOpen,
                                          Chest* nearbyChest,
                                          Inventory& inv,
                                          const ItemDatabase& itemDB,
                                          std::vector<FloatingText>& floatingTexts,
                                          sf::Vector2f playerPos,
                                          bool& isDragging,
                                          Item& draggedItem,
                                          int& draggedFromSlot,
                                          bool& draggedFromChest,
                                          bool& draggedFromHotbar)
{
    bool chestOpen = (nearbyChest != nullptr && nearbyChest->isOpen);
    if (!isInventoryOpen && !chestOpen) return false;

    if (chestOpen && nearbyChest != nullptr)
    {
        int cslot = getChestSlotUnderMouse(mousePixel, nearbyChest);
        if (cslot != -1)
        {
            if (isShift)
            {
                StorageSystem::transferToPlayer(*nearbyChest, cslot, inv, itemDB);
                return true;
            }
            const Item& itm = nearbyChest->inventory.getSlot(cslot);
            if (!itm.isEmpty())
            {
                isDragging = true;
                draggedItem = itm;
                draggedFromSlot = cslot;
                draggedFromChest = true;
                nearbyChest->inventory.setSlot(cslot, Item{});
                return true;
            }
        }
    }

    int slot = getSlotUnderMouse(mousePixel, chestOpen);
    if (slot != -1)
    {
        if (isShift)
        {
            if (chestOpen && nearbyChest != nullptr)
            {
                StorageSystem::transferToChest(inv, slot, *nearbyChest, itemDB, floatingTexts, playerPos);
            }
            else
            {
                StorageSystem::transferBetweenHotbarAndBackpack(inv, slot, itemDB);
            }
            return true;
        }
        const Item& itm = inv.getSlot(slot);
        if (!itm.isEmpty())
        {
            isDragging = true;
            draggedItem = itm;
            draggedFromSlot = slot;
            draggedFromChest = false;
            draggedFromHotbar = (slot < 9);
            inv.setSlot(slot, Item{});
            return true;
        }
    }

    return false;
}

namespace {
    void returnItemToOrigin(bool fromChest,
                            int fromSlot,
                            const Item& item,
                            Chest* nearbyChest,
                            Inventory& inv,
                            const ItemDatabase& itemDB)
    {
        if (item.isEmpty()) return;

        int maxStack = 99;
        if (const ItemData* d = itemDB.find(item.id))
            maxStack = std::max(1, d->maxStack);

        Inventory* targetInv = (fromChest && nearbyChest != nullptr) ? &nearbyChest->inventory : &inv;
        int slotLimit = (fromChest && nearbyChest != nullptr) ? nearbyChest->slotCount : Inventory::SIZE;

        if (fromSlot >= 0 && fromSlot < slotLimit)
        {
            const Item& cur = targetInv->getSlot(fromSlot);
            if (cur.isEmpty())
            {
                targetInv->setSlot(fromSlot, item);
                return;
            }
            if (cur.id == item.id && cur.quality == item.quality && cur.count < maxStack)
            {
                int space = maxStack - cur.count;
                int addNow = std::min(space, item.count);
                targetInv->setSlot(fromSlot, Item{ cur.id, cur.count + addNow, cur.quality });
                int rest = item.count - addNow;
                if (rest > 0)
                {
                    targetInv->addItem(item.id, rest, maxStack, item.quality);
                }
                return;
            }
        }
        targetInv->addItem(item.id, item.count, maxStack, item.quality);
    }
}

bool InventoryController::handleDragRelease(float mx, float my,
                                            sf::Vector2i mousePixel,
                                            bool& isDragging,
                                            Item& draggedItem,
                                            int& draggedFromSlot,
                                            bool& draggedFromChest,
                                            Chest* nearbyChest,
                                            Inventory& inv,
                                            const ItemDatabase& itemDB,
                                            SoundManager& sound,
                                            std::vector<FloatingText>& floatingTexts,
                                            sf::Vector2f playerPos)
{
    if (!isDragging) return false;

    bool chestOpen = (nearbyChest != nullptr && nearbyChest->isOpen);

    // 1. Корзина (удаление предмета)
    if (!chestOpen && UI::getTrashSlotRect().contains({ mx, my }))
    {
        FloatingText ft;
        ft.text = "Предмет удален";
        ft.position = playerPos;
        ft.color = sf::Color(255, 120, 120);
        ft.timer = 1.0f;
        floatingTexts.push_back(ft);

        isDragging = false;
        draggedItem = Item{};
        draggedFromSlot = -1;
        draggedFromChest = false;
        return true;
    }

    int targetChestSlot = chestOpen ? getChestSlotUnderMouse(mousePixel, nearbyChest) : -1;
    int targetInvSlot = getSlotUnderMouse(mousePixel, chestOpen);

    if (targetChestSlot != -1 && nearbyChest != nullptr)
    {
        // Дроп в слот сундука
        const Item& existing = nearbyChest->inventory.getSlot(targetChestSlot);
        if (draggedFromChest)
        {
            if (targetChestSlot == draggedFromSlot)
            {
                returnItemToOrigin(true, draggedFromSlot, draggedItem, nearbyChest, inv, itemDB);
            }
            else if (existing.isEmpty())
            {
                nearbyChest->inventory.setSlot(targetChestSlot, draggedItem);
            }
            else if (existing.id == draggedItem.id && existing.quality == draggedItem.quality)
            {
                int maxStack = 99;
                if (const ItemData* d = itemDB.find(existing.id)) maxStack = std::max(1, d->maxStack);
                int space = maxStack - existing.count;
                if (space >= draggedItem.count)
                {
                    nearbyChest->inventory.setSlot(targetChestSlot, Item{ existing.id, existing.count + draggedItem.count, existing.quality });
                }
                else
                {
                    nearbyChest->inventory.setSlot(targetChestSlot, Item{ existing.id, maxStack, existing.quality });
                    returnItemToOrigin(true, draggedFromSlot, Item{ draggedItem.id, draggedItem.count - space, draggedItem.quality }, nearbyChest, inv, itemDB);
                }
            }
            else if (nearbyChest->inventory.getSlot(draggedFromSlot).isEmpty())
            {
                nearbyChest->inventory.setSlot(draggedFromSlot, existing);
                nearbyChest->inventory.setSlot(targetChestSlot, draggedItem);
            }
            else
            {
                returnItemToOrigin(true, draggedFromSlot, draggedItem, nearbyChest, inv, itemDB);
            }
        }
        else
        {
            // Из инвентаря в сундук
            if (nearbyChest->type == "shipping_bin")
            {
                const ItemData* itmData = itemDB.find(draggedItem.id);
                if (draggedItem.id == "hoe" || draggedItem.id == "watering_can" || draggedItem.id == "axe" || draggedItem.id == "pickaxe" ||
                    (itmData && (itmData->isTool || itmData->sellPrice <= 0)))
                {
                    returnItemToOrigin(false, draggedFromSlot, draggedItem, nearbyChest, inv, itemDB);
                    isDragging = false;
                    draggedItem = Item{};
                    draggedFromSlot = -1;
                    draggedFromChest = false;

                    FloatingText ft;
                    ft.text = "Инструменты нельзя продавать! Они нужны для работы.";
                    ft.position = playerPos;
                    ft.color = sf::Color(255, 120, 120);
                    ft.timer = 1.8f;
                    floatingTexts.push_back(ft);
                    sound.playPop();
                    return true;
                }
            }

            if (existing.isEmpty())
            {
                nearbyChest->inventory.setSlot(targetChestSlot, draggedItem);
            }
            else if (existing.id == draggedItem.id && existing.quality == draggedItem.quality)
            {
                int maxStack = 99;
                if (const ItemData* d = itemDB.find(existing.id)) maxStack = std::max(1, d->maxStack);
                int space = maxStack - existing.count;
                if (space >= draggedItem.count)
                {
                    nearbyChest->inventory.setSlot(targetChestSlot, Item{ existing.id, existing.count + draggedItem.count, existing.quality });
                }
                else
                {
                    nearbyChest->inventory.setSlot(targetChestSlot, Item{ existing.id, maxStack, existing.quality });
                    returnItemToOrigin(false, draggedFromSlot, Item{ draggedItem.id, draggedItem.count - space, draggedItem.quality }, nearbyChest, inv, itemDB);
                }
            }
            else if (inv.getSlot(draggedFromSlot).isEmpty())
            {
                inv.setSlot(draggedFromSlot, existing);
                nearbyChest->inventory.setSlot(targetChestSlot, draggedItem);
            }
            else
            {
                returnItemToOrigin(false, draggedFromSlot, draggedItem, nearbyChest, inv, itemDB);
            }
        }
    }
    else if (targetInvSlot != -1)
    {
        // Дроп в слот инвентаря игрока
        const Item& existing = inv.getSlot(targetInvSlot);
        if (draggedFromChest && nearbyChest != nullptr)
        {
            // Из сундука в инвентарь
            if (existing.isEmpty())
            {
                inv.setSlot(targetInvSlot, draggedItem);
            }
            else if (existing.id == draggedItem.id && existing.quality == draggedItem.quality)
            {
                int maxStack = 99;
                if (const ItemData* d = itemDB.find(existing.id)) maxStack = std::max(1, d->maxStack);
                int space = maxStack - existing.count;
                if (space >= draggedItem.count)
                {
                    inv.setSlot(targetInvSlot, Item{ existing.id, existing.count + draggedItem.count, existing.quality });
                }
                else
                {
                    inv.setSlot(targetInvSlot, Item{ existing.id, maxStack, existing.quality });
                    returnItemToOrigin(true, draggedFromSlot, Item{ draggedItem.id, draggedItem.count - space, draggedItem.quality }, nearbyChest, inv, itemDB);
                }
            }
            else if (nearbyChest->inventory.getSlot(draggedFromSlot).isEmpty())
            {
                nearbyChest->inventory.setSlot(draggedFromSlot, existing);
                inv.setSlot(targetInvSlot, draggedItem);
            }
            else
            {
                returnItemToOrigin(true, draggedFromSlot, draggedItem, nearbyChest, inv, itemDB);
            }
        }
        else
        {
            // Из инвентаря в инвентарь
            if (targetInvSlot == draggedFromSlot)
            {
                returnItemToOrigin(false, draggedFromSlot, draggedItem, nearbyChest, inv, itemDB);
            }
            else if (existing.isEmpty())
            {
                inv.setSlot(targetInvSlot, draggedItem);
            }
            else if (existing.id == draggedItem.id && existing.quality == draggedItem.quality)
            {
                int maxStack = 99;
                if (const ItemData* d = itemDB.find(existing.id)) maxStack = std::max(1, d->maxStack);
                int space = maxStack - existing.count;
                if (space >= draggedItem.count)
                {
                    inv.setSlot(targetInvSlot, Item{ existing.id, existing.count + draggedItem.count, existing.quality });
                }
                else
                {
                    inv.setSlot(targetInvSlot, Item{ existing.id, maxStack, existing.quality });
                    returnItemToOrigin(false, draggedFromSlot, Item{ draggedItem.id, draggedItem.count - space, draggedItem.quality }, nearbyChest, inv, itemDB);
                }
            }
            else if (inv.getSlot(draggedFromSlot).isEmpty())
            {
                inv.setSlot(draggedFromSlot, existing);
                inv.setSlot(targetInvSlot, draggedItem);
            }
            else
            {
                returnItemToOrigin(false, draggedFromSlot, draggedItem, nearbyChest, inv, itemDB);
            }
        }
    }
    else
    {
        // Возвращаем на исходное место без перезаписи оставшейся половины
        returnItemToOrigin(draggedFromChest, draggedFromSlot, draggedItem, nearbyChest, inv, itemDB);
    }

    isDragging = false;
    draggedItem = Item{};
    draggedFromSlot = -1;
    draggedFromChest = false;
    return true;
}

bool InventoryController::trySplitStack(sf::Vector2i mousePixel,
                                        bool isInventoryOpen,
                                        Chest* nearbyChest,
                                        Inventory& inv,
                                        bool& isDragging,
                                        bool& isStickyDrag,
                                        Item& draggedItem,
                                        int& draggedFromSlot,
                                        bool& draggedFromChest,
                                        bool& draggedFromHotbar)
{
    if (isDragging) return false;
    bool chestOpen = (nearbyChest != nullptr && nearbyChest->isOpen);
    if (!isInventoryOpen && !chestOpen) return false;

    if (chestOpen && nearbyChest != nullptr)
    {
        int cslot = getChestSlotUnderMouse(mousePixel, nearbyChest);
        if (cslot != -1)
        {
            const Item& itm = nearbyChest->inventory.getSlot(cslot);
            if (!itm.isEmpty() && itm.count > 1)
            {
                int take = (itm.count + 1) / 2;
                int remain = itm.count - take;
                nearbyChest->inventory.setSlot(cslot, Item{ itm.id, remain, itm.quality });

                isDragging = true;
                isStickyDrag = true;
                draggedItem = Item{ itm.id, take, itm.quality };
                draggedFromSlot = cslot;
                draggedFromChest = true;
                draggedFromHotbar = false;
                return true;
            }
            return false;
        }
    }

    int slot = getSlotUnderMouse(mousePixel, chestOpen);
    if (slot != -1)
    {
        const Item& itm = inv.getSlot(slot);
        if (!itm.isEmpty() && itm.count > 1)
        {
            int take = (itm.count + 1) / 2;
            int remain = itm.count - take;
            inv.setSlot(slot, Item{ itm.id, remain, itm.quality });

            isDragging = true;
            isStickyDrag = true;
            draggedItem = Item{ itm.id, take, itm.quality };
            draggedFromSlot = slot;
            draggedFromChest = false;
            draggedFromHotbar = (slot < 9);
            return true;
        }
    }
    return false;
}

bool InventoryController::tryPlaceOneFromDragged(sf::Vector2i mousePixel,
                                                 bool& isDragging,
                                                 bool& isStickyDrag,
                                                 Item& draggedItem,
                                                 int& draggedFromSlot,
                                                 bool& draggedFromChest,
                                                 Chest* nearbyChest,
                                                 Inventory& inv,
                                                 const ItemDatabase& itemDB,
                                                 std::vector<FloatingText>& floatingTexts,
                                                 sf::Vector2f playerPos)
{
    if (!isDragging || draggedItem.isEmpty()) return false;

    bool chestOpen = (nearbyChest != nullptr && nearbyChest->isOpen);
    int targetChestSlot = chestOpen ? getChestSlotUnderMouse(mousePixel, nearbyChest) : -1;
    int targetInvSlot = getSlotUnderMouse(mousePixel, chestOpen);

    int maxStack = 99;
    if (const ItemData* d = itemDB.find(draggedItem.id))
        maxStack = std::max(1, d->maxStack);

    bool placed = false;
    if (targetChestSlot != -1 && nearbyChest != nullptr)
    {
        if (!draggedFromChest && nearbyChest->type == "shipping_bin")
        {
            const ItemData* itmData = itemDB.find(draggedItem.id);
            if (draggedItem.id == "hoe" || draggedItem.id == "watering_can" || draggedItem.id == "axe" || draggedItem.id == "pickaxe" ||
                (itmData && (itmData->isTool || itmData->sellPrice <= 0)))
            {
                FloatingText ft;
                ft.text = "Инструменты нельзя продавать! Они нужны для работы.";
                ft.position = playerPos;
                ft.color = sf::Color(255, 120, 120);
                ft.timer = 1.6f;
                floatingTexts.push_back(ft);
                return false;
            }
        }

        const Item& existing = nearbyChest->inventory.getSlot(targetChestSlot);
        if (existing.isEmpty())
        {
            nearbyChest->inventory.setSlot(targetChestSlot, Item{ draggedItem.id, 1, draggedItem.quality });
            placed = true;
        }
        else if (existing.id == draggedItem.id && existing.quality == draggedItem.quality && existing.count < maxStack)
        {
            nearbyChest->inventory.setSlot(targetChestSlot, Item{ existing.id, existing.count + 1, existing.quality });
            placed = true;
        }
    }
    else if (targetInvSlot != -1)
    {
        const Item& existing = inv.getSlot(targetInvSlot);
        if (existing.isEmpty())
        {
            inv.setSlot(targetInvSlot, Item{ draggedItem.id, 1, draggedItem.quality });
            placed = true;
        }
        else if (existing.id == draggedItem.id && existing.quality == draggedItem.quality && existing.count < maxStack)
        {
            inv.setSlot(targetInvSlot, Item{ existing.id, existing.count + 1, existing.quality });
            placed = true;
        }
    }

    if (placed)
    {
        draggedItem.count--;
        if (draggedItem.count <= 0)
        {
            isDragging = false;
            isStickyDrag = false;
            draggedItem = Item{};
            draggedFromSlot = -1;
            draggedFromChest = false;
        }
    }
    return placed;
}
