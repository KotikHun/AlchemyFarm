#pragma once

#include <SFML/Graphics.hpp>
#include <memory>
#include <map>
#include <string>
#include <vector>
#include "items/Inventory.hpp"
#include "items/ItemDatabase.hpp"
#include "world/DroppedItem.hpp"
#include "ui/FloatingText.hpp"

struct Player;
class AlchemySystem;
class SkillSystem;
struct SaveSlotInfo;
struct QuestRecord;

// ============================================
// СОСТОЯНИЯ МЕНЮ И НАСТРОЙКИ
// ============================================
#include "ui/MenuUI.hpp"
#include "ui/SleepReportUI.hpp"
#include "ui/AlchemyUI.hpp"
#include "ui/OrdersBoardUI.hpp"
#include "ui/UIUtils.hpp"
struct UI {
    // Шрифт
    sf::Font font;

    // Текстуры иконок предметов
    std::map<std::string, sf::Texture> itemIcons;

    // Тексты статистики
    std::unique_ptr<sf::Text> dayText;
    std::unique_ptr<sf::Text> seedsText;
    std::unique_ptr<sf::Text> leavesText;

    // Элементы хотбара
    sf::RectangleShape hotbarBg;
    sf::RectangleShape slotShape;

    // Полоска дня
    sf::RectangleShape dayBarBg;
    sf::RectangleShape dayBar;

    // Окно инвентаря
    sf::RectangleShape inventoryBg;

    // Корзина для удаления
    sf::RectangleShape trashSlot;

    // Текст под курсором для тултипа
    std::string hoveredItemName;

    // Константы единой раскладки инвентаря и сундука (крупные и читаемые окна)
    static constexpr int HOTBAR_SLOTS = 9;
    static constexpr float SLOT_SIZE = 52.f;        // Размер ячеек нижнего HUD-хотбара
    static constexpr float SLOT_PADDING = 6.f;
    static constexpr float INV_SLOT_SIZE = 64.f;    // Размер ячеек в открытом инвентаре и сундуке
    static constexpr float INV_SLOT_PADDING = 10.f;
    static constexpr float HOTBAR_MARGIN = 10.f;
    static constexpr float CHEST_OFFSET_Y = 170.f;

    static constexpr float INV_W = 780.f;
    static constexpr float INV_H = 450.f;
    static constexpr float INV_CHEST_H = 348.f;
    static constexpr float INV_X = 90.f;        // (960 - 780) / 2
    static constexpr float INV_Y = 150.f;
    static constexpr float INV_CHEST_Y = 295.f;
    static constexpr float CHEST_X = 90.f;
    static constexpr float CHEST_Y = 75.f;
    static constexpr float CHEST_W = 780.f;
    static constexpr float CHEST_H = 205.f;
    static constexpr float GRID_OFFSET_X = 62.f; // (780 - (9*64 + 8*10)) / 2

    int displayWaterLevel = 12;
    int displayMaxWater = 12;
    void setWaterDisplay(int current, int maxVal) { displayWaterLevel = current; displayMaxWater = maxVal; }

    UI();

    void loadIcon(const std::string& id, const std::string& path);
    static sf::Color getItemColor(const std::string& id);
    static std::string getItemLetter(const std::string& id);

    void drawItemIcon(sf::RenderWindow& window, float x, float y, const Item& item, float targetSlotSize = SLOT_SIZE) const;
    void drawDroppedItem(sf::RenderWindow& window, const DroppedItem& drop);

    void drawHotbar(sf::RenderWindow& window, const Inventory& inv, int activeSlot, const ItemDatabase& itemDB);
    void drawHUD(sf::RenderWindow& window, int currentDay, const std::string& timeStr, bool isCurfew, int hour, int gold = 0);
    void drawTexts(sf::RenderWindow& window, int currentDay, int seeds, int leaves);
    void drawDayBar(sf::RenderWindow& window, float dayProgress);

    static sf::FloatRect getInventoryTabRect(int tabIndex);
    static sf::FloatRect getTrashSlotRect();
    static sf::FloatRect getJournalCategoryRect(int catIndex);
    static sf::FloatRect getJournalPrevPageRect();
    static sf::FloatRect getJournalNextPageRect();
    static sf::FloatRect getChestDepositSimilarRect();

    void drawInventory(sf::RenderWindow& window,
        const Inventory& inv,
        int activeSlot,
        bool isOpen,
        bool isDragging,
        bool chestOpen,
        const ItemDatabase& itemDB,
        int currentTab = 0,
        int journalCategory = 0,
        const AlchemySystem* alchemy = nullptr,
        const std::vector<QuestRecord>* dailyQuests = nullptr,
        const SkillSystem* skills = nullptr,
        int selectedInvSlot = -1,
        int currentDay = 1,
        int journalPage = 0);

    void drawCraftingTab(sf::RenderWindow& window, const Inventory& inv, const ItemDatabase& itemDB);
    void drawJournalTab(sf::RenderWindow& window, int selectedCategory, const AlchemySystem* alchemy, const std::vector<QuestRecord>* dailyQuests = nullptr, const Inventory* inv = nullptr, int journalPage = 0);
    void drawSkillsTab(sf::RenderWindow& window, const SkillSystem* skills);
    void drawStatsTab(sf::RenderWindow& window, const SkillSystem* skills, int currentDay);

    void drawInteractiveCauldron(sf::RenderWindow& window,
        const Inventory& inv,
        const AlchemySystem& alchemy,
        const ItemDatabase& itemDB);

    void drawMortarStation(sf::RenderWindow& window,
        const Inventory& inv,
        const AlchemySystem& alchemy,
        const ItemDatabase& itemDB);

    void drawChest(sf::RenderWindow& window,
        const Inventory& chestInv,
        int slotCount,
        bool isOpen,
        const ItemDatabase& itemDB,
        const std::string& customTitle = "",
        int selectedChestSlot = -1);

    // Экран ночного отчёта о доходах и сне
    static sf::FloatRect getSleepReportNextButtonRect();
    void drawSleepReport(sf::RenderWindow& window,
        const SleepReport& report,
        float animTime,
        bool isNextHovered);

    // Уведомление над хотбаром при переключении предмета в руке и подсказка [E]
    void drawActiveItemNotification(sf::RenderWindow& window, const std::string& itemName, float timer, bool hasInteractionPrompt = false);
    void drawInteractionPrompt(sf::RenderWindow& window, const std::string& prompt);

    // Всплывающие надписи (+2 Камень, +1 Ягода)
    void drawFloatingTexts(sf::RenderWindow& window, const std::vector<FloatingText>& texts);

    // Тултип с названием предмета под курсором
    void drawTooltip(sf::RenderWindow& window, sf::Vector2i mousePos, const std::string& text);

    // Подробная карточка предмета при зажатии ПКМ
    void drawDetailedItemCard(sf::RenderWindow& window, sf::Vector2i mousePos, const ItemData& data, ItemQuality quality = ItemQuality::Normal);

    // Всплывающее окно рецептов в котле
    void drawCauldronRecipeBook(sf::RenderWindow& window, float winX, float winY, const AlchemySystem& alchemy, const ItemDatabase& itemDB);

    // Отображение предмета в руках игрока
    void drawHeldItem(sf::RenderWindow& window, const Player& player, const Item& item);

    // Шкала энергии
    void drawEnergyBar(sf::RenderWindow& window, float currentEnergy, float maxEnergy);

    // Меню алхимии и крафта
    void drawAlchemy(sf::RenderWindow& window, const Inventory& inv, const ItemDatabase& itemDB);

    // Главное меню, экран загрузки и меню паузы
    static sf::FloatRect getMainMenuButtonRect(int index);
    static sf::FloatRect getPauseMenuButtonRect(int index);

    // Модальные окна (Об игре, Управление, Настройки, Сохранения)
    static sf::FloatRect getAboutBackButtonRect();
    static sf::FloatRect getControlsBackButtonRect();

    static sf::FloatRect getSettingsBackButtonRect();
    static sf::FloatRect getSettingsSoundMinusRect();
    static sf::FloatRect getSettingsSoundPlusRect();
    static sf::FloatRect getSettingsMusicMinusRect();
    static sf::FloatRect getSettingsMusicPlusRect();

    static sf::FloatRect getSavesBackButtonRect();
    static sf::FloatRect getSavesActionBtnRect(int slotIndex);
    static sf::FloatRect getSavesDeleteBtnRect(int slotIndex);
    static sf::FloatRect getSavesEmptyBtnRect(int slotIndex);

    void drawMainMenu(sf::RenderWindow& window,
        float animTime,
        int hoveredButton,
        MenuModal modal,
        const GameSettings& settings,
        const std::vector<SaveSlotInfo>& saveSlots,
        bool isSaveMode,
        int pendingDeleteSlot,
        const std::vector<MenuParticle>& particles);

    void drawLoadingScreen(sf::RenderWindow& window,
        float progress,
        const std::string& stageText,
        const std::string& tipText,
        float animTime);

    void drawPauseMenu(sf::RenderWindow& window,
        int hoveredButton,
        MenuModal modal,
        const GameSettings& settings,
        const std::vector<SaveSlotInfo>& saveSlots,
        bool isSaveMode,
        int pendingDeleteSlot);

    void drawSettingsModal(sf::RenderWindow& window,
        const GameSettings& settings,
        int hoveredButton);

    void drawSavesModal(sf::RenderWindow& window,
        const std::vector<SaveSlotInfo>& saveSlots,
        bool isSaveMode,
        int pendingDeleteSlot);

    void drawAboutModal(sf::RenderWindow& window,
        int hoveredButton);

    void drawControlsModal(sf::RenderWindow& window,
        int hoveredButton);

    // Доска объявлений (Заказы жителей и лавка)
    static sf::FloatRect getOrdersBoardTabRect(int tabIndex);
    static sf::FloatRect getOrdersBoardCloseButtonRect();
    static sf::FloatRect getOrdersBoardQuestButtonRect(int questIndex);
    static sf::FloatRect getOrdersBoardShopBuyButtonRect(int itemIndex);
    static sf::FloatRect getCraftingRecipeRect(int index);

    void drawOrdersBoardModal(sf::RenderWindow& window,
        int activeTab,
        const std::vector<QuestRecord>& quests,
        const std::vector<ShopCatalogItem>& shopItems,
        const Inventory& inv,
        int playerGold,
        const ItemDatabase& itemDB,
        sf::Vector2f mousePos);
};
