#include "quests/QuestManager.hpp"
#include "ui/UI.hpp"
#include "items/Inventory.hpp"
#include "items/ItemDatabase.hpp"
#include "player/Player.hpp"
#include "core/SoundManager.hpp"
#include "player/SkillSystem.hpp"
#include "ui/FloatingText.hpp"
#include <nlohmann/json.hpp>
#include <fstream>
#include <iostream>

QuestManager::QuestManager()
{
    loadFromFile("data/shop_quests.json");
    initDailyQuests(1);
}

bool QuestManager::loadFromFile(const std::string& path)
{
    std::ifstream file(path);
    if (!file.is_open())
    {
        std::cerr << "QuestManager: cannot open " << path << std::endl;
        return false;
    }

    nlohmann::json j;
    try
    {
        file >> j;
    }
    catch (const std::exception& e)
    {
        std::cerr << "QuestManager: JSON parse error: " << e.what() << std::endl;
        return false;
    }

    shopCatalog.clear();
    if (j.contains("shopCatalog") && j["shopCatalog"].is_array())
    {
        for (const auto& sj : j["shopCatalog"])
        {
            ShopCatalogItem item;
            item.itemId = sj.value("itemId", "");
            item.name = sj.value("name", "");
            item.count = std::max(1, sj.value("count", 1));
            item.price = std::max(0, sj.value("price", 10));
            item.desc = sj.value("desc", "");
            if (!item.itemId.empty())
            {
                shopCatalog.push_back(std::move(item));
            }
        }
    }

    dailyQuestSets.clear();
    if (j.contains("dailyQuestSets") && j["dailyQuestSets"].is_array())
    {
        for (const auto& setJson : j["dailyQuestSets"])
        {
            if (!setJson.is_array()) continue;
            std::vector<QuestRecord> setList;
            for (const auto& qj : setJson)
            {
                QuestRecord q;
                q.clientName = qj.value("clientName", "");
                q.title = qj.value("title", "");
                q.description = qj.value("description", "");
                q.targetItemId = qj.value("targetItemId", "");
                q.targetCount = std::max(1, qj.value("targetCount", 1));
                q.rewardGold = std::max(0, qj.value("rewardGold", 60));
                q.hint = qj.value("hint", "");
                q.isCompleted = false;
                if (!q.targetItemId.empty())
                {
                    setList.push_back(std::move(q));
                }
            }
            if (!setList.empty())
            {
                dailyQuestSets.push_back(std::move(setList));
            }
        }
    }

    return true;
}

void QuestManager::initDailyQuests(int day)
{
    dailyQuests.clear();
    if (dailyQuestSets.empty())
    {
        loadFromFile("data/shop_quests.json");
    }
    if (dailyQuestSets.empty()) return;

    int setIdx = 0;
    int cycle = day % 3;
    if (cycle == 1) setIdx = 0;
    else if (cycle == 2) setIdx = 1;
    else setIdx = 2;

    size_t idx = static_cast<size_t>(setIdx) % dailyQuestSets.size();
    dailyQuests = dailyQuestSets[idx];
    for (auto& q : dailyQuests) q.isCompleted = false;
}

void QuestManager::initShopCatalog()
{
    if (shopCatalog.empty())
    {
        loadFromFile("data/shop_quests.json");
    }
}

void QuestManager::handleEvents(const sf::Event& event,
                                sf::Vector2f mpos,
                                Inventory& inv,
                                const ItemDatabase& itemDB,
                                Player& player,
                                SoundManager& sound,
                                std::vector<FloatingText>& floatingTexts,
                                SkillSystem* skills)
{
    if (const auto* mouseBtn = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (mouseBtn->button == sf::Mouse::Button::Left)
        {
            // 1. Кнопка закрытия [X]
            if (UI::getOrdersBoardCloseButtonRect().contains(mpos))
            {
                sound.playClick();
                isOpen = false;
                return;
            }

            // 2. Переключение вкладок
            for (int t = 0; t < 2; t++)
            {
                if (UI::getOrdersBoardTabRect(t).contains(mpos))
                {
                    sound.playClick();
                    activeTab = t;
                    return;
                }
            }

            // 3. Вкладка заказов: сдача квестов
            if (activeTab == 0)
            {
                for (size_t i = 0; i < dailyQuests.size() && i < 3; i++)
                {
                    auto& q = dailyQuests[i];
                    if (!q.isCompleted && UI::getOrdersBoardQuestButtonRect(static_cast<int>(i)).contains(mpos))
                    {
                        if (inv.countItem(q.targetItemId) >= q.targetCount)
                        {
                            inv.removeItem(q.targetItemId, q.targetCount);
                            player.gold += q.rewardGold;
                            if (skills)
                            {
                                skills->stats.totalGoldEarned += q.rewardGold;
                                skills->stats.questsCompleted++;
                            }
                            q.isCompleted = true;
                            sound.playCoin();

                            FloatingText ft;
                            ft.text = "Заказ сдан: +" + std::to_string(q.rewardGold) + " золота!";
                            ft.position = { player.shape.getPosition().x - 60.f, player.shape.getPosition().y - 30.f };
                            ft.color = sf::Color(255, 230, 90);
                            ft.timer = 2.5f;
                            floatingTexts.push_back(ft);
                        }
                        return;
                    }
                }
            }
            // 4. Вкладка лавки: покупка товаров
            else if (activeTab == 1)
            {
                for (size_t i = 0; i < shopCatalog.size() && i < 5; i++)
                {
                    const auto& item = shopCatalog[i];
                    if (UI::getOrdersBoardShopBuyButtonRect(static_cast<int>(i)).contains(mpos))
                    {
                        if (player.gold >= item.price)
                        {
                            player.gold -= item.price;
                            if (skills) skills->stats.totalGoldSpent += item.price;
                            inv.addItem(item.itemId, item.count, itemDB.getMaxStack(item.itemId));
                            sound.playCoin();

                            FloatingText ft;
                            ft.text = "Куплено: " + item.name + " (-" + std::to_string(item.price) + "g)";
                            ft.position = { player.shape.getPosition().x - 60.f, player.shape.getPosition().y - 30.f };
                            ft.color = sf::Color(140, 255, 140);
                            ft.timer = 2.0f;
                            floatingTexts.push_back(ft);
                        }
                        return;
                    }
                }
            }
        }
    }
    else if (const auto* key = event.getIf<sf::Event::KeyPressed>())
    {
        if (key->code == sf::Keyboard::Key::Escape || key->code == sf::Keyboard::Key::E)
        {
            isOpen = false;
        }
    }
}
