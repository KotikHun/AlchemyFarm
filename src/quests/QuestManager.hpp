#pragma once

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

// Forward declarations
struct Inventory;
struct ItemDatabase;
struct Player;
class SoundManager;
class SkillSystem;
struct FloatingText;

// ============================================
// ЗАКАЗЫ И ЛАВКА (КВЕСТЫ ЖИТЕЛЕЙ)
// ============================================

struct QuestRecord {
    std::string clientName;
    std::string title;
    std::string description;
    std::string targetItemId;
    int targetCount = 1;
    int rewardGold = 60;
    std::string hint;
    bool isCompleted = false;
};

struct ShopCatalogItem {
    std::string itemId;
    std::string name;
    int count = 1;
    int price = 10;
    std::string desc;
};

class QuestManager {
public:
    std::vector<QuestRecord> dailyQuests;
    std::vector<std::vector<QuestRecord>> dailyQuestSets;
    std::vector<ShopCatalogItem> shopCatalog;
    bool isOpen = false;
    int activeTab = 0; // 0 = Заказы, 1 = Лавка
    bool nearBoard = false;

    QuestManager();

    bool loadFromFile(const std::string& path);
    void initDailyQuests(int day);
    void initShopCatalog();
    void handleEvents(const sf::Event& event,
                      sf::Vector2f mpos,
                      Inventory& inv,
                      const ItemDatabase& itemDB,
                      Player& player,
                      SoundManager& sound,
                      std::vector<FloatingText>& floatingTexts,
                      SkillSystem* skills = nullptr);
};
