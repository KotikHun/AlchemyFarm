#pragma once
#include "items/Inventory.hpp"
#include "items/Chest.hpp"
#include "player/Player.hpp"
#include "core/SoundManager.hpp"
#include "items/ItemDatabase.hpp"
#include "ui/FloatingText.hpp"
#include "ui/UI.hpp"
#include <SFML/Graphics.hpp>
#include <vector>

class InventoryController
{
public:
    static int getSlotUnderMouse(sf::Vector2i mousePos, bool chestOpen);
    static int getChestSlotUnderMouse(sf::Vector2i mousePos, const Chest* nearbyChest);

    static bool handleTabClicks(float mx, float my,
                                InventoryTab& currentTab,
                                int& journalCategory,
                                int& journalPage,
                                int totalJournalPotionPages,
                                SoundManager& sound);

    static bool handleCraftingClick(float mx, float my,
                                    Inventory& inv,
                                    const ItemDatabase& itemDB,
                                    Player& player,
                                    SoundManager& sound,
                                    std::vector<FloatingText>& floatingTexts);

    static bool handleDragStart(float mx, float my,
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
                                bool& draggedFromHotbar);

    static bool handleDragRelease(float mx, float my,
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
                                  sf::Vector2f playerPos);

    // Разделить стопку пополам в режим переноса на курсоре
    static bool trySplitStack(sf::Vector2i mousePixel,
                              bool isInventoryOpen,
                              Chest* nearbyChest,
                              Inventory& inv,
                              bool& isDragging,
                              bool& isStickyDrag,
                              Item& draggedItem,
                              int& draggedFromSlot,
                              bool& draggedFromChest,
                              bool& draggedFromHotbar);

    // Выложить 1 предмет из перетаскиваемой стопки в слот под курсором
    static bool tryPlaceOneFromDragged(sf::Vector2i mousePixel,
                                       bool& isDragging,
                                       bool& isStickyDrag,
                                       Item& draggedItem,
                                       int& draggedFromSlot,
                                       bool& draggedFromChest,
                                       Chest* nearbyChest,
                                       Inventory& inv,
                                       const ItemDatabase& itemDB,
                                       std::vector<FloatingText>& floatingTexts,
                                       sf::Vector2f playerPos);
};
