#include "ui/UI.hpp"
#include "player/Player.hpp"
#include "alchemy/AlchemySystem.hpp"
#include "core/SaveManager.hpp"
#include "player/SkillSystem.hpp"
#include <iostream>
#include <sstream>
#include <cmath>
#include <algorithm>

static void drawQualityStar(sf::RenderWindow& window, float cx, float cy, float outerR, ItemQuality quality)
{
    if (quality == ItemQuality::Normal) return;

    sf::ConvexShape star(10);
    float innerR = outerR * 0.45f;
    for (int i = 0; i < 10; ++i)
    {
        float angle = -90.f + i * 36.f;
        float rad = angle * 3.14159265f / 180.f;
        float r = (i % 2 == 0) ? outerR : innerR;
        star.setPoint(i, { std::cos(rad) * r, std::sin(rad) * r });
    }
    star.setPosition({ cx, cy });
    if (quality == ItemQuality::Gold)
    {
        star.setFillColor(sf::Color(255, 215, 45));
        star.setOutlineColor(sf::Color(115, 70, 8));
    }
    else
    {
        star.setFillColor(sf::Color(215, 232, 248));
        star.setOutlineColor(sf::Color(55, 72, 95));
    }
    star.setOutlineThickness(1.1f);
    window.draw(star);
}

// ============================================
// КОНСТРУКТОР
// ============================================
UI::UI()
{
    // 1. Шрифт
    if (!font.openFromFile("assets/fonts/Roboto-Regular.ttf"))
    {
        sf::err() << "FONT NOT LOADED" << std::endl;
        return;
    }

    // 2. Иконки предметов
    loadIcon("hoe", "assets/sprites/icons/hoe.png");
    loadIcon("watering_can", "assets/sprites/icons/watering_can.png");
    loadIcon("axe", "assets/sprites/icons/axe.png");
    loadIcon("pickaxe", "assets/sprites/icons/pickaxe.png");
    loadIcon("seeds", "assets/sprites/icons/seeds.png");
    loadIcon("leaves", "assets/sprites/icons/leaves.png");
    loadIcon("berry", "assets/sprites/icons/berry.png");
    loadIcon("wood", "assets/sprites/icons/wood.png");
    loadIcon("stone", "assets/sprites/icons/stone.png");
    loadIcon("fiber", "assets/sprites/icons/fiber.png");
    loadIcon("trash", "assets/sprites/icons/trash.png");
    loadIcon("energy_potion", "assets/sprites/icons/energy_potion.png");
    loadIcon("speed_potion", "assets/sprites/icons/speed_potion.png");
    loadIcon("growth_potion", "assets/sprites/icons/growth_potion.png");
    loadIcon("empty_flask", "assets/sprites/icons/empty_flask.png");
    loadIcon("water_flask", "assets/sprites/icons/water_flask.png");
    loadIcon("berry_powder", "assets/sprites/icons/berry_powder.png");
    loadIcon("herbal_powder", "assets/sprites/icons/herbal_powder.png");
    loadIcon("alchemist_table", "assets/sprites/icons/alchemist_table.png");
    loadIcon("chest", "assets/sprites/icons/chest.png");
    loadIcon("bed", "assets/sprites/icons/bed.png");
    loadIcon("cauldron", "assets/sprites/icons/cauldron.png");
    loadIcon("carpet", "assets/sprites/icons/carpet.png");
    loadIcon("window", "assets/sprites/icons/window.png");
    loadIcon("chamomile", "assets/sprites/icons/chamomile.png");
    loadIcon("chamomile_seeds", "assets/sprites/icons/chamomile_seeds.png");
    loadIcon("chamomile_powder", "assets/sprites/icons/chamomile_powder.png");
    loadIcon("chamomile_decoction", "assets/sprites/icons/chamomile_decoction.png");
    loadIcon("chamomile_tea", "assets/sprites/icons/chamomile_tea.png");
    loadIcon("chamomile_tincture", "assets/sprites/icons/chamomile_tincture.png");
    loadIcon("berry_juice", "assets/sprites/icons/berry_juice.png");
    loadIcon("berry_decoction", "assets/sprites/icons/berry_decoction.png");
    loadIcon("berry_elixir", "assets/sprites/icons/berry_elixir.png");
    loadIcon("forest_infusion", "assets/sprites/icons/forest_infusion.png");
    loadIcon("tonic_infusion", "assets/sprites/icons/tonic_infusion.png");
    loadIcon("grand_nectar", "assets/sprites/icons/grand_nectar.png");
    loadIcon("acorn", "assets/sprites/icons/acorn.png");

    // 3. Тексты статистики
    dayText = std::make_unique<sf::Text>(font);
    dayText->setCharacterSize(18);
    dayText->setFillColor(sf::Color::White);
    dayText->setPosition({ 15.f, 15.f });

    seedsText = std::make_unique<sf::Text>(font);
    seedsText->setCharacterSize(18);
    seedsText->setFillColor(sf::Color(160, 220, 160));
    seedsText->setPosition({ 15.f, 38.f });

    leavesText = std::make_unique<sf::Text>(font);
    leavesText->setCharacterSize(18);
    leavesText->setFillColor(sf::Color(255, 160, 160));
    leavesText->setPosition({ 15.f, 61.f });

    // 4. Панели (теплый светло-коричневый орех + золото)
    float hotbarY = 600.f - SLOT_SIZE - HOTBAR_MARGIN;
    float hotbarWidth = HOTBAR_SLOTS * SLOT_SIZE + (HOTBAR_SLOTS + 1) * SLOT_PADDING;
    float hotbarHeight = SLOT_SIZE + 2 * SLOT_PADDING;

    hotbarBg.setSize({ hotbarWidth, hotbarHeight });
    hotbarBg.setFillColor(sf::Color(66, 46, 32, 244));
    hotbarBg.setOutlineColor(sf::Color(225, 180, 90));
    hotbarBg.setOutlineThickness(2.2f);
    hotbarBg.setPosition({ HOTBAR_MARGIN, hotbarY - SLOT_PADDING });

    slotShape.setSize({ SLOT_SIZE, SLOT_SIZE });

    // Полоска дня
    dayBarBg.setSize({ 800.f, 8.f });
    dayBarBg.setFillColor(sf::Color(30, 30, 35));
    dayBarBg.setPosition({ 0.f, 0.f });

    dayBar.setSize({ 800.f, 8.f });
    dayBar.setFillColor(sf::Color(235, 185, 55));
    dayBar.setPosition({ 0.f, 0.f });

    // Фон окна инвентаря (увеличенный 580x330, светло-коричневый с золотым контуром)
    inventoryBg.setSize({ INV_W, INV_H });
    inventoryBg.setFillColor(sf::Color(68, 48, 34, 248));
    inventoryBg.setOutlineColor(sf::Color(225, 180, 90));
    inventoryBg.setOutlineThickness(2.5f);
    inventoryBg.setPosition({ INV_X, INV_Y });

    // Корзина
    trashSlot.setSize({ SLOT_SIZE, SLOT_SIZE });
}

// ============================================
// ЗАГРУЗКА ИКОНКИ
// ============================================
void UI::loadIcon(const std::string& id, const std::string& path)
{
    sf::Texture tex;
    if (tex.loadFromFile(path))
    {
        itemIcons[id] = std::move(tex);
    }
}

// ============================================
// ОТРИСОВКА ХОТБАРА С ПОДСВЕТКОЙ
// ============================================
void UI::drawHotbar(sf::RenderWindow& window, const Inventory& inv, int activeSlot, const ItemDatabase& itemDB)
{
    float totalHotbarWidth = HOTBAR_SLOTS * SLOT_SIZE + (HOTBAR_SLOTS + 1) * SLOT_PADDING;
    float hotbarHeight = SLOT_SIZE + 2 * SLOT_PADDING;
    float hotbarX = (static_cast<float>(window.getView().getSize().x) - totalHotbarWidth) / 2.f;
    float hotbarY = static_cast<float>(window.getView().getSize().y) - SLOT_SIZE - 20.f;

    hotbarBg.setSize({ totalHotbarWidth, hotbarHeight });
    hotbarBg.setPosition({ hotbarX, hotbarY - SLOT_PADDING });
    window.draw(hotbarBg);

    sf::RectangleShape hotbarInner({ totalHotbarWidth - 6.f, hotbarHeight - 6.f });
    hotbarInner.setPosition({ hotbarX + 3.f, hotbarY - SLOT_PADDING + 3.f });
    hotbarInner.setFillColor(sf::Color::Transparent);
    hotbarInner.setOutlineColor(sf::Color(150, 112, 68, 150));
    hotbarInner.setOutlineThickness(1.f);
    window.draw(hotbarInner);

    sf::Vector2i mousePixel = getMousePos(window);
    float mx = static_cast<float>(mousePixel.x);
    float my = static_cast<float>(mousePixel.y);

    for (int i = 0; i < HOTBAR_SLOTS; i++)
    {
        float slotX = hotbarX + SLOT_PADDING + i * (SLOT_SIZE + SLOT_PADDING);
        slotShape.setPosition({ slotX, hotbarY });

        bool hovered = isInside(mx, my, slotX, hotbarY, SLOT_SIZE);
        const Item& item = inv.getSlot(i);

        if (hovered && !item.isEmpty())
        {
            const ItemData* d = itemDB.find(item.id);
            std::string label = (d ? d->name : item.id) + getQualityTag(item.quality);
            if (item.id == "watering_can")
            {
                label += " (" + std::to_string(displayWaterLevel) + "/" + std::to_string(displayMaxWater) + ")";
            }
            hoveredItemName = label;
        }

        if (i == activeSlot)
        {
            slotShape.setFillColor(sf::Color(126, 92, 52));
            slotShape.setOutlineColor(sf::Color(255, 218, 85));
            slotShape.setOutlineThickness(2.2f);
        }
        else if (hovered)
        {
            slotShape.setFillColor(sf::Color(112, 82, 56));
            slotShape.setOutlineColor(sf::Color(245, 200, 115));
            slotShape.setOutlineThickness(2.f);
        }
        else
        {
            slotShape.setFillColor(sf::Color(86, 62, 44));
            slotShape.setOutlineColor(sf::Color(145, 108, 72));
            slotShape.setOutlineThickness(1.2f);
        }

        window.draw(slotShape);
        drawItemIcon(window, slotX + 1.f, hotbarY + 1.f, item);
    }
}

// ============================================
// КРАСИВЫЙ HUD (ВРЕМЯ, ДЕНЬ, ЗОЛОТО)
// ============================================
void UI::drawHUD(sf::RenderWindow& window, int currentDay, const std::string& timeStr, bool isCurfew, int hour, int gold)
{
    float hudW = 172.f;
    float hudH = 74.f;
    float hudX = static_cast<float>(window.getView().getSize().x) - hudW - 18.f;
    float hudY = 14.f;

    // Тёплая деревянная табличка с золотой рамкой
    sf::RectangleShape hudBg({ hudW, hudH });
    hudBg.setPosition({ hudX, hudY });
    hudBg.setFillColor(sf::Color(64, 45, 31, 242));
    hudBg.setOutlineColor(isCurfew ? sf::Color(255, 95, 90) : sf::Color(225, 180, 88));
    hudBg.setOutlineThickness(2.2f);
    window.draw(hudBg);

    sf::RectangleShape hudInner({ hudW - 8.f, hudH - 8.f });
    hudInner.setPosition({ hudX + 4.f, hudY + 4.f });
    hudInner.setFillColor(sf::Color::Transparent);
    hudInner.setOutlineColor(sf::Color(150, 112, 68, 160));
    hudInner.setOutlineThickness(1.f);
    window.draw(hudInner);

    // Верхняя плашка заголовка дня
    sf::RectangleShape topStrip({ hudW - 10.f, 26.f });
    topStrip.setPosition({ hudX + 5.f, hudY + 5.f });
    topStrip.setFillColor(sf::Color(84, 58, 38, 220));
    window.draw(topStrip);

    // Значок времени дня (солнце с ореолом / луна)
    sf::CircleShape sunAura(9.f);
    sunAura.setPosition({ hudX + 11.f, hudY + 9.f });
    bool isDaytime = (hour >= 6 && hour < 19);
    sunAura.setFillColor(isDaytime ? sf::Color(255, 215, 70, 60) : sf::Color(150, 200, 255, 55));
    window.draw(sunAura);

    sf::CircleShape sun(6.f);
    sun.setPosition({ hudX + 14.f, hudY + 12.f });
    sun.setFillColor(isDaytime ? sf::Color(255, 220, 75) : sf::Color(175, 215, 255));
    window.draw(sun);

    // День
    sf::Text dayTxt(font);
    dayTxt.setString(toUtf8("День " + std::to_string(currentDay)));
    dayTxt.setCharacterSize(15);
    dayTxt.setStyle(sf::Text::Bold);
    dayTxt.setFillColor(sf::Color(255, 232, 145));
    dayTxt.setPosition({ hudX + 34.f, hudY + 8.f });
    window.draw(dayTxt);

    // Время (06:00 ... 02:00)
    sf::Text timeTxt(font);
    timeTxt.setString(timeStr);
    timeTxt.setCharacterSize(15);
    timeTxt.setStyle(sf::Text::Bold);
    timeTxt.setFillColor(isCurfew ? sf::Color(255, 95, 95) : sf::Color(250, 240, 220));
    timeTxt.setPosition({ hudX + 14.f, hudY + 40.f });
    window.draw(timeTxt);

    // Разделитель в нижней строке
    sf::RectangleShape vSep({ 1.5f, 22.f });
    vSep.setPosition({ hudX + 72.f, hudY + 40.f });
    vSep.setFillColor(sf::Color(145, 108, 68, 170));
    window.draw(vSep);

    // Золотая монетка с внутренним ободком
    sf::CircleShape coin(7.f);
    coin.setPosition({ hudX + 82.f, hudY + 43.f });
    coin.setFillColor(sf::Color(255, 212, 45));
    coin.setOutlineColor(sf::Color(165, 115, 22));
    coin.setOutlineThickness(1.5f);
    window.draw(coin);

    sf::CircleShape coinShine(3.f);
    coinShine.setPosition({ hudX + 84.f, hudY + 45.f });
    coinShine.setFillColor(sf::Color(255, 245, 160));
    window.draw(coinShine);

    // Монеты / золото игрока
    sf::Text goldTxt(font);
    goldTxt.setString(std::to_string(gold) + "g");
    goldTxt.setCharacterSize(14);
    goldTxt.setFillColor(sf::Color(255, 230, 110));
    goldTxt.setStyle(sf::Text::Bold);
    goldTxt.setPosition({ hudX + 102.f, hudY + 40.f });
    window.draw(goldTxt);
}

// ============================================
// ОТРИСОВКА ТЕКСТА (УСТАРЕВШЕЕ, ДЛЯ СОВМЕСТИМОСТИ)
// ============================================
void UI::drawTexts(sf::RenderWindow& window,
    int currentDay,
    int seeds,
    int leaves)
{
    // Сырые счетчики семян и ягод убраны по просьбе игрока ("лишнее убери")
}

// ============================================
// ПОЛОСКА ДНЯ
// ============================================
void UI::drawDayBar(sf::RenderWindow& window, float dayProgress)
{
    // Заменено на красивый HUD с часами
}

sf::FloatRect UI::getInventoryTabRect(int tabIndex)
{
    float tabW = 78.f;
    float tabH = 44.f;
    float gap = 10.f;
    float tabX = INV_X + static_cast<float>(tabIndex) * (tabW + gap);
    float tabY = INV_Y - 46.f;
    return sf::FloatRect({ tabX, tabY }, { tabW, tabH });
}

sf::FloatRect UI::getTrashSlotRect()
{
    float trashX = INV_X + INV_W - GRID_OFFSET_X - INV_SLOT_SIZE;
    float trashY = INV_Y + 22.f + 3.f * (INV_SLOT_SIZE + INV_SLOT_PADDING) + 14.f + INV_SLOT_SIZE + 18.f;
    return sf::FloatRect({ trashX, trashY }, { INV_SLOT_SIZE, INV_SLOT_SIZE });
}

sf::FloatRect UI::getJournalCategoryRect(int catIndex)
{
    float tabX = INV_X + 20.f + 556.f + 16.f; // 682.f
    float ty = INV_Y + 52.f + static_cast<float>(catIndex) * 52.f;
    return sf::FloatRect({ tabX, ty }, { 166.f, 42.f });
}

sf::FloatRect UI::getJournalPrevPageRect()
{
    return sf::FloatRect({ INV_X + 200.f, INV_Y + 398.f }, { 42.f, 28.f });
}

sf::FloatRect UI::getJournalNextPageRect()
{
    return sf::FloatRect({ INV_X + 360.f, INV_Y + 398.f }, { 42.f, 28.f });
}

sf::FloatRect UI::getChestDepositSimilarRect()
{
    return sf::FloatRect({ CHEST_X + CHEST_W - GRID_OFFSET_X - 180.f, CHEST_Y + 7.f }, { 180.f, 26.f });
}

// ============================================
// ИНВЕНТАРЬ (РЮКЗАК + ВКЛАДКИ)
// ============================================
void UI::drawInventory(sf::RenderWindow& window,
    const Inventory& inv,
    int activeSlot,
    bool isOpen,
    bool isDragging,
    bool chestOpen,
    const ItemDatabase& itemDB,
    int currentTab,
    int journalCategory,
    const AlchemySystem* alchemy,
    const std::vector<QuestRecord>* dailyQuests,
    const SkillSystem* skills,
    int selectedInvSlot,
    int currentDay,
    int journalPage)
{
    if (!isOpen) return;

    if (chestOpen)
    {
        inventoryBg.setSize({ INV_W, INV_CHEST_H });
        inventoryBg.setPosition({ INV_X, INV_CHEST_Y });
        inventoryBg.setFillColor(sf::Color(68, 48, 34, 248));
        inventoryBg.setOutlineColor(sf::Color(225, 180, 90));
        window.draw(inventoryBg);

        sf::RectangleShape inner({ INV_W - 10.f, INV_CHEST_H - 10.f });
        inner.setPosition({ INV_X + 5.f, INV_CHEST_Y + 5.f });
        inner.setFillColor(sf::Color::Transparent);
        inner.setOutlineColor(sf::Color(150, 112, 68, 150));
        inner.setOutlineThickness(1.f);
        window.draw(inner);

        sf::Text invTitle(font);
        invTitle.setString(toUtf8("Инвентарь"));
        invTitle.setCharacterSize(16);
        invTitle.setStyle(sf::Text::Bold);
        invTitle.setFillColor(sf::Color(255, 228, 148));
        invTitle.setPosition({ INV_X + GRID_OFFSET_X, INV_CHEST_Y + 10.f });
        window.draw(invTitle);
    }
    else
    {
        // Вкладки сверху инвентаря (5 крупных вкладок с картинками в тёплой палитре)
        const char* tabNames[] = { "Рюкзак", "Крафт", "Дневник", "Навыки", "Статистика" };
        sf::Vector2i mpos = getMousePos(window);
        float mx = static_cast<float>(mpos.x);
        float my = static_cast<float>(mpos.y);

        for (int t = 0; t < 5; t++)
        {
            sf::FloatRect tr = getInventoryTabRect(t);
            float tabX = tr.position.x;
            float tabY = tr.position.y;
            float tabW = tr.size.x;
            float tabH = tr.size.y;

            bool tabHovered = tr.contains({ mx, my });
            if (tabHovered)
            {
                hoveredItemName = tabNames[t];
            }

            sf::RectangleShape tabShape({ tabW, tabH });
            tabShape.setPosition({ tabX, tabY });
            if (t == currentTab)
            {
                tabShape.setFillColor(sf::Color(86, 61, 42));
                tabShape.setOutlineColor(sf::Color(255, 218, 85));
                tabShape.setOutlineThickness(2.2f);
            }
            else
            {
                tabShape.setFillColor(tabHovered ? sf::Color(74, 52, 36) : sf::Color(52, 37, 26));
                tabShape.setOutlineColor(sf::Color(150, 112, 72));
                tabShape.setOutlineThickness(1.5f);
            }
            window.draw(tabShape);

            float cx = tabX + tabW / 2.f;
            float cy = tabY + tabH / 2.f;

            if (t == 0) // Рюкзак
            {
                sf::RectangleShape bag({ 24.f, 24.f });
                bag.setPosition({ cx - 12.f, cy - 10.f });
                bag.setFillColor(sf::Color(168, 108, 58));
                bag.setOutlineColor(sf::Color(70, 40, 18));
                bag.setOutlineThickness(1.5f);
                window.draw(bag);

                sf::RectangleShape flap({ 24.f, 9.f });
                flap.setPosition({ cx - 12.f, cy - 10.f });
                flap.setFillColor(sf::Color(200, 134, 74));
                flap.setOutlineColor(sf::Color(70, 40, 18));
                flap.setOutlineThickness(1.2f);
                window.draw(flap);

                sf::RectangleShape buckle({ 6.f, 5.f });
                buckle.setPosition({ cx - 3.f, cy - 2.f });
                buckle.setFillColor(sf::Color(245, 205, 65));
                window.draw(buckle);
            }
            else if (t == 1) // Крафт
            {
                auto it = itemIcons.find("axe");
                if (it != itemIcons.end())
                {
                    sf::Sprite sp(it->second);
                    sp.setScale({ 28.f / 32.f, 28.f / 32.f });
                    sp.setPosition({ cx - 14.f, cy - 14.f });
                    window.draw(sp);
                }
            }
            else if (t == 2) // Дневник
            {
                sf::RectangleShape cover({ 24.f, 26.f });
                cover.setPosition({ cx - 12.f, cy - 13.f });
                cover.setFillColor(sf::Color(145, 72, 46));
                cover.setOutlineColor(sf::Color(65, 30, 18));
                cover.setOutlineThickness(1.4f);
                window.draw(cover);

                sf::RectangleShape spine({ 5.f, 26.f });
                spine.setPosition({ cx - 12.f, cy - 13.f });
                spine.setFillColor(sf::Color(95, 45, 28));
                window.draw(spine);

                sf::RectangleShape pages({ 13.f, 20.f });
                pages.setPosition({ cx - 4.f, cy - 10.f });
                pages.setFillColor(sf::Color(245, 234, 205));
                window.draw(pages);

                sf::RectangleShape ribbon({ 4.f, 9.f });
                ribbon.setPosition({ cx + 3.f, cy + 6.f });
                ribbon.setFillColor(sf::Color(225, 60, 65));
                window.draw(ribbon);
            }
            else if (t == 3) // Навыки
            {
                drawQualityStar(window, cx, cy, 13.f, ItemQuality::Gold);
            }
            else if (t == 4) // Статистика
            {
                sf::RectangleShape b1({ 6.f, 11.f });
                b1.setPosition({ cx - 12.f, cy + 1.f });
                b1.setFillColor(sf::Color(105, 220, 130));
                window.draw(b1);

                sf::RectangleShape b2({ 6.f, 21.f });
                b2.setPosition({ cx - 3.f, cy - 9.f });
                b2.setFillColor(sf::Color(255, 215, 75));
                window.draw(b2);

                sf::RectangleShape b3({ 6.f, 16.f });
                b3.setPosition({ cx + 6.f, cy - 4.f });
                b3.setFillColor(sf::Color(125, 205, 255));
                window.draw(b3);

                sf::RectangleShape axis({ 28.f, 2.f });
                axis.setPosition({ cx - 14.f, cy + 12.f });
                axis.setFillColor(sf::Color(235, 215, 180));
                window.draw(axis);
            }
        }

        inventoryBg.setSize({ INV_W, INV_H });
        inventoryBg.setPosition({ INV_X, INV_Y });
        inventoryBg.setFillColor(sf::Color(68, 48, 34, 248));
        inventoryBg.setOutlineColor(sf::Color(225, 180, 90));
        window.draw(inventoryBg);

        sf::RectangleShape inner({ INV_W - 10.f, INV_H - 10.f });
        inner.setPosition({ INV_X + 5.f, INV_Y + 5.f });
        inner.setFillColor(sf::Color::Transparent);
        inner.setOutlineColor(sf::Color(150, 112, 68, 150));
        inner.setOutlineThickness(1.f);
        window.draw(inner);
    }

    if (!chestOpen && currentTab == 1)
    {
        drawCraftingTab(window, inv, itemDB);
        return;
    }
    if (!chestOpen && currentTab == 2)
    {
        drawJournalTab(window, journalCategory, alchemy, dailyQuests, &inv, journalPage);
        return;
    }
    if (!chestOpen && currentTab == 3)
    {
        drawSkillsTab(window, skills);
        return;
    }
    if (!chestOpen && currentTab == 4)
    {
        drawStatsTab(window, skills, currentDay);
        return;
    }

    const float GRID_X = INV_X + GRID_OFFSET_X;
    float GRID_Y = chestOpen ? (INV_CHEST_Y + 38.f) : (INV_Y + 22.f);

    sf::Vector2i mousePixel = getMousePos(window);
    float mx = static_cast<float>(mousePixel.x);
    float my = static_cast<float>(mousePixel.y);

    sf::RectangleShape bigSlot({ INV_SLOT_SIZE, INV_SLOT_SIZE });

    // 1. Рюкзак: слоты 9-35
    for (int row = 0; row < 3; row++)
    {
        for (int col = 0; col < 9; col++)
        {
            float x = GRID_X + col * (INV_SLOT_SIZE + INV_SLOT_PADDING);
            float y = GRID_Y + row * (INV_SLOT_SIZE + INV_SLOT_PADDING);

            bigSlot.setPosition({ x, y });

            bool hovered = isInside(mx, my, x, y, INV_SLOT_SIZE);
            int slotIndex = 9 + row * 9 + col;
            const Item& item = inv.getSlot(slotIndex);

            if (hovered && !item.isEmpty() && !isDragging)
            {
                const ItemData* d = itemDB.find(item.id);
                if (d)
                {
                    std::string label = d->name + getQualityTag(item.quality);
                    if (item.id == "watering_can") label += " (" + std::to_string(displayWaterLevel) + "/" + std::to_string(displayMaxWater) + ")";
                    hoveredItemName = label;
                }
            }

            if (slotIndex == selectedInvSlot)
            {
                bigSlot.setFillColor(sf::Color(126, 92, 52));
                bigSlot.setOutlineColor(sf::Color(255, 218, 85));
                bigSlot.setOutlineThickness(2.5f);
            }
            else if (hovered)
            {
                bigSlot.setFillColor(sf::Color(112, 82, 56));
                bigSlot.setOutlineColor(sf::Color(245, 200, 115));
                bigSlot.setOutlineThickness(2.f);
            }
            else
            {
                bigSlot.setFillColor(sf::Color(92, 67, 48));
                bigSlot.setOutlineColor(sf::Color(150, 114, 76));
                bigSlot.setOutlineThickness(1.4f);
            }
            window.draw(bigSlot);
            drawItemIcon(window, x, y, item, INV_SLOT_SIZE);
        }
    }

    // 2. Хотбар в инвентаре: слоты 0-8
    float hotbarY = GRID_Y + 3.f * (INV_SLOT_SIZE + INV_SLOT_PADDING) + 14.f;
    for (int col = 0; col < 9; col++)
    {
        float x = GRID_X + col * (INV_SLOT_SIZE + INV_SLOT_PADDING);
        float y = hotbarY;

        bigSlot.setPosition({ x, y });

        bool hovered = isInside(mx, my, x, y, INV_SLOT_SIZE);
        const Item& item = inv.getSlot(col);

        if (hovered && !item.isEmpty() && !isDragging)
        {
            const ItemData* d = itemDB.find(item.id);
            if (d)
            {
                std::string label = d->name + getQualityTag(item.quality);
                if (item.id == "watering_can") label += " (" + std::to_string(displayWaterLevel) + "/" + std::to_string(displayMaxWater) + ")";
                hoveredItemName = label;
            }
        }

        if (col == activeSlot)
        {
            bigSlot.setFillColor(sf::Color(126, 92, 52));
            bigSlot.setOutlineColor(sf::Color(255, 218, 85));
            bigSlot.setOutlineThickness(2.5f);
        }
        else if (hovered)
        {
            bigSlot.setFillColor(sf::Color(112, 82, 56));
            bigSlot.setOutlineColor(sf::Color(245, 200, 115));
            bigSlot.setOutlineThickness(2.f);
        }
        else
        {
            bigSlot.setFillColor(sf::Color(92, 67, 48));
            bigSlot.setOutlineColor(sf::Color(150, 114, 76));
            bigSlot.setOutlineThickness(1.4f);
        }
        window.draw(bigSlot);
        drawItemIcon(window, x, y, item, INV_SLOT_SIZE);
    }

    // 3. Корзина + подсказка слева
    if (!chestOpen)
    {
        sf::FloatRect tr = getTrashSlotRect();
        float trashX = tr.position.x;
        float trashY = tr.position.y;

        sf::Text tip(font);
        tip.setString(toUtf8("Дв. клик / Shift+ЛКМ: быстрый перенос  •  Удержать ПКМ: осмотр"));
        tip.setCharacterSize(12);
        tip.setFillColor(sf::Color(225, 208, 180, 215));
        tip.setPosition({ GRID_X, trashY + 12.f });
        window.draw(tip);

        sf::Text tip2(font);
        tip2.setString(toUtf8("Клик ПКМ (или Ctrl+ЛКМ): разделить стопку  •  ПКМ с предметом: +1 шт."));
        tip2.setCharacterSize(12);
        tip2.setFillColor(sf::Color(255, 222, 130, 215));
        tip2.setPosition({ GRID_X, trashY + 32.f });
        window.draw(tip2);

        trashSlot.setSize({ tr.size.x, tr.size.y });
        trashSlot.setPosition({ trashX, trashY });

        bool hoveredTrash = tr.contains({ mx, my });
        if (hoveredTrash)
        {
            hoveredItemName = "Корзина (удалить)";
        }

        if (hoveredTrash && isDragging)
        {
            trashSlot.setFillColor(sf::Color(150, 40, 42));
            trashSlot.setOutlineColor(sf::Color(255, 95, 95));
            trashSlot.setOutlineThickness(2.5f);
        }
        else if (hoveredTrash)
        {
            trashSlot.setFillColor(sf::Color(110, 46, 44));
            trashSlot.setOutlineColor(sf::Color(240, 100, 95));
            trashSlot.setOutlineThickness(2.f);
        }
        else
        {
            trashSlot.setFillColor(sf::Color(86, 44, 42, 235));
            trashSlot.setOutlineColor(sf::Color(180, 90, 80));
            trashSlot.setOutlineThickness(1.5f);
        }
        window.draw(trashSlot);

        auto itTrash = itemIcons.find("trash");
        if (itTrash != itemIcons.end())
        {
            sf::Sprite trashSpr(itTrash->second);
            trashSpr.setScale({ 1.25f, 1.25f });
            trashSpr.setPosition({ trashX + 12.f, trashY + 12.f });
            window.draw(trashSpr);
        }
    }
}

// ============================================
// СУНДУК
// ============================================
void UI::drawChest(sf::RenderWindow& window,
    const Inventory& chestInv,
    int slotCount,
    bool isOpen,
    const ItemDatabase& itemDB,
    const std::string& customTitle,
    int selectedChestSlot)
{
    if (!isOpen) return;

    bool isShipping = (customTitle.find("сбыта") != std::string::npos || customTitle.find("продаж") != std::string::npos);

    sf::RectangleShape chestBg({ CHEST_W, CHEST_H });
    chestBg.setFillColor(isShipping ? sf::Color(74, 52, 28, 248) : sf::Color(78, 54, 34, 248));
    chestBg.setOutlineColor(isShipping ? sf::Color(255, 215, 75) : sf::Color(225, 180, 90));
    chestBg.setOutlineThickness(2.5f);
    chestBg.setPosition({ CHEST_X, CHEST_Y });
    window.draw(chestBg);

    sf::RectangleShape chestInner({ CHEST_W - 10.f, CHEST_H - 10.f });
    chestInner.setPosition({ CHEST_X + 5.f, CHEST_Y + 5.f });
    chestInner.setFillColor(sf::Color::Transparent);
    chestInner.setOutlineColor(isShipping ? sf::Color(215, 170, 65, 160) : sf::Color(155, 116, 70, 160));
    chestInner.setOutlineThickness(1.f);
    window.draw(chestInner);

    sf::Text title(font);
    title.setString(toUtf8(customTitle.empty() ? "Сундук" : customTitle));
    title.setCharacterSize(16);
    title.setStyle(sf::Text::Bold);
    title.setFillColor(isShipping ? sf::Color(255, 232, 115) : sf::Color(255, 226, 150));
    title.setPosition({ CHEST_X + GRID_OFFSET_X, CHEST_Y + 10.f });
    window.draw(title);

    sf::Vector2i mousePixel = getMousePos(window);
    float mx = static_cast<float>(mousePixel.x);
    float my = static_cast<float>(mousePixel.y);

    if (!isShipping)
    {
        sf::FloatRect depRect = getChestDepositSimilarRect();
        bool hovDep = depRect.contains({ mx, my });
        sf::RectangleShape depBtn({ depRect.size.x, depRect.size.y });
        depBtn.setPosition({ depRect.position.x, depRect.position.y });
        depBtn.setFillColor(hovDep ? sf::Color(115, 84, 52) : sf::Color(88, 62, 40));
        depBtn.setOutlineColor(hovDep ? sf::Color(255, 220, 105) : sf::Color(195, 152, 85));
        depBtn.setOutlineThickness(1.5f);
        window.draw(depBtn);

        sf::Text depTxt(font);
        depTxt.setString(toUtf8("Сложить похожее"));
        depTxt.setCharacterSize(12);
        depTxt.setStyle(sf::Text::Bold);
        depTxt.setFillColor(hovDep ? sf::Color(255, 245, 200) : sf::Color(240, 222, 185));
        sf::FloatRect db = depTxt.getLocalBounds();
        depTxt.setPosition({ depRect.position.x + (depRect.size.x - db.size.x) / 2.f - db.position.x, depRect.position.y + 5.f });
        window.draw(depTxt);
    }

    const float GRID_X = CHEST_X + GRID_OFFSET_X;
    const float GRID_Y = CHEST_Y + 40.f;

    sf::RectangleShape bigSlot({ INV_SLOT_SIZE, INV_SLOT_SIZE });
    int rows = slotCount / 9;

    for (int row = 0; row < rows; row++)
    {
        for (int col = 0; col < 9; col++)
        {
            float x = GRID_X + col * (INV_SLOT_SIZE + INV_SLOT_PADDING);
            float y = GRID_Y + row * (INV_SLOT_SIZE + INV_SLOT_PADDING);

            bigSlot.setPosition({ x, y });

            bool hovered = isInside(mx, my, x, y, INV_SLOT_SIZE);
            int slotIndex = row * 9 + col;
            const Item& item = chestInv.getSlot(slotIndex);

            if (hovered && !item.isEmpty())
            {
                const ItemData* d = itemDB.find(item.id);
                if (d)
                {
                    std::string label = d->name + getQualityTag(item.quality);
                    if (item.id == "watering_can") label += " (" + std::to_string(displayWaterLevel) + "/" + std::to_string(displayMaxWater) + ")";
                    hoveredItemName = label;
                }
            }

            if (slotIndex == selectedChestSlot)
            {
                bigSlot.setFillColor(sf::Color(130, 96, 54));
                bigSlot.setOutlineColor(sf::Color(255, 218, 85));
                bigSlot.setOutlineThickness(2.5f);
            }
            else if (hovered)
            {
                bigSlot.setFillColor(sf::Color(120, 88, 58));
                bigSlot.setOutlineColor(sf::Color(245, 200, 115));
                bigSlot.setOutlineThickness(2.f);
            }
            else
            {
                bigSlot.setFillColor(sf::Color(102, 74, 49));
                bigSlot.setOutlineColor(sf::Color(165, 126, 80));
                bigSlot.setOutlineThickness(1.4f);
            }
            window.draw(bigSlot);
            drawItemIcon(window, x, y, item, INV_SLOT_SIZE);
        }
    }
}

// ============================================
// ВСПОМОГАТЕЛЬНЫЕ МЕТОДЫ (ФОЛЛБЭК ЦВЕТОВ)
// ============================================
sf::Color UI::getItemColor(const std::string& id)
{
    if (id == "hoe") return sf::Color(139, 90, 43);
    if (id == "watering_can") return sf::Color(70, 130, 220);
    if (id == "axe") return sf::Color(180, 70, 40);
    if (id == "pickaxe") return sf::Color(100, 100, 130);
    if (id == "seeds") return sf::Color(100, 180, 100);
    if (id == "leaves") return sf::Color(150, 220, 100);
    if (id == "berry") return sf::Color(220, 50, 60);
    if (id == "wood") return sf::Color(150, 100, 50);
    if (id == "stone") return sf::Color(120, 120, 120);
    if (id == "fiber") return sf::Color(80, 160, 60);
    if (id == "chest") return sf::Color(140, 95, 50);
    if (id == "bed") return sf::Color(160, 70, 70);
    if (id == "cauldron") return sf::Color(60, 60, 70);
    if (id == "carpet") return sf::Color(80, 70, 90);
    if (id == "window") return sf::Color(220, 200, 130);
    if (id == "alchemist_table") return sf::Color(150, 110, 60);
    return sf::Color(120, 120, 120);
}

std::string UI::getItemLetter(const std::string& id)
{
    if (id == "hoe") return "H";
    if (id == "watering_can") return "W";
    if (id == "axe") return "A";
    if (id == "pickaxe") return "P";
    if (id == "seeds") return "S";
    if (id == "leaves") return "L";
    if (id == "berry") return "B";
    if (id == "wood") return "Wd";
    if (id == "stone") return "St";
    if (id == "fiber") return "Fb";
    if (id == "chest") return "Ch";
    if (id == "bed") return "Bd";
    if (id == "cauldron") return "Cd";
    if (id == "carpet") return "Cp";
    if (id == "window") return "Wn";
    if (id == "alchemist_table") return "Tb";
    return "?";
}

// ============================================
// ОТРИСОВКА ИКОНКИ
// ============================================
void UI::drawItemIcon(sf::RenderWindow& window,
    float x, float y,
    const Item& item,
    float targetSlotSize) const
{
    if (item.isEmpty()) return;

    float iconScale = (targetSlotSize > 56.f) ? 1.375f : 1.0f; // 44px в 64x64 слоте, 32px в 52x52
    float iconPx = 32.f * iconScale;
    float pad = (targetSlotSize - iconPx) / 2.f;

    auto it = itemIcons.find(item.id);
    if (it != itemIcons.end())
    {
        sf::Sprite sprite(it->second);
        sprite.setScale({ iconScale, iconScale });
        sprite.setPosition({ x + pad, y + pad });
        window.draw(sprite);
    }
    else
    {
        sf::RectangleShape icon({ targetSlotSize - 10.f, targetSlotSize - 10.f });
        icon.setPosition({ x + 5.f, y + 5.f });
        icon.setFillColor(getItemColor(item.id));
        window.draw(icon);

        sf::Text letter(font);
        letter.setString(getItemLetter(item.id));
        letter.setCharacterSize(targetSlotSize > 56.f ? 22 : 18);
        letter.setFillColor(sf::Color::White);
        letter.setPosition({ x + 14.f, y + 12.f });
        window.draw(letter);
    }

    if (item.quality != ItemQuality::Normal)
    {
        drawQualityStar(window, x + 12.f, y + targetSlotSize - 12.f, targetSlotSize > 56.f ? 6.5f : 5.5f, item.quality);
    }

    if (item.id == "watering_can")
    {
        float barW = targetSlotSize - 14.f;
        float barH = (targetSlotSize > 56.f) ? 6.f : 5.f;
        float bx = x + 7.f;
        float by = y + targetSlotSize - barH - 6.f;

        sf::RectangleShape barBg({ barW, barH });
        barBg.setPosition({ bx, by });
        barBg.setFillColor(sf::Color(22, 18, 16, 220));
        barBg.setOutlineColor(sf::Color(70, 120, 165));
        barBg.setOutlineThickness(1.f);
        window.draw(barBg);

        float pct = (displayMaxWater > 0) ? std::clamp(static_cast<float>(displayWaterLevel) / static_cast<float>(displayMaxWater), 0.f, 1.f) : 0.f;
        if (pct > 0.f)
        {
            sf::RectangleShape fill({ (barW - 2.f) * pct, barH - 2.f });
            fill.setPosition({ bx + 1.f, by + 1.f });
            fill.setFillColor(pct > 0.25f ? sf::Color(70, 185, 255) : sf::Color(255, 130, 80));
            window.draw(fill);
        }
    }

    if (item.count > 1)
    {
        sf::Text shadow(font);
        shadow.setString(std::to_string(item.count));
        shadow.setCharacterSize(targetSlotSize > 56.f ? 16 : 14);
        shadow.setFillColor(sf::Color(0, 0, 0, 230));
        shadow.setPosition({ x + targetSlotSize - 21.f, y + targetSlotSize - 21.f });
        window.draw(shadow);

        sf::Text countText(font);
        countText.setString(std::to_string(item.count));
        countText.setCharacterSize(targetSlotSize > 56.f ? 16 : 14);
        countText.setFillColor(sf::Color::White);
        countText.setPosition({ x + targetSlotSize - 22.f, y + targetSlotSize - 22.f });
        window.draw(countText);
    }
}

// ============================================
// ДРОП НА ЗЕМЛЕ
// ============================================
void UI::drawDroppedItem(sf::RenderWindow& window, const DroppedItem& drop)
{
    float bob = std::sin(drop.age * 4.f) * 3.f;
    float x = drop.position.x;
    float y = drop.position.y + bob;

    sf::CircleShape shadow(7.f);
    shadow.setFillColor(sf::Color(0, 0, 0, 80));
    shadow.setScale({ 1.4f, 0.6f });
    shadow.setPosition({ x + 3.f, drop.position.y + 16.f });
    window.draw(shadow);

    auto it = itemIcons.find(drop.item.id);
    if (it != itemIcons.end())
    {
        sf::Sprite sprite(it->second);
        sprite.setScale({ 22.f / 32.f, 22.f / 32.f });
        sprite.setPosition({ x + 4.f, y });
        window.draw(sprite);
    }
    else
    {
        sf::RectangleShape icon({ 22.f, 22.f });
        icon.setPosition({ x + 4.f, y });
        icon.setFillColor(getItemColor(drop.item.id));
        window.draw(icon);

        sf::Text letter(font);
        letter.setString(getItemLetter(drop.item.id));
        letter.setCharacterSize(13);
        letter.setFillColor(sf::Color::White);
        letter.setPosition({ x + 9.f, y + 2.f });
        window.draw(letter);
    }

    if (drop.item.quality != ItemQuality::Normal)
    {
        drawQualityStar(window, x + 7.f, y + 18.f, 4.5f, drop.item.quality);
    }
}

// ============================================
// УВЕДОМЛЕНИЕ ПРИ ВЗЯТИИ В РУКИ (UTF-8 РУССКИЙ)
// ============================================
void UI::drawActiveItemNotification(sf::RenderWindow& window, const std::string& itemName, float timer, bool hasInteractionPrompt)
{
    if (itemName.empty() || timer <= 0.f) return;

    float alphaFactor = (timer > 1.2f) ? 1.f : (timer / 1.2f);
    uint8_t a = static_cast<uint8_t>(std::clamp(alphaFactor * 255.f, 0.f, 255.f));

    sf::Text text(font);
    text.setString(toUtf8(itemName));
    text.setCharacterSize(18);

    sf::FloatRect bounds = text.getLocalBounds();
    text.setOrigin({ bounds.position.x + bounds.size.x / 2.f, bounds.position.y + bounds.size.y / 2.f });

    float centerX = static_cast<float>(window.getView().getSize().x) / 2.f;
    float extraOffset = hasInteractionPrompt ? 34.f : 0.f;
    float posY = static_cast<float>(window.getView().getSize().y) - SLOT_SIZE - 20.f - 26.f - extraOffset;

    // Черная тень
    text.setFillColor(sf::Color(0, 0, 0, a));
    text.setPosition({ centerX + 1.f, posY + 1.f });
    window.draw(text);

    // Белый основной текст
    text.setFillColor(sf::Color(255, 255, 255, a));
    text.setPosition({ centerX, posY });
    window.draw(text);
}

void UI::drawInteractionPrompt(sf::RenderWindow& window, const std::string& prompt)
{
    if (prompt.empty()) return;

    sf::Text text(font);
    text.setString(toUtf8(prompt));
    text.setCharacterSize(17);
    text.setStyle(sf::Text::Bold);

    sf::FloatRect bounds = text.getLocalBounds();
    float padX = 14.f;
    float boxW = bounds.size.x + padX * 2.f;
    float boxH = 30.f;

    float centerX = static_cast<float>(window.getView().getSize().x) / 2.f;
    float hotbarTop = static_cast<float>(window.getView().getSize().y) - SLOT_SIZE - 20.f - SLOT_PADDING;
    float boxX = centerX - boxW / 2.f;
    float boxY = hotbarTop - boxH - 10.f;

    sf::RectangleShape bg({ boxW, boxH });
    bg.setPosition({ boxX, boxY });
    bg.setFillColor(sf::Color(42, 30, 21, 224));
    bg.setOutlineColor(sf::Color(225, 180, 90, 215));
    bg.setOutlineThickness(1.6f);
    window.draw(bg);

    text.setOrigin({ bounds.position.x + bounds.size.x / 2.f, bounds.position.y + bounds.size.y / 2.f });
    text.setFillColor(sf::Color(20, 14, 10, 220));
    text.setPosition({ centerX + 1.f, boxY + boxH / 2.f + 1.f });
    window.draw(text);

    text.setFillColor(sf::Color(255, 240, 185));
    text.setPosition({ centerX, boxY + boxH / 2.f });
    window.draw(text);
}

// ============================================
// ВСПЛЫВАЮЩИЙ ТЕКСТ ПОДБОРА (UTF-8 РУССКИЙ)
// ============================================
void UI::drawFloatingTexts(sf::RenderWindow& window, const std::vector<FloatingText>& texts)
{
    for (const auto& ft : texts)
    {
        float alphaFactor = std::min(1.f, ft.timer / 0.4f);
        uint8_t a = static_cast<uint8_t>(alphaFactor * 255.f);

        sf::Text shadow(font);
        shadow.setString(toUtf8(ft.text));
        shadow.setCharacterSize(15);
        shadow.setFillColor(sf::Color(0, 0, 0, a));
        shadow.setPosition({ ft.position.x + 1.f, ft.position.y + 1.f });
        window.draw(shadow);

        sf::Text txt(font);
        txt.setString(toUtf8(ft.text));
        txt.setCharacterSize(15);
        txt.setFillColor(sf::Color(ft.color.r, ft.color.g, ft.color.b, a));
        txt.setPosition(ft.position);
        window.draw(txt);
    }
}

// ============================================
// ТУЛТИП ПОД МЫШЬЮ (UTF-8 РУССКИЙ)
// ============================================
void UI::drawTooltip(sf::RenderWindow& window, sf::Vector2i mousePos, const std::string& text)
{
    if (text.empty()) return;

    sf::Text txt(font);
    txt.setString(toUtf8(text));
    txt.setCharacterSize(15);
    txt.setFillColor(sf::Color(245, 245, 245));

    sf::FloatRect bounds = txt.getLocalBounds();
    float padX = 10.f;
    float padY = 6.f;
    float boxW = bounds.size.x + padX * 2.f;
    float boxH = bounds.size.y + padY * 2.f;

    float posX = static_cast<float>(mousePos.x) + 14.f;
    float posY = static_cast<float>(mousePos.y) + 14.f;

    float winW = static_cast<float>(window.getView().getSize().x);
    float winH = static_cast<float>(window.getView().getSize().y);

    if (posX + boxW > winW - 6.f) posX = static_cast<float>(mousePos.x) - boxW - 8.f;
    if (posY + boxH > winH - 6.f) posY = static_cast<float>(mousePos.y) - boxH - 8.f;
    if (posX < 6.f) posX = 6.f;
    if (posY < 6.f) posY = 6.f;

    sf::RectangleShape box({ boxW, boxH });
    box.setFillColor(sf::Color(20, 22, 28, 250));
    box.setOutlineColor(sf::Color(160, 130, 80));
    box.setOutlineThickness(1.5f);
    box.setPosition({ posX, posY });

    txt.setPosition({ posX + padX - bounds.position.x, posY + padY - bounds.position.y });

    window.draw(box);
    window.draw(txt);
}

// ============================================
// ПОДРОБНАЯ КАРТОЧКА ПРЕДМЕТА ПРИ ЗАЖАТИИ ПКМ
// ============================================
void UI::drawDetailedItemCard(sf::RenderWindow& window, sf::Vector2i mousePos, const ItemData& data, ItemQuality quality)
{
    float cardW = 310.f;
    float cardH = 195.f;

    float posX = static_cast<float>(mousePos.x) + 16.f;
    float posY = static_cast<float>(mousePos.y) + 16.f;

    float winW = static_cast<float>(window.getView().getSize().x);
    float winH = static_cast<float>(window.getView().getSize().y);

    if (posX + cardW > winW - 12.f) posX = static_cast<float>(mousePos.x) - cardW - 16.f;
    if (posY + cardH > winH - 12.f) posY = winH - cardH - 12.f;
    if (posX < 12.f) posX = 12.f;
    if (posY < 12.f) posY = 12.f;

    // Фон карточки
    sf::RectangleShape bg({ cardW, cardH });
    bg.setPosition({ posX, posY });
    bg.setFillColor(sf::Color(58, 42, 30, 252));
    bg.setOutlineColor(sf::Color(225, 180, 90));
    bg.setOutlineThickness(2.5f);
    window.draw(bg);

    // Внутренняя декоративная рамка
    sf::RectangleShape innerBorder({ cardW - 8.f, cardH - 8.f });
    innerBorder.setPosition({ posX + 4.f, posY + 4.f });
    innerBorder.setFillColor(sf::Color::Transparent);
    innerBorder.setOutlineColor(sf::Color(150, 112, 68, 160));
    innerBorder.setOutlineThickness(1.f);
    window.draw(innerBorder);

    // Иконка предмета (с учетом качества)
    drawItemIcon(window, posX + 12.f, posY + 12.f, Item{ data.id, 1, quality });

    // Название предмета
    sf::Text nameTxt(font);
    std::string titleStr = data.name + getQualityTag(quality);
    if (data.id == "watering_can")
    {
        titleStr += " (" + std::to_string(displayWaterLevel) + "/" + std::to_string(displayMaxWater) + ")";
    }
    nameTxt.setString(toUtf8(titleStr));
    nameTxt.setCharacterSize(16);
    nameTxt.setFillColor(quality == ItemQuality::Gold ? sf::Color(255, 225, 85) :
                         (quality == ItemQuality::Silver ? sf::Color(215, 232, 250) : sf::Color(255, 230, 130)));
    nameTxt.setPosition({ posX + 62.f, posY + 10.f });
    window.draw(nameTxt);

    // Категория, стак и цена продажи (с учетом бонуса качества)
    sf::Text catTxt(font);
    std::string catStr = data.category.empty() ? "Предмет" : data.category;
    std::string infoStr = "[" + catStr + "] • Стак: до " + std::to_string(data.maxStack);
    int actualPrice = applyQualityPrice(data.sellPrice, quality);
    if (actualPrice > 0)
    {
        infoStr += " • Продажа: " + std::to_string(actualPrice) + " G";
    }
    else if (data.id == "watering_can")
    {
        infoStr += " • Вода: " + std::to_string(displayWaterLevel) + "/" + std::to_string(displayMaxWater);
    }
    catTxt.setString(toUtf8(infoStr));
    catTxt.setCharacterSize(11);
    catTxt.setFillColor(actualPrice > 0 ? sf::Color(255, 225, 120) : sf::Color(140, 200, 240));
    catTxt.setPosition({ posX + 62.f, posY + 32.f });
    window.draw(catTxt);

    // Золотой разделитель
    sf::RectangleShape sep({ cardW - 24.f, 1.5f });
    sep.setPosition({ posX + 12.f, posY + 54.f });
    sep.setFillColor(sf::Color(160, 130, 70, 200));
    window.draw(sep);

    // Описание с переносом строк
    std::string desc = data.description.empty() ? "Обычный предмет долины." : data.description;
    std::string wrapped;
    std::string line;
    for (char c : desc)
    {
        if (c == '\n') { wrapped += line + "\n"; line.clear(); continue; }
        line += c;
        if (line.size() > 38 && c == ' ')
        {
            wrapped += line + "\n";
            line.clear();
        }
    }
    wrapped += line;

    sf::Text descTxt(font);
    descTxt.setString(toUtf8(wrapped));
    descTxt.setCharacterSize(12);
    descTxt.setFillColor(sf::Color(220, 225, 235));
    descTxt.setPosition({ posX + 12.f, posY + 62.f });
    window.draw(descTxt);

    // Эффект / действие
    if (!data.effects.empty())
    {
        sf::RectangleShape effBg({ cardW - 24.f, 26.f });
        effBg.setPosition({ posX + 12.f, posY + cardH - 34.f });
        effBg.setFillColor(sf::Color(30, 42, 35, 220));
        effBg.setOutlineColor(sf::Color(70, 120, 80));
        effBg.setOutlineThickness(1.f);
        window.draw(effBg);

        sf::Text effTxt(font);
        effTxt.setString(toUtf8(data.effects));
        effTxt.setCharacterSize(11);
        effTxt.setFillColor(sf::Color(140, 255, 160));
        effTxt.setPosition({ posX + 18.f, posY + cardH - 30.f });
        window.draw(effTxt);
    }
}

// ============================================
// ПРЕДМЕТ В РУКАХ ИГРОКА
// ============================================
void UI::drawHeldItem(sf::RenderWindow& window, const Player& player, const Item& item)
{
    if (player.isActing || item.isEmpty()) return;

    auto it = itemIcons.find(item.id);
    if (it == itemIcons.end()) return;

    sf::Sprite sprite(it->second);

    sf::Vector2f pos = player.shape.getPosition();
    float cx = pos.x + Player::SIZE / 2.f;
    float cy = pos.y + Player::SIZE / 2.f;

    // Покачивание при ходьбе
    float bob = player.isMoving ? std::sin(player.animTimer * 2.f) * 1.5f : 0.f;

    // Масштаб: компактные ~18x18 в руке персонажа сбоку
    float baseScale = 18.f / 32.f;
    sprite.setOrigin({ 16.f, 16.f });

    float ix = cx;
    float iy = cy;
    float scaleX = baseScale;
    float scaleY = baseScale;
    float rot = 0.f;

    if (player.dirY > 0)
    {
        // Взгляд вниз: инструмент сбоку в правой руке, не перекрывает лицо и грудь
        ix = cx + 11.f;
        iy = cy + 4.f + bob;
        rot = 16.f;
    }
    else if (player.dirY < 0)
    {
        // Взгляд вверх: персонаж со спины, инструмент чуть сбоку в руке
        ix = cx + 11.f;
        iy = cy - 4.f + bob;
        rot = -14.f;
    }
    else if (player.dirX > 0)
    {
        // Взгляд вправо: предмет вынесен вперед в руке
        ix = cx + 12.f;
        iy = cy + 3.f + bob;
        rot = 12.f;
    }
    else if (player.dirX < 0)
    {
        // Взгляд влево: предмет развернут влево
        ix = cx - 12.f;
        iy = cy + 3.f + bob;
        scaleX = -baseScale;
        rot = -12.f;
    }

    sprite.setScale({ scaleX, scaleY });
    sprite.setRotation(sf::degrees(rot));
    sprite.setPosition({ ix, iy });

    window.draw(sprite);
}

// ============================================
// ШКАЛА ЭНЕРГИИ (СТАМИНА)
// ============================================
void UI::drawEnergyBar(sf::RenderWindow& window, float currentEnergy, float maxEnergy)
{
    float barW = 18.f;
    float barH = 140.f;
    float barX = static_cast<float>(window.getView().getSize().x) - 40.f;
    float barY = static_cast<float>(window.getView().getSize().y) - barH - 25.f;

    // Рамка фона
    sf::RectangleShape bg({ barW, barH });
    bg.setPosition({ barX, barY });
    bg.setFillColor(sf::Color(25, 25, 30, 220));
    bg.setOutlineColor(sf::Color(160, 130, 80));
    bg.setOutlineThickness(2.f);
    window.draw(bg);

    // Заполнение снизу вверх
    float pct = std::clamp(currentEnergy / maxEnergy, 0.f, 1.f);
    float fillH = (barH - 4.f) * pct;

    if (fillH > 0.f)
    {
        sf::RectangleShape fill({ barW - 4.f, fillH });
        fill.setPosition({ barX + 2.f, barY + barH - 2.f - fillH });

        if (pct > 0.5f) fill.setFillColor(sf::Color(80, 210, 80));
        else if (pct > 0.2f) fill.setFillColor(sf::Color(230, 200, 50));
        else fill.setFillColor(sf::Color(220, 60, 50));

        window.draw(fill);
    }

    // Числовой счётчик энергии как в Stardew Valley (всегда виден над шкалой)
    std::string countStr = std::to_string(static_cast<int>(currentEnergy));
    sf::Text countText(font);
    countText.setString(countStr);
    countText.setCharacterSize(14);
    sf::FloatRect cb = countText.getLocalBounds();
    countText.setOrigin({ cb.position.x + cb.size.x / 2.f, cb.position.y + cb.size.y });
    float cx = barX + barW / 2.f;
    float cy = barY - 6.f;

    // Тонкая тень для читаемости
    countText.setFillColor(sf::Color(0, 0, 0, 220));
    countText.setPosition({ cx + 1.f, cy + 1.f });
    window.draw(countText);

    // Цвет счетчика: белый / золотистый / красный при истощении
    if (pct > 0.5f) countText.setFillColor(sf::Color(245, 245, 245));
    else if (pct > 0.2f) countText.setFillColor(sf::Color(255, 220, 90));
    else countText.setFillColor(sf::Color(255, 90, 80));
    countText.setPosition({ cx, cy });
    window.draw(countText);

    // Иконка "E" внизу под шкалой
    sf::Text eText(font);
    eText.setString("E");
    eText.setCharacterSize(14);
    eText.setFillColor(sf::Color(255, 230, 140));
    eText.setPosition({ barX + 3.f, barY + barH + 3.f });
    window.draw(eText);

    // Проверка ховера для подробного тултипа (по всей высоте шкалы и счетчика)
    sf::Vector2i mpos = getMousePos(window);
    float mx = static_cast<float>(mpos.x);
    float my = static_cast<float>(mpos.y);
    if (mx >= barX - 10.f && mx <= barX + barW + 10.f && my >= barY - 25.f && my <= barY + barH + 20.f)
    {
        hoveredItemName = "Энергия: " + std::to_string(static_cast<int>(currentEnergy)) + " / " + std::to_string(static_cast<int>(maxEnergy));
    }
}

// ============================================
// МЕНЮ АЛХИМИИ И ЗЕЛЬЕВАРЕНИЯ
// ============================================
void UI::drawAlchemy(sf::RenderWindow& window, const Inventory& inv, const ItemDatabase& itemDB)
{
    float panelX = 175.f;
    float panelY = 110.f;
    float panelW = 450.f;
    float panelH = 340.f;

    // Фон окна
    sf::RectangleShape panel({ panelW, panelH });
    panel.setPosition({ panelX, panelY });
    panel.setFillColor(sf::Color(22, 24, 30, 245));
    panel.setOutlineColor(sf::Color(180, 140, 70));
    panel.setOutlineThickness(2.5f);
    window.draw(panel);

    // Заголовок
    sf::Text title(font);
    title.setString(toUtf8("Котел алхимика (Зельеварение)"));
    title.setCharacterSize(18);
    title.setFillColor(sf::Color(255, 220, 120));
    title.setPosition({ panelX + 20.f, panelY + 15.f });
    window.draw(title);

    sf::Text sub(font);
    sub.setString(toUtf8("Кликните по рецепту, чтобы сварить зелье [C - закрыть]"));
    sub.setCharacterSize(13);
    sub.setFillColor(sf::Color(170, 175, 190));
    sub.setPosition({ panelX + 20.f, panelY + 42.f });
    window.draw(sub);

    // Список рецептов
    struct Recipe {
        std::string resultId;
        std::string name;
        std::string desc;
        std::string costText;
        bool canCraft;
    };

    bool hasEnergy = (inv.countItem("berry") >= 1 && inv.countItem("fiber") >= 1);
    bool hasSpeed  = (inv.countItem("berry") >= 1 && inv.countItem("seeds") >= 2);
    bool hasGrowth = (inv.countItem("fiber") >= 2 && inv.countItem("seeds") >= 1);

    std::vector<Recipe> recipes = {
        { "energy_potion", "Зелье энергии", "+50 энергии на ПКМ", "1 Ягода + 1 Волокно", hasEnergy },
        { "speed_potion", "Зелье скорости", "+40% скорости на 30 сек", "1 Ягода + 2 Семени", hasSpeed },
        { "growth_potion", "Эликсир роста", "Ускоряет соседние грядки", "2 Волокна + 1 Семя", hasGrowth }
    };

    sf::Vector2i mpos = getMousePos(window);
    float mx = static_cast<float>(mpos.x);
    float my = static_cast<float>(mpos.y);

    for (size_t i = 0; i < recipes.size(); i++)
    {
        float rowY = panelY + 75.f + i * 80.f;
        float rowX = panelX + 15.f;
        float rowW = panelW - 30.f;
        float rowH = 70.f;

        bool hovered = isInside(mx, my, rowX, rowY, rowW);
        if (hovered)
        {
            hoveredItemName = recipes[i].canCraft ? "Нажмите для создания зелья" : "Недостаточно ингредиентов";
        }

        sf::RectangleShape rowBg({ rowW, rowH });
        rowBg.setPosition({ rowX, rowY });
        if (recipes[i].canCraft)
        {
            rowBg.setFillColor(hovered ? sf::Color(45, 52, 45, 230) : sf::Color(32, 38, 35, 200));
            rowBg.setOutlineColor(hovered ? sf::Color(120, 220, 120) : sf::Color(80, 140, 80));
        }
        else
        {
            rowBg.setFillColor(sf::Color(28, 28, 34, 180));
            rowBg.setOutlineColor(sf::Color(65, 65, 75));
        }
        rowBg.setOutlineThickness(1.5f);
        window.draw(rowBg);

        // Иконка зелья
        drawItemIcon(window, rowX + 10.f - 9.f, rowY + 12.f - 9.f, Item{ recipes[i].resultId, 1 });

        // Название зелья
        sf::Text rName(font);
        rName.setString(toUtf8(recipes[i].name));
        rName.setCharacterSize(16);
        rName.setFillColor(recipes[i].canCraft ? sf::Color(240, 240, 240) : sf::Color(150, 150, 150));
        rName.setPosition({ rowX + 55.f, rowY + 12.f });
        window.draw(rName);

        // Описание эффекта
        sf::Text rDesc(font);
        rDesc.setString(toUtf8(recipes[i].desc));
        rDesc.setCharacterSize(12);
        rDesc.setFillColor(recipes[i].canCraft ? sf::Color(180, 215, 180) : sf::Color(130, 130, 130));
        rDesc.setPosition({ rowX + 55.f, rowY + 36.f });
        window.draw(rDesc);

        // Стоимость
        sf::Text rCost(font);
        rCost.setString(toUtf8(recipes[i].costText));
        rCost.setCharacterSize(13);
        rCost.setFillColor(recipes[i].canCraft ? sf::Color(255, 220, 130) : sf::Color(180, 90, 90));
        sf::FloatRect cb = rCost.getLocalBounds();
        rCost.setPosition({ rowX + rowW - cb.size.x - 20.f, rowY + 24.f });
        window.draw(rCost);
    }
}

// ============================================
// ВСПОМОГАТЕЛЬНЫЕ ПРЯМОУГОЛЬНИКИ КРАФТА
// ============================================
sf::FloatRect UI::getCraftingRecipeRect(int index)
{
    float startX = INV_X + 26.f;
    float startY = INV_Y + 56.f;
    float colW = 352.f;
    float rowH = 92.f;
    float gapY = 20.f;
    float gapX = 24.f;

    int col = (index >= 3) ? 1 : 0;
    int row = (index >= 3) ? (index - 3) : index;

    float x = startX + col * (colW + gapX);
    float y = startY + row * (rowH + gapY);
    return sf::FloatRect({ x, y }, { colW, rowH });
}

// ============================================
// ВКЛАДКА КРАФТА В ИНВЕНТАРЕ
// ============================================
void UI::drawCraftingTab(sf::RenderWindow& window, const Inventory& inv, const ItemDatabase& itemDB)
{
    struct CraftItem {
        std::string resultId;
        std::string name;
        std::string costText;
        bool canCraft;
    };

    bool canChest = (inv.countItem("wood") >= 20);
    bool canTable = (inv.countItem("wood") >= 15 && inv.countItem("stone") >= 10);
    bool canBed = (inv.countItem("wood") >= 25 && inv.countItem("fiber") >= 10);
    bool canFlask = (inv.countItem("stone") >= 1);
    bool canSeeds = (inv.countItem("berry") >= 1);

    std::vector<CraftItem> list = {
        { "chest", "Сундук (хранилище)", "20 Дерева", canChest },
        { "alchemist_table", "Стол алхимика (ступка)", "15 Дерева + 10 Камня", canTable },
        { "bed", "Уютная кровать", "25 Дерева + 10 Волокна", canBed },
        { "empty_flask", "Пустой стекл. флакон", "1 Камень", canFlask },
        { "seeds", "Пакетик семян (2 шт.)", "1 Ягода", canSeeds }
    };

    sf::Vector2i mpos = getMousePos(window);
    float mx = static_cast<float>(mpos.x);
    float my = static_cast<float>(mpos.y);

    sf::Text hdr(font);
    hdr.setString(toUtf8("Мастерская ремесленника"));
    hdr.setCharacterSize(19);
    hdr.setStyle(sf::Text::Bold);
    hdr.setFillColor(sf::Color(255, 228, 145));
    hdr.setPosition({ INV_X + 26.f, INV_Y + 18.f });
    window.draw(hdr);

    for (size_t i = 0; i < list.size(); i++)
    {
        sf::FloatRect r = getCraftingRecipeRect(static_cast<int>(i));
        bool hovered = r.contains({ mx, my });

        if (hovered)
        {
            hoveredItemName = list[i].canCraft ? "Кликните для создания" : "Недостаточно материалов";
        }

        sf::RectangleShape box({ r.size.x, r.size.y });
        box.setPosition(r.position);
        if (list[i].canCraft)
        {
            box.setFillColor(hovered ? sf::Color(72, 92, 52, 240) : sf::Color(58, 72, 42, 225));
            box.setOutlineColor(hovered ? sf::Color(150, 245, 130) : sf::Color(105, 185, 95));
        }
        else
        {
            box.setFillColor(sf::Color(80, 58, 42, 220));
            box.setOutlineColor(sf::Color(140, 106, 70));
        }
        box.setOutlineThickness(1.8f);
        window.draw(box);

        drawItemIcon(window, r.position.x + 14.f, r.position.y + 14.f, Item{ list[i].resultId, 1 }, INV_SLOT_SIZE);

        sf::Text nameTxt(font);
        nameTxt.setString(toUtf8(list[i].name));
        nameTxt.setCharacterSize(16);
        nameTxt.setStyle(sf::Text::Bold);
        nameTxt.setFillColor(list[i].canCraft ? sf::Color(250, 245, 225) : sf::Color(200, 182, 160));
        nameTxt.setPosition({ r.position.x + 88.f, r.position.y + 16.f });
        window.draw(nameTxt);

        sf::Text costTxt(font);
        costTxt.setString(toUtf8("Нужно: " + list[i].costText));
        costTxt.setCharacterSize(14);
        costTxt.setFillColor(list[i].canCraft ? sf::Color(255, 225, 120) : sf::Color(235, 130, 115));
        costTxt.setPosition({ r.position.x + 88.f, r.position.y + 46.f });
        window.draw(costTxt);
    }
}

// ============================================
// ВКЛАДКА ДНЕВНИКА В ИНВЕНТАРЕ (КРУПНЫЙ И ЖИВОЙ)
// ============================================
void UI::drawJournalTab(sf::RenderWindow& window, int selectedCategory, const AlchemySystem* alchemy, const std::vector<QuestRecord>* dailyQuests, const Inventory* inv, int journalPage)
{
    float startX = INV_X + 20.f;
    float startY = INV_Y + 18.f;
    float pageW = 556.f;
    float pageH = 414.f;

    sf::Vector2i mpos = getMousePos(window);
    float mx = static_cast<float>(mpos.x);
    float my = static_cast<float>(mpos.y);

    // 1. Вкладки категорий СПРАВА (закладки книги)
    const char* categoryNames[] = { "Задания", "Зелья", "Растения", "Ремесло" };
    const sf::Color catAccents[] = {
        sf::Color(255, 215, 95),
        sf::Color(200, 145, 255),
        sf::Color(125, 230, 140),
        sf::Color(245, 180, 105)
    };

    for (int c = 0; c < 4; c++)
    {
        sf::FloatRect cr = getJournalCategoryRect(c);
        bool isSel = (selectedCategory == c);
        bool hovered = cr.contains({ mx, my });

        sf::RectangleShape catTab(cr.size);
        catTab.setPosition(cr.position);
        if (isSel)
        {
            catTab.setFillColor(sf::Color(92, 65, 44, 255));
            catTab.setOutlineColor(catAccents[c]);
            catTab.setOutlineThickness(2.2f);
        }
        else
        {
            catTab.setFillColor(hovered ? sf::Color(78, 56, 39) : sf::Color(54, 39, 28, 230));
            catTab.setOutlineColor(sf::Color(145, 110, 72));
            catTab.setOutlineThickness(1.5f);
        }
        window.draw(catTab);

        sf::RectangleShape mark({ 6.f, cr.size.y - 8.f });
        mark.setPosition({ cr.position.x + 5.f, cr.position.y + 4.f });
        mark.setFillColor(catAccents[c]);
        window.draw(mark);

        sf::Text catTxt(font);
        catTxt.setString(toUtf8(categoryNames[c]));
        catTxt.setCharacterSize(15);
        catTxt.setStyle(isSel ? sf::Text::Bold : sf::Text::Regular);
        catTxt.setFillColor(isSel ? sf::Color(255, 238, 175) : sf::Color(220, 200, 175));
        sf::FloatRect cb = catTxt.getLocalBounds();
        catTxt.setPosition({ cr.position.x + (cr.size.x - cb.size.x) / 2.f + 3.f, cr.position.y + 11.f });
        window.draw(catTxt);
    }

    // 2. Страница СЛЕВА (тёплая пергаментная панель)
    sf::RectangleShape pageBg({ pageW, pageH });
    pageBg.setPosition({ startX, startY });
    pageBg.setFillColor(sf::Color(52, 37, 26, 245));
    pageBg.setOutlineColor(sf::Color(180, 140, 82));
    pageBg.setOutlineThickness(1.8f);
    window.draw(pageBg);

    sf::Text header(font);
    header.setCharacterSize(18);
    header.setStyle(sf::Text::Bold);
    header.setFillColor(sf::Color(255, 226, 130));
    header.setPosition({ startX + 16.f, startY + 12.f });

    if (selectedCategory == 0) // Задания
    {
        header.setString(toUtf8("Ежедневные заказы жителей"));
        window.draw(header);

        if (dailyQuests != nullptr && !dailyQuests->empty())
        {
            float rowY = startY + 46.f;
            for (size_t i = 0; i < dailyQuests->size() && i < 3; i++)
            {
                const auto& q = (*dailyQuests)[i];
                sf::RectangleShape rowBox({ pageW - 28.f, 108.f });
                rowBox.setPosition({ startX + 14.f, rowY });
                rowBox.setFillColor(q.isCompleted ? sf::Color(48, 72, 46, 235) : sf::Color(76, 56, 40, 230));
                rowBox.setOutlineColor(q.isCompleted ? sf::Color(115, 210, 125) : sf::Color(165, 126, 78));
                rowBox.setOutlineThickness(1.5f);
                window.draw(rowBox);

                drawItemIcon(window, startX + 20.f, rowY + 20.f, Item{ q.targetItemId, q.targetCount }, INV_SLOT_SIZE);

                sf::Text qTitle(font);
                qTitle.setString(toUtf8(q.clientName + " • " + q.title));
                qTitle.setCharacterSize(15);
                qTitle.setStyle(sf::Text::Bold);
                qTitle.setFillColor(sf::Color(255, 230, 135));
                qTitle.setPosition({ startX + 94.f, rowY + 10.f });
                window.draw(qTitle);

                sf::Text qDesc(font);
                qDesc.setString(toUtf8(q.description));
                qDesc.setCharacterSize(13);
                qDesc.setFillColor(sf::Color(238, 226, 205));
                qDesc.setPosition({ startX + 94.f, rowY + 34.f });
                window.draw(qDesc);

                int hasCount = inv ? inv->countItem(q.targetItemId) : 0;
                float pct = q.isCompleted ? 1.f : std::clamp(static_cast<float>(hasCount) / static_cast<float>(std::max(1, q.targetCount)), 0.f, 1.f);

                sf::RectangleShape pBg({ pageW - 140.f, 10.f });
                pBg.setPosition({ startX + 94.f, rowY + 58.f });
                pBg.setFillColor(sf::Color(34, 24, 18));
                pBg.setOutlineColor(sf::Color(125, 95, 62));
                pBg.setOutlineThickness(1.f);
                window.draw(pBg);

                if (pct > 0.f)
                {
                    sf::RectangleShape pFill({ (pageW - 142.f) * pct, 8.f });
                    pFill.setPosition({ startX + 95.f, rowY + 59.f });
                    pFill.setFillColor(q.isCompleted ? sf::Color(110, 220, 125) : sf::Color(240, 195, 75));
                    window.draw(pFill);
                }

                sf::Text qStatus(font);
                if (q.isCompleted)
                {
                    qStatus.setString(toUtf8("Сдано! Награда " + std::to_string(q.rewardGold) + "G получена"));
                    qStatus.setFillColor(sf::Color(145, 245, 155));
                }
                else if (hasCount >= q.targetCount)
                {
                    qStatus.setString(toUtf8("Готово (" + std::to_string(hasCount) + "/" + std::to_string(q.targetCount) + ") — сдайте на доске за +" + std::to_string(q.rewardGold) + "G!"));
                    qStatus.setFillColor(sf::Color(255, 232, 95));
                }
                else
                {
                    qStatus.setString(toUtf8("Собрано: " + std::to_string(hasCount) + "/" + std::to_string(q.targetCount) + "  •  Награда: " + std::to_string(q.rewardGold) + "G"));
                    qStatus.setFillColor(sf::Color(215, 198, 175));
                }
                qStatus.setCharacterSize(13);
                qStatus.setPosition({ startX + 94.f, rowY + 76.f });
                window.draw(qStatus);

                rowY += 116.f;
            }
        }
        else
        {
            sf::Text noQ(font);
            noQ.setString(toUtf8("На сегодня поручений пока нет.\nЗагляните к доске заказов завтра утром!"));
            noQ.setCharacterSize(15);
            noQ.setFillColor(sf::Color(215, 200, 180));
            noQ.setPosition({ startX + 24.f, startY + 80.f });
            window.draw(noQ);
        }
    }
    else if (selectedCategory == 1) // Зелья
    {
        int discovered = 0;
        if (alchemy)
        {
            for (const auto& r : alchemy->getRecipes())
            {
                if (r.discovered) discovered++;
            }
        }
        int totalRec = alchemy ? static_cast<int>(alchemy->getRecipes().size()) : 0;
        header.setString(toUtf8("Книга рецептов (" + std::to_string(discovered) + " / " + std::to_string(totalRec) + ")"));
        window.draw(header);

        if (alchemy != nullptr)
        {
            const auto& rlist = alchemy->getRecipes();
            int totalPages = std::max(1, (totalRec + 2) / 3);
            int curPage = std::clamp(journalPage, 0, totalPages - 1);
            size_t startIdx = static_cast<size_t>(curPage * 3);

            float rowY = startY + 46.f;
            for (size_t i = startIdx; i < rlist.size() && i < startIdx + 3; i++)
            {
                const auto& r = rlist[i];
                sf::RectangleShape rowBox({ pageW - 28.f, 102.f });
                rowBox.setPosition({ startX + 14.f, rowY });
                rowBox.setFillColor(r.discovered ? sf::Color(64, 46, 78, 230) : sf::Color(46, 35, 30, 215));
                rowBox.setOutlineColor(r.discovered ? sf::Color(175, 130, 235) : sf::Color(125, 96, 68));
                rowBox.setOutlineThickness(1.4f);
                window.draw(rowBox);

                if (r.discovered)
                {
                    drawItemIcon(window, startX + 20.f, rowY + 19.f, Item{ r.resultId, 1 }, INV_SLOT_SIZE);

                    sf::Text rName(font);
                    rName.setString(toUtf8(r.name));
                    rName.setCharacterSize(15);
                    rName.setStyle(sf::Text::Bold);
                    rName.setFillColor(sf::Color(255, 228, 135));
                    rName.setPosition({ startX + 94.f, rowY + 8.f });
                    window.draw(rName);

                    sf::Text rForm(font);
                    rForm.setString(toUtf8("Вода + " + r.formulaText));
                    rForm.setCharacterSize(13);
                    rForm.setFillColor(sf::Color(175, 225, 255));
                    rForm.setPosition({ startX + 94.f, rowY + 32.f });
                    window.draw(rForm);

                    sf::Text rEff(font);
                    rEff.setString(toUtf8(wrapString(font, r.effectText, 12, pageW - 122.f)));
                    rEff.setCharacterSize(12);
                    rEff.setFillColor(sf::Color(165, 245, 175));
                    rEff.setPosition({ startX + 94.f, rowY + 55.f });
                    window.draw(rEff);
                }
                else
                {
                    drawItemIcon(window, startX + 20.f, rowY + 19.f, Item{ "empty_flask", 1 }, INV_SLOT_SIZE);

                    sf::Text rName(font);
                    rName.setString(toUtf8("??? Неизученный рецепт"));
                    rName.setCharacterSize(15);
                    rName.setStyle(sf::Text::Bold);
                    rName.setFillColor(sf::Color(190, 170, 155));
                    rName.setPosition({ startX + 94.f, rowY + 20.f });
                    window.draw(rName);

                    sf::Text rHint(font);
                    rHint.setString(toUtf8("Смешайте воду с травами или порошками в котле [R]!"));
                    rHint.setCharacterSize(13);
                    rHint.setFillColor(sf::Color(165, 148, 132));
                    rHint.setPosition({ startX + 94.f, rowY + 48.f });
                    window.draw(rHint);
                }

                rowY += 107.f;
            }

            // Перелистывание страниц
            sf::FloatRect prevR = getJournalPrevPageRect();
            sf::FloatRect nextR = getJournalNextPageRect();
            bool hPrev = prevR.contains({ mx, my });
            bool hNext = nextR.contains({ mx, my });

            sf::RectangleShape prevB(prevR.size);
            prevB.setPosition(prevR.position);
            prevB.setFillColor((curPage > 0 && hPrev) ? sf::Color(112, 82, 56) : sf::Color(72, 52, 36));
            prevB.setOutlineColor(sf::Color(215, 175, 95));
            prevB.setOutlineThickness(1.4f);
            window.draw(prevB);

            sf::Text pTxt(font);
            pTxt.setString("<");
            pTxt.setCharacterSize(16);
            pTxt.setFillColor(sf::Color(255, 235, 180));
            pTxt.setPosition({ prevR.position.x + 15.f, prevR.position.y + 4.f });
            window.draw(pTxt);

            sf::Text pgNum(font);
            pgNum.setString(toUtf8("Стр. " + std::to_string(curPage + 1) + " / " + std::to_string(totalPages)));
            pgNum.setCharacterSize(14);
            pgNum.setFillColor(sf::Color(245, 225, 165));
            pgNum.setPosition({ prevR.position.x + 62.f, prevR.position.y + 5.f });
            window.draw(pgNum);

            sf::RectangleShape nextB(nextR.size);
            nextB.setPosition(nextR.position);
            nextB.setFillColor((curPage < totalPages - 1 && hNext) ? sf::Color(112, 82, 56) : sf::Color(72, 52, 36));
            nextB.setOutlineColor(sf::Color(215, 175, 95));
            nextB.setOutlineThickness(1.4f);
            window.draw(nextB);

            sf::Text nTxt(font);
            nTxt.setString(">");
            nTxt.setCharacterSize(16);
            nTxt.setFillColor(sf::Color(255, 235, 180));
            nTxt.setPosition({ nextR.position.x + 15.f, nextR.position.y + 4.f });
            window.draw(nTxt);
        }
    }
    else if (selectedCategory == 2) // Растения и природа
    {
        header.setString(toUtf8("Атлас культур, деревьев и полива"));
        window.draw(header);

        struct PlantCard { std::string icon; std::string title; std::string text; sf::Color accent; };
        const PlantCard pCards[4] = {
            { "berry", "Лесная ягода", "Растёт 3 дня на политой грядке. Восстанавливает +15 энергии и перетирается в ягодный порошок.", sf::Color(245, 125, 145) },
            { "chamomile", "Аптечная ромашка", "Созревает 4 дня. Основа целебных отваров, защищает от ночного обморока. Часто возвращает семечко.", sf::Color(145, 235, 145) },
            { "acorn", "Дубы и жёлуди", "Посадите жёлудь на свободную землю — со временем вырастет взрослый дуб (даёт 4 бревна и жёлуди).", sf::Color(225, 180, 105) },
            { "watering_can", "Лейка, пруд и качество", "В лейке 12 порций воды — пополняйте у пруда [E]! Навык Травничества открывает Серебряный и Золотой урожай.", sf::Color(125, 210, 255) }
        };

        float ry = startY + 46.f;
        for (int i = 0; i < 4; ++i)
        {
            sf::RectangleShape card({ pageW - 28.f, 82.f });
            card.setPosition({ startX + 14.f, ry });
            card.setFillColor(sf::Color(74, 54, 38, 230));
            card.setOutlineColor(sf::Color(150, 114, 74));
            card.setOutlineThickness(1.3f);
            window.draw(card);

            drawItemIcon(window, startX + 20.f, ry + 9.f, Item{ pCards[i].icon, 1 }, INV_SLOT_SIZE);

            sf::Text tTitle(font);
            tTitle.setString(toUtf8(pCards[i].title));
            tTitle.setCharacterSize(14);
            tTitle.setStyle(sf::Text::Bold);
            tTitle.setFillColor(pCards[i].accent);
            tTitle.setPosition({ startX + 94.f, ry + 8.f });
            window.draw(tTitle);

            sf::Text tBody(font);
            tBody.setString(toUtf8(wrapString(font, pCards[i].text, 12, pageW - 126.f)));
            tBody.setCharacterSize(12);
            tBody.setFillColor(sf::Color(236, 226, 208));
            tBody.setPosition({ startX + 94.f, ry + 30.f });
            window.draw(tBody);

            ry += 90.f;
        }
    }
    else // Ремесло и советы
    {
        header.setString(toUtf8("Справочник мастера и советы"));
        window.draw(header);

        struct CraftGuide { std::string icon; std::string title; std::string text; sf::Color accent; };
        const CraftGuide gCards[4] = {
            { "cauldron", "Котёл и ступка алхимика", "Мелите травы в ступке (1 порошок = 2 сырья) для мощных эликсиров. Качество трав повышает силу и цену зелья.", sf::Color(200, 145, 255) },
            { "chest", "Сундуки, ящик сбыта и перенос", "Двойной клик быстро переносит вещи между сундуком, рюкзаком и хотбаром. Ночью товары из ящика сбыта продаются.", sf::Color(255, 215, 105) },
            { "bed", "Сон, комендантский час и дом", "Ложитесь спать [E] до 02:00! Иначе утром останется 50% сил (или 100%, если выпили ромашковый отвар).", sf::Color(150, 225, 255) },
            { "pickaxe", "Перестановка и осмотр", "Удерживайте ПКМ на предмете, чтобы узнать цену и эффекты. Мебель переносится 3 ударами кирки или топора.", sf::Color(165, 235, 165) }
        };

        float ry = startY + 46.f;
        for (int i = 0; i < 4; ++i)
        {
            sf::RectangleShape card({ pageW - 28.f, 82.f });
            card.setPosition({ startX + 14.f, ry });
            card.setFillColor(sf::Color(74, 54, 38, 230));
            card.setOutlineColor(sf::Color(150, 114, 74));
            card.setOutlineThickness(1.3f);
            window.draw(card);

            drawItemIcon(window, startX + 20.f, ry + 9.f, Item{ gCards[i].icon, 1 }, INV_SLOT_SIZE);

            sf::Text tTitle(font);
            tTitle.setString(toUtf8(gCards[i].title));
            tTitle.setCharacterSize(14);
            tTitle.setStyle(sf::Text::Bold);
            tTitle.setFillColor(gCards[i].accent);
            tTitle.setPosition({ startX + 94.f, ry + 8.f });
            window.draw(tTitle);

            sf::Text tBody(font);
            tBody.setString(toUtf8(wrapString(font, gCards[i].text, 12, pageW - 126.f)));
            tBody.setCharacterSize(12);
            tBody.setFillColor(sf::Color(236, 226, 208));
            tBody.setPosition({ startX + 94.f, ry + 30.f });
            window.draw(tBody);

            ry += 90.f;
        }
    }
}

// ============================================
// ИНТЕРАКТИВНАЯ АЛХИМИЧЕСКАЯ СТАНЦИЯ (КОТЕЛ)
// ============================================


// ============================================
// ДЕЛЕГИРОВАНИЕ В ВЫДЕЛЕННЫЕ UI МОДУЛИ
// ============================================

void UI::drawInteractiveCauldron(sf::RenderWindow& window,
    const Inventory& inv,
    const AlchemySystem& alchemy,
    const ItemDatabase& itemDB)
{
    AlchemyUI::drawInteractiveCauldron(window, font, *this, inv, alchemy, itemDB);
}

void UI::drawCauldronRecipeBook(sf::RenderWindow& window, float winX, float winY, const AlchemySystem& alchemy, const ItemDatabase& itemDB)
{
    AlchemyUI::drawCauldronRecipeBook(window, font, *this, winX, winY, alchemy, itemDB);
}

void UI::drawMortarStation(sf::RenderWindow& window,
    const Inventory& inv,
    const AlchemySystem& alchemy,
    const ItemDatabase& itemDB)
{
    AlchemyUI::drawMortarStation(window, font, *this, inv, alchemy, itemDB);
}

// Меню и модалки
sf::FloatRect UI::getMainMenuButtonRect(int index) { return MenuUI::getMainMenuButtonRect(index); }
sf::FloatRect UI::getPauseMenuButtonRect(int index) { return MenuUI::getPauseMenuButtonRect(index); }
sf::FloatRect UI::getAboutBackButtonRect() { return MenuUI::getAboutBackButtonRect(); }
sf::FloatRect UI::getControlsBackButtonRect() { return MenuUI::getControlsBackButtonRect(); }
sf::FloatRect UI::getSettingsBackButtonRect() { return MenuUI::getSettingsBackButtonRect(); }
sf::FloatRect UI::getSettingsSoundMinusRect() { return MenuUI::getSettingsSoundMinusRect(); }
sf::FloatRect UI::getSettingsSoundPlusRect() { return MenuUI::getSettingsSoundPlusRect(); }
sf::FloatRect UI::getSettingsMusicMinusRect() { return MenuUI::getSettingsMusicMinusRect(); }
sf::FloatRect UI::getSettingsMusicPlusRect() { return MenuUI::getSettingsMusicPlusRect(); }
sf::FloatRect UI::getSavesBackButtonRect() { return MenuUI::getSavesBackButtonRect(); }
sf::FloatRect UI::getSavesActionBtnRect(int slotIndex) { return MenuUI::getSavesActionBtnRect(slotIndex); }
sf::FloatRect UI::getSavesDeleteBtnRect(int slotIndex) { return MenuUI::getSavesDeleteBtnRect(slotIndex); }
sf::FloatRect UI::getSavesEmptyBtnRect(int slotIndex) { return MenuUI::getSavesEmptyBtnRect(slotIndex); }

void UI::drawMainMenu(sf::RenderWindow& window, float animTime, int hoveredButton, MenuModal modal, const GameSettings& settings, const std::vector<SaveSlotInfo>& saveSlots, bool isSaveMode, int pendingDeleteSlot, const std::vector<MenuParticle>& particles)
{
    MenuUI::drawMainMenu(window, font, animTime, hoveredButton, modal, settings, saveSlots, isSaveMode, pendingDeleteSlot, particles);
}

void UI::drawLoadingScreen(sf::RenderWindow& window, float progress, const std::string& stageText, const std::string& tipText, float animTime)
{
    MenuUI::drawLoadingScreen(window, font, progress, stageText, tipText, animTime);
}

void UI::drawPauseMenu(sf::RenderWindow& window, int hoveredButton, MenuModal modal, const GameSettings& settings, const std::vector<SaveSlotInfo>& saveSlots, bool isSaveMode, int pendingDeleteSlot)
{
    MenuUI::drawPauseMenu(window, font, hoveredButton, modal, settings, saveSlots, isSaveMode, pendingDeleteSlot);
}

void UI::drawSettingsModal(sf::RenderWindow& window, const GameSettings& settings, int hoveredButton)
{
    MenuUI::drawSettingsModal(window, font, settings, hoveredButton);
}

void UI::drawSavesModal(sf::RenderWindow& window, const std::vector<SaveSlotInfo>& saveSlots, bool isSaveMode, int pendingDeleteSlot)
{
    MenuUI::drawSavesModal(window, font, saveSlots, isSaveMode, pendingDeleteSlot);
}

void UI::drawAboutModal(sf::RenderWindow& window, int hoveredButton)
{
    MenuUI::drawAboutModal(window, font, hoveredButton);
}

void UI::drawControlsModal(sf::RenderWindow& window, int hoveredButton)
{
    MenuUI::drawControlsModal(window, font, hoveredButton);
}

// Отчёт о сне
sf::FloatRect UI::getSleepReportNextButtonRect() { return SleepReportUI::getNextButtonRect(); }
void UI::drawSleepReport(sf::RenderWindow& window, const SleepReport& report, float animTime, bool isNextHovered)
{
    SleepReportUI::draw(window, font, *this, report, animTime, isNextHovered);
}

// Доска объявлений и лавка
sf::FloatRect UI::getOrdersBoardTabRect(int tabIndex) { return OrdersBoardUI::getTabRect(tabIndex); }
sf::FloatRect UI::getOrdersBoardCloseButtonRect() { return OrdersBoardUI::getCloseButtonRect(); }
sf::FloatRect UI::getOrdersBoardQuestButtonRect(int questIndex) { return OrdersBoardUI::getQuestButtonRect(questIndex); }
sf::FloatRect UI::getOrdersBoardShopBuyButtonRect(int itemIndex) { return OrdersBoardUI::getShopBuyButtonRect(itemIndex); }

void UI::drawOrdersBoardModal(sf::RenderWindow& window, int activeTab, const std::vector<QuestRecord>& quests, const std::vector<ShopCatalogItem>& shopItems, const Inventory& inv, int playerGold, const ItemDatabase& itemDB, sf::Vector2f mousePos)
{
    OrdersBoardUI::draw(window, font, *this, activeTab, quests, shopItems, inv, playerGold, itemDB, mousePos);
}

// ============================================
// ВКЛАДКА «НАВЫКИ» (КРУПНЫМИ СТОЛБИКАМИ, v2.2.0)
// ============================================
void UI::drawSkillsTab(sf::RenderWindow& window, const SkillSystem* skills)
{
    float startX = INV_X + 24.f;
    float startY = INV_Y + 18.f;

    sf::Text hdr(font);
    hdr.setString(toUtf8("Навыки фермера и алхимика"));
    hdr.setCharacterSize(19);
    hdr.setStyle(sf::Text::Bold);
    hdr.setFillColor(sf::Color(255, 228, 145));
    hdr.setPosition({ startX + 2.f, startY });
    window.draw(hdr);

    if (!skills) return;

    struct SkillCol {
        SkillType type;
        std::string iconId;
        sf::Color accent;
        std::string b1;
        std::string b2;
        std::string b3;
        std::string nextHint;
    };

    int herbSilv = static_cast<int>(std::round(skills->getSilverCropChance() * 100.f));
    int herbGold = static_cast<int>(std::round(skills->getGoldCropChance() * 100.f));
    int herbSave = static_cast<int>(std::round(skills->getHerbalismEnergySaveChance() * 100.f));

    int forDrop = static_cast<int>(std::round(skills->getForagingBonusDropChance() * 100.f));
    int forSave = static_cast<int>(std::round(skills->getForagingEnergySaveChance() * 100.f));

    int alcDbl = static_cast<int>(std::round(skills->getDoubleBrewChance() * 100.f));
    int alcUpg = static_cast<int>(std::round(skills->getPotionUpgradeChance() * 100.f));

    const SkillCol cols[3] = {
        {
            SkillType::Herbalism,
            "chamomile",
            sf::Color(115, 225, 130),
            "Серебр. урожай: " + std::to_string(herbSilv) + "%",
            "Золотой урожай: " + std::to_string(herbGold) + "%",
            "Эконом. энергии: " + std::to_string(herbSave) + "%",
            "След. ур.: +1.5% сер., +1% зол., +2% экон."
        },
        {
            SkillType::Foraging,
            "axe",
            sf::Color(245, 185, 95),
            "Доп. ресурс: +" + std::to_string(forDrop) + "%",
            "Эконом. энергии: " + std::to_string(forSave) + "%",
            "Опыт: рубка и камень",
            "След. ур.: +2.5% дроп, +2% экон."
        },
        {
            SkillType::Alchemy,
            "berry_elixir",
            sf::Color(200, 145, 255),
            "Двойная варка: " + std::to_string(alcDbl) + "%",
            "Апгрейд зелья: " + std::to_string(alcUpg) + "%",
            "Опыт: ступка и котел",
            "След. ур.: +1.5% x2 варка, +2% апгр."
        }
    };

    float colW = 232.f;
    float colH = 374.f;
    float gap = 18.f;
    float cardY = INV_Y + 54.f;

    for (int i = 0; i < 3; ++i)
    {
        const auto& c = cols[i];
        float cx = startX + i * (colW + gap);
        int lvl = skills->getLevel(c.type);
        int xp = skills->getXp(c.type);
        int need = skills->getXpForNextLevel(lvl);

        sf::RectangleShape card({ colW, colH });
        card.setPosition({ cx, cardY });
        card.setFillColor(sf::Color(54, 39, 28, 240));
        card.setOutlineColor(sf::Color(165, 126, 78));
        card.setOutlineThickness(1.8f);
        window.draw(card);

        // Иконка навыка сверху по центру
        sf::RectangleShape iconBox({ 62.f, 62.f });
        iconBox.setPosition({ cx + (colW - 62.f) / 2.f, cardY + 18.f });
        iconBox.setFillColor(sf::Color(78, 56, 40));
        iconBox.setOutlineColor(c.accent);
        iconBox.setOutlineThickness(2.2f);
        window.draw(iconBox);

        auto it = itemIcons.find(c.iconId);
        if (it != itemIcons.end())
        {
            sf::Sprite sp(it->second);
            sp.setScale({ 1.45f, 1.45f });
            sp.setPosition({ cx + (colW - 46.f) / 2.f, cardY + 26.f });
            window.draw(sp);
        }

        // Название навыка по центру
        sf::Text sName(font);
        sName.setString(toUtf8(SkillSystem::getSkillName(c.type)));
        sName.setCharacterSize(17);
        sName.setStyle(sf::Text::Bold);
        sName.setFillColor(c.accent);
        sf::FloatRect nb = sName.getLocalBounds();
        sName.setPosition({ cx + (colW - nb.size.x) / 2.f - nb.position.x, cardY + 92.f });
        window.draw(sName);

        // Уровень
        sf::Text lvlTxt(font);
        lvlTxt.setString(toUtf8("Уровень " + std::to_string(lvl) + " / " + std::to_string(SkillSystem::MAX_LEVEL)));
        lvlTxt.setCharacterSize(15);
        lvlTxt.setFillColor(sf::Color(250, 242, 225));
        sf::FloatRect lb = lvlTxt.getLocalBounds();
        lvlTxt.setPosition({ cx + (colW - lb.size.x) / 2.f - lb.position.x, cardY + 120.f });
        window.draw(lvlTxt);

        // Полоска прогресса XP
        float barX = cx + 20.f;
        float barY = cardY + 152.f;
        float barW = colW - 40.f;
        float barH = 14.f;

        sf::RectangleShape barBg({ barW, barH });
        barBg.setPosition({ barX, barY });
        barBg.setFillColor(sf::Color(34, 24, 18));
        barBg.setOutlineColor(sf::Color(125, 95, 62));
        barBg.setOutlineThickness(1.2f);
        window.draw(barBg);

        float pct = (lvl >= SkillSystem::MAX_LEVEL || need <= 0) ? 1.f : std::clamp(static_cast<float>(xp) / static_cast<float>(need), 0.f, 1.f);
        if (pct > 0.f)
        {
            sf::RectangleShape barFill({ (barW - 2.f) * pct, barH - 2.f });
            barFill.setPosition({ barX + 1.f, barY + 1.f });
            barFill.setFillColor(c.accent);
            window.draw(barFill);
        }

        sf::Text xpTxt(font);
        std::string xpStr = (lvl >= SkillSystem::MAX_LEVEL)
            ? "МАКС. УРОВЕНЬ"
            : (std::to_string(xp) + " / " + std::to_string(need) + " XP");
        xpTxt.setString(toUtf8(xpStr));
        xpTxt.setCharacterSize(13);
        xpTxt.setFillColor(sf::Color(225, 210, 185));
        sf::FloatRect xb = xpTxt.getLocalBounds();
        xpTxt.setPosition({ cx + (colW - xb.size.x) / 2.f - xb.position.x, cardY + 174.f });
        window.draw(xpTxt);

        // Разделитель
        sf::RectangleShape sep({ colW - 32.f, 1.5f });
        sep.setPosition({ cx + 16.f, cardY + 206.f });
        sep.setFillColor(sf::Color(140, 106, 70));
        window.draw(sep);

        // Бонусы столбиком
        const std::string lines[3] = { c.b1, c.b2, c.b3 };
        for (int li = 0; li < 3; ++li)
        {
            sf::Text bTxt(font);
            bTxt.setString(toUtf8(lines[li]));
            bTxt.setCharacterSize(14);
            bTxt.setFillColor(li < 2 ? sf::Color(242, 234, 218) : sf::Color(195, 180, 158));
            bTxt.setPosition({ cx + 16.f, cardY + 220.f + li * 34.f });
            window.draw(bTxt);
        }

        // Подсказка цели на следующий уровень
        sf::RectangleShape goalBox({ colW - 24.f, 34.f });
        goalBox.setPosition({ cx + 12.f, cardY + colH - 46.f });
        goalBox.setFillColor(sf::Color(42, 30, 22));
        goalBox.setOutlineColor(sf::Color(125, 96, 62, 160));
        goalBox.setOutlineThickness(1.f);
        window.draw(goalBox);

        sf::Text nextTxt(font);
        nextTxt.setString(toUtf8(lvl >= SkillSystem::MAX_LEVEL ? "Все бонусы максимальны!" : c.nextHint));
        nextTxt.setCharacterSize(11);
        nextTxt.setFillColor(lvl >= SkillSystem::MAX_LEVEL ? sf::Color(255, 225, 95) : c.accent);
        sf::FloatRect nxb = nextTxt.getLocalBounds();
        nextTxt.setPosition({ cx + (colW - nxb.size.x) / 2.f - nxb.position.x, cardY + colH - 36.f });
        window.draw(nextTxt);
    }
}

// ============================================
// ВКЛАДКА «СТАТИСТИКА» (ПОДРОБНАЯ, КРУПНАЯ)
// ============================================
void UI::drawStatsTab(sf::RenderWindow& window, const SkillSystem* skills, int currentDay)
{
    float startX = INV_X + 24.f;
    float startY = INV_Y + 18.f;

    sf::Text hdr(font);
    hdr.setString(toUtf8("Подробная статистика фермы"));
    hdr.setCharacterSize(19);
    hdr.setStyle(sf::Text::Bold);
    hdr.setFillColor(sf::Color(255, 228, 145));
    hdr.setPosition({ startX + 2.f, startY });
    window.draw(hdr);

    if (!skills) return;

    struct StatCard {
        std::string title;
        std::string iconId;
        sf::Color accent;
        std::vector<std::pair<std::string, std::string>> rows;
    };

    const auto& st = skills->stats;
    const StatCard cards[3] = {
        {
            "Поле и Природа",
            "seeds",
            sf::Color(125, 230, 140),
            {
                { "Посажено семян:", std::to_string(st.cropsPlanted) },
                { "Урожая всего:", std::to_string(st.cropsHarvested) },
                { "  Ягод:", std::to_string(st.berriesHarvested) },
                { "  Ромашки:", std::to_string(st.chamomileHarvested) },
                { "Срублено дубов:", std::to_string(st.treesChopped) },
                { "Разбито камней:", std::to_string(st.rocksBroken) },
                { "Убрано сорняков:", std::to_string(st.weedsCleared) }
            }
        },
        {
            "Алхимия",
            "cauldron",
            sf::Color(200, 145, 255),
            {
                { "Порошков:", std::to_string(st.powdersGround) },
                { "Сварено зелий:", std::to_string(st.potionsBrewed) },
                { "Выпито зелий:", std::to_string(st.potionsUsed) },
                { "Серебряного кач.:", std::to_string(st.silverItemsFound) },
                { "Золотого кач.:", std::to_string(st.goldItemsFound) }
            }
        },
        {
            "Экономика и Быт",
            "chest",
            sf::Color(255, 215, 95),
            {
                { "Текущий день:", std::to_string(currentDay) },
                { "Сдано заказов:", std::to_string(st.questsCompleted) },
                { "Продано товаров:", std::to_string(st.itemsSoldCount) },
                { "Заработано:", std::to_string(st.totalGoldEarned) + " G" },
                { "Потрачено:", std::to_string(st.totalGoldSpent) + " G" },
                { "Чистая прибыль:", std::to_string(st.totalGoldEarned - st.totalGoldSpent) + " G" }
            }
        }
    };

    float colW = 232.f;
    float colH = 374.f;
    float gap = 18.f;
    float cardY = INV_Y + 54.f;

    for (int i = 0; i < 3; ++i)
    {
        const auto& c = cards[i];
        float cx = startX + i * (colW + gap);

        sf::RectangleShape card({ colW, colH });
        card.setPosition({ cx, cardY });
        card.setFillColor(sf::Color(54, 39, 28, 240));
        card.setOutlineColor(sf::Color(165, 126, 78));
        card.setOutlineThickness(1.8f);
        window.draw(card);

        auto it = itemIcons.find(c.iconId);
        if (it != itemIcons.end())
        {
            sf::Sprite sp(it->second);
            sp.setPosition({ cx + 14.f, cardY + 12.f });
            window.draw(sp);
        }

        sf::Text cTitle(font);
        cTitle.setString(toUtf8(c.title));
        cTitle.setCharacterSize(15);
        cTitle.setStyle(sf::Text::Bold);
        cTitle.setFillColor(c.accent);
        cTitle.setPosition({ cx + 54.f, cardY + 18.f });
        window.draw(cTitle);

        sf::RectangleShape sep({ colW - 28.f, 1.5f });
        sep.setPosition({ cx + 14.f, cardY + 52.f });
        sep.setFillColor(sf::Color(140, 106, 70));
        window.draw(sep);

        float ry = cardY + 68.f;
        for (const auto& row : c.rows)
        {
            sf::Text lbl(font);
            lbl.setString(toUtf8(row.first));
            lbl.setCharacterSize(14);
            lbl.setFillColor(sf::Color(228, 214, 194));
            lbl.setPosition({ cx + 14.f, ry });
            window.draw(lbl);

            sf::Text val(font);
            val.setString(toUtf8(row.second));
            val.setCharacterSize(14);
            val.setStyle(sf::Text::Bold);
            val.setFillColor(c.accent);
            sf::FloatRect vb = val.getLocalBounds();
            val.setPosition({ cx + colW - vb.size.x - 14.f - vb.position.x, ry });
            window.draw(val);

            ry += 40.f;
        }
    }
}
