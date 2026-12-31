#include "ui/OrdersBoardUI.hpp"
#include "core/GameConstants.hpp"
#include "ui/UI.hpp"
#include "ui/UIUtils.hpp"
#include "items/Inventory.hpp"
#include "items/ItemDatabase.hpp"

sf::FloatRect OrdersBoardUI::getTabRect(int tabIndex)
{
    float winW = 740.f;
    float winH = 590.f;
    float winX = (GameConst::VIRTUAL_WIDTH - winW) / 2.f; // 110
    float winY = (GameConst::VIRTUAL_HEIGHT - winH) / 2.f; // 105
    return sf::FloatRect({ winX + 30.f + tabIndex * 246.f, winY + 66.f }, { 232.f, 40.f });
}

sf::FloatRect OrdersBoardUI::getCloseButtonRect()
{
    float winW = 740.f;
    float winH = 590.f;
    float winX = (GameConst::VIRTUAL_WIDTH - winW) / 2.f;
    float winY = (GameConst::VIRTUAL_HEIGHT - winH) / 2.f;
    return sf::FloatRect({ winX + winW - 46.f, winY + 16.f }, { 30.f, 30.f });
}

sf::FloatRect OrdersBoardUI::getQuestButtonRect(int questIndex)
{
    float winW = 740.f;
    float winH = 590.f;
    float winX = (GameConst::VIRTUAL_WIDTH - winW) / 2.f;
    float winY = (GameConst::VIRTUAL_HEIGHT - winH) / 2.f;
    float startY = winY + 124.f + questIndex * 144.f;
    return sf::FloatRect({ winX + winW - 205.f, startY + 56.f }, { 160.f, 42.f });
}

sf::FloatRect OrdersBoardUI::getShopBuyButtonRect(int itemIndex)
{
    float winW = 740.f;
    float winH = 590.f;
    float winX = (GameConst::VIRTUAL_WIDTH - winW) / 2.f;
    float winY = (GameConst::VIRTUAL_HEIGHT - winH) / 2.f;
    float startY = winY + 124.f + itemIndex * 88.f;
    return sf::FloatRect({ winX + winW - 170.f, startY + 20.f }, { 126.f, 38.f });
}

void OrdersBoardUI::draw(sf::RenderWindow& window,
                         const sf::Font& font,
                         const UI& ui,
                         int activeTab,
                         const std::vector<QuestRecord>& quests,
                         const std::vector<ShopCatalogItem>& shopItems,
                         const Inventory& inv,
                         int playerGold,
                         const ItemDatabase& itemDB,
                         sf::Vector2f mousePos)
{
    float winW = 740.f;
    float winH = 590.f;
    float winX = (GameConst::VIRTUAL_WIDTH - winW) / 2.f;
    float winY = (GameConst::VIRTUAL_HEIGHT - winH) / 2.f;

    // Затемняющая подложка
    sf::RectangleShape dimRect({ GameConst::VIRTUAL_WIDTH, GameConst::VIRTUAL_HEIGHT });
    dimRect.setFillColor(sf::Color(10, 8, 6, 165));
    window.draw(dimRect);

    // Главное деревянное окно в тёплой палитре с золотой рамкой
    sf::RectangleShape bg({ winW, winH });
    bg.setPosition({ winX, winY });
    bg.setFillColor(sf::Color(68, 48, 34, 252));
    bg.setOutlineColor(sf::Color(225, 180, 90));
    bg.setOutlineThickness(2.5f);
    window.draw(bg);

    sf::RectangleShape innerFrame({ winW - 10.f, winH - 10.f });
    innerFrame.setPosition({ winX + 5.f, winY + 5.f });
    innerFrame.setFillColor(sf::Color::Transparent);
    innerFrame.setOutlineColor(sf::Color(155, 118, 72, 160));
    innerFrame.setOutlineThickness(1.2f);
    window.draw(innerFrame);

    // Заголовок
    sf::Text header(font);
    header.setString(toUtf8("ДОСКА ОБЪЯВЛЕНИЙ И ЛАВКА"));
    header.setCharacterSize(21);
    header.setFillColor(sf::Color(255, 228, 135));
    header.setStyle(sf::Text::Bold);
    header.setPosition({ winX + 30.f, winY + 18.f });
    window.draw(header);

    // Золотая монетка и баланс игрока
    sf::CircleShape coin(8.f);
    coin.setPosition({ winX + winW - 220.f, winY + 23.f });
    coin.setFillColor(sf::Color(255, 212, 45));
    coin.setOutlineColor(sf::Color(165, 115, 22));
    coin.setOutlineThickness(1.5f);
    window.draw(coin);

    sf::Text goldTxt(font);
    goldTxt.setString(toUtf8("Золото: " + std::to_string(playerGold) + " g"));
    goldTxt.setCharacterSize(16);
    goldTxt.setFillColor(sf::Color(255, 232, 110));
    goldTxt.setStyle(sf::Text::Bold);
    goldTxt.setPosition({ winX + winW - 196.f, winY + 20.f });
    window.draw(goldTxt);

    // Кнопка [ X ] закрытия
    sf::FloatRect closeRect = getCloseButtonRect();
    bool isCloseHov = closeRect.contains(mousePos);
    sf::RectangleShape closeBtn(closeRect.size);
    closeBtn.setPosition(closeRect.position);
    closeBtn.setFillColor(isCloseHov ? sf::Color(150, 42, 45) : sf::Color(92, 38, 38));
    closeBtn.setOutlineColor(sf::Color(225, 125, 120));
    closeBtn.setOutlineThickness(1.5f);
    window.draw(closeBtn);

    sf::Text closeTxt(font);
    closeTxt.setString("X");
    closeTxt.setCharacterSize(16);
    closeTxt.setFillColor(sf::Color::White);
    closeTxt.setStyle(sf::Text::Bold);
    sf::FloatRect ctb = closeTxt.getLocalBounds();
    closeTxt.setPosition({ closeRect.position.x + (closeRect.size.x - ctb.size.x) / 2.f, closeRect.position.y + 5.f });
    window.draw(closeTxt);

    // Вкладки (без сломанных эмодзи — с векторными иконками)
    for (int t = 0; t < 2; t++)
    {
        sf::FloatRect tr = getTabRect(t);
        bool isTabHov = tr.contains(mousePos);
        bool isCurTab = (activeTab == t);

        sf::RectangleShape tabShape(tr.size);
        tabShape.setPosition(tr.position);
        if (isCurTab)
        {
            tabShape.setFillColor(sf::Color(96, 68, 46));
            tabShape.setOutlineColor(sf::Color(255, 218, 90));
            tabShape.setOutlineThickness(2.2f);
        }
        else if (isTabHov)
        {
            tabShape.setFillColor(sf::Color(82, 58, 40));
            tabShape.setOutlineColor(sf::Color(210, 168, 92));
            tabShape.setOutlineThickness(1.5f);
        }
        else
        {
            tabShape.setFillColor(sf::Color(54, 39, 28));
            tabShape.setOutlineColor(sf::Color(145, 110, 70));
            tabShape.setOutlineThickness(1.2f);
        }
        window.draw(tabShape);

        // Векторный значок слева на вкладке
        float ix = tr.position.x + 18.f;
        float iy = tr.position.y + 11.f;
        if (t == 0) // Свиток заказа
        {
            sf::RectangleShape scroll({ 14.f, 18.f });
            scroll.setPosition({ ix, iy });
            scroll.setFillColor(sf::Color(242, 228, 192));
            scroll.setOutlineColor(sf::Color(120, 88, 52));
            scroll.setOutlineThickness(1.2f);
            window.draw(scroll);

            sf::RectangleShape l1({ 8.f, 2.f });
            l1.setPosition({ ix + 3.f, iy + 5.f });
            l1.setFillColor(sf::Color(135, 95, 58));
            window.draw(l1);

            sf::RectangleShape l2({ 8.f, 2.f });
            l2.setPosition({ ix + 3.f, iy + 10.f });
            l2.setFillColor(sf::Color(135, 95, 58));
            window.draw(l2);
        }
        else // Золотая монета лавки
        {
            sf::CircleShape mCoin(8.f);
            mCoin.setPosition({ ix - 1.f, iy + 1.f });
            mCoin.setFillColor(sf::Color(255, 212, 48));
            mCoin.setOutlineColor(sf::Color(150, 105, 22));
            mCoin.setOutlineThickness(1.4f);
            window.draw(mCoin);
        }

        sf::Text tabTxt(font);
        tabTxt.setString(toUtf8(t == 0 ? "Заказы жителей" : "Лавка припасов"));
        tabTxt.setCharacterSize(15);
        tabTxt.setFillColor(isCurTab ? sf::Color(255, 236, 165) : (isTabHov ? sf::Color(238, 218, 185) : sf::Color(200, 180, 155)));
        tabTxt.setStyle(isCurTab ? sf::Text::Bold : sf::Text::Regular);
        tabTxt.setPosition({ tr.position.x + 42.f, tr.position.y + 10.f });
        window.draw(tabTxt);
    }

    sf::RectangleShape sepLine({ winW - 60.f, 1.5f });
    sepLine.setPosition({ winX + 30.f, winY + 114.f });
    sepLine.setFillColor(sf::Color(165, 126, 75));
    window.draw(sepLine);

    // ============================================
    // ВКЛАДКА 0: ЗАКАЗЫ ЖИТЕЛЕЙ
    // ============================================
    if (activeTab == 0)
    {
        for (size_t i = 0; i < quests.size() && i < 3; i++)
        {
            const auto& q = quests[i];
            float qy = winY + 124.f + static_cast<float>(i) * 144.f;

            sf::RectangleShape card({ winW - 60.f, 130.f });
            card.setPosition({ winX + 30.f, qy });
            card.setFillColor(q.isCompleted ? sf::Color(50, 74, 46, 235) : sf::Color(54, 39, 28, 238));
            card.setOutlineColor(q.isCompleted ? sf::Color(115, 210, 125) : sf::Color(165, 126, 78));
            card.setOutlineThickness(1.6f);
            window.draw(card);

            // Иконка требуемого предмета
            sf::RectangleShape iconSlot({ 60.f, 60.f });
            iconSlot.setPosition({ winX + 46.f, qy + 34.f });
            iconSlot.setFillColor(sf::Color(86, 62, 44));
            iconSlot.setOutlineColor(sf::Color(175, 135, 82));
            iconSlot.setOutlineThickness(1.5f);
            window.draw(iconSlot);
            ui.drawItemIcon(window, winX + 44.f, qy + 32.f, Item{ q.targetItemId, q.targetCount }, UI::INV_SLOT_SIZE);

            sf::Text clientTxt(font);
            clientTxt.setString(toUtf8("От: " + q.clientName + "  (" + q.title + ")"));
            clientTxt.setCharacterSize(16);
            clientTxt.setFillColor(sf::Color(255, 224, 120));
            clientTxt.setStyle(sf::Text::Bold);
            clientTxt.setPosition({ winX + 122.f, qy + 12.f });
            window.draw(clientTxt);

            sf::Text descTxt(font);
            descTxt.setString(toUtf8(wrapString(font, q.description, 14, 390.f)));
            descTxt.setCharacterSize(14);
            descTxt.setFillColor(sf::Color(242, 232, 215));
            descTxt.setPosition({ winX + 122.f, qy + 38.f });
            window.draw(descTxt);

            if (!q.hint.empty())
            {
                sf::Text hintTxt(font);
                hintTxt.setString(toUtf8(wrapString(font, q.hint, 12, 390.f)));
                hintTxt.setCharacterSize(12);
                hintTxt.setFillColor(sf::Color(185, 215, 190));
                hintTxt.setPosition({ winX + 122.f, qy + 64.f });
                window.draw(hintTxt);
            }

            int inInv = inv.countItem(q.targetItemId);
            bool hasEnough = (inInv >= q.targetCount);

            sf::Text invTxt(font);
            std::string invStr = "В наличии: " + std::to_string(inInv) + " / " + std::to_string(q.targetCount);
            invTxt.setString(toUtf8(invStr));
            invTxt.setCharacterSize(13);
            invTxt.setFillColor(hasEnough ? sf::Color(140, 245, 140) : sf::Color(245, 140, 118));
            invTxt.setStyle(sf::Text::Bold);
            invTxt.setPosition({ winX + 122.f, qy + 98.f });
            window.draw(invTxt);

            sf::Text rewardTxt(font);
            rewardTxt.setString(toUtf8("Награда: +" + std::to_string(q.rewardGold) + " g"));
            rewardTxt.setCharacterSize(15);
            rewardTxt.setFillColor(sf::Color(255, 228, 95));
            rewardTxt.setStyle(sf::Text::Bold);
            rewardTxt.setPosition({ winX + winW - 205.f, qy + 18.f });
            window.draw(rewardTxt);

            sf::FloatRect btnRect = getQuestButtonRect(static_cast<int>(i));
            bool isBtnHov = btnRect.contains(mousePos);

            sf::RectangleShape qBtn(btnRect.size);
            qBtn.setPosition(btnRect.position);

            sf::Text btnTxt(font);
            btnTxt.setCharacterSize(14);
            btnTxt.setStyle(sf::Text::Bold);

            if (q.isCompleted)
            {
                qBtn.setFillColor(sf::Color(55, 92, 54));
                qBtn.setOutlineColor(sf::Color(115, 210, 125));
                qBtn.setOutlineThickness(1.8f);
                btnTxt.setString(toUtf8("ВЫПОЛНЕНО"));
                btnTxt.setFillColor(sf::Color(175, 245, 175));
            }
            else if (hasEnough)
            {
                qBtn.setFillColor(isBtnHov ? sf::Color(126, 88, 42) : sf::Color(92, 65, 32));
                qBtn.setOutlineColor(isBtnHov ? sf::Color(255, 230, 95) : sf::Color(225, 178, 78));
                qBtn.setOutlineThickness(2.2f);
                btnTxt.setString(toUtf8("СДАТЬ ЗАКАЗ"));
                btnTxt.setFillColor(isBtnHov ? sf::Color(255, 250, 225) : sf::Color(250, 232, 175));
            }
            else
            {
                qBtn.setFillColor(sf::Color(68, 50, 38));
                qBtn.setOutlineColor(sf::Color(120, 92, 65));
                qBtn.setOutlineThickness(1.2f);
                btnTxt.setString(toUtf8("НЕ ХВАТАЕТ"));
                btnTxt.setFillColor(sf::Color(185, 165, 145));
            }
            window.draw(qBtn);

            sf::FloatRect btb = btnTxt.getLocalBounds();
            btnTxt.setPosition({ btnRect.position.x + (btnRect.size.x - btb.size.x) / 2.f, btnRect.position.y + 11.f });
            window.draw(btnTxt);
        }
    }
    // ============================================
    // ВКЛАДКА 1: ЛАВКА ПРИПАСОВ
    // ============================================
    else
    {
        for (size_t i = 0; i < shopItems.size() && i < 5; i++)
        {
            const auto& item = shopItems[i];
            float iy = winY + 124.f + static_cast<float>(i) * 88.f;

            sf::RectangleShape card({ winW - 60.f, 78.f });
            card.setPosition({ winX + 30.f, iy });
            card.setFillColor(sf::Color(54, 39, 28, 238));
            card.setOutlineColor(sf::Color(165, 126, 78));
            card.setOutlineThickness(1.6f);
            window.draw(card);

            // Иконка товара
            sf::RectangleShape iconSlot({ 54.f, 54.f });
            iconSlot.setPosition({ winX + 44.f, iy + 12.f });
            iconSlot.setFillColor(sf::Color(86, 62, 44));
            iconSlot.setOutlineColor(sf::Color(175, 135, 82));
            iconSlot.setOutlineThickness(1.4f);
            window.draw(iconSlot);
            ui.drawItemIcon(window, winX + 45.f, iy + 13.f, Item{ item.itemId, item.count });

            sf::Text nameTxt(font);
            nameTxt.setString(toUtf8(item.name));
            nameTxt.setCharacterSize(16);
            nameTxt.setFillColor(sf::Color(255, 228, 145));
            nameTxt.setStyle(sf::Text::Bold);
            nameTxt.setPosition({ winX + 112.f, iy + 13.f });
            window.draw(nameTxt);

            sf::Text descTxt(font);
            descTxt.setString(toUtf8(item.desc));
            descTxt.setCharacterSize(13);
            descTxt.setFillColor(sf::Color(225, 212, 192));
            descTxt.setPosition({ winX + 112.f, iy + 40.f });
            window.draw(descTxt);

            sf::Text priceTxt(font);
            priceTxt.setString(toUtf8("Цена: " + std::to_string(item.price) + " g"));
            priceTxt.setCharacterSize(15);
            priceTxt.setFillColor(sf::Color(255, 225, 95));
            priceTxt.setStyle(sf::Text::Bold);
            priceTxt.setPosition({ winX + winW - 285.f, iy + 28.f });
            window.draw(priceTxt);

            sf::FloatRect buyRect = getShopBuyButtonRect(static_cast<int>(i));
            bool isBuyHov = buyRect.contains(mousePos);
            bool canAfford = (playerGold >= item.price);

            sf::RectangleShape buyBtn(buyRect.size);
            buyBtn.setPosition(buyRect.position);

            sf::Text bTxt(font);
            bTxt.setString(toUtf8("КУПИТЬ"));
            bTxt.setCharacterSize(14);
            bTxt.setStyle(sf::Text::Bold);

            if (canAfford)
            {
                buyBtn.setFillColor(isBuyHov ? sf::Color(126, 88, 42) : sf::Color(92, 65, 32));
                buyBtn.setOutlineColor(isBuyHov ? sf::Color(255, 230, 95) : sf::Color(225, 178, 78));
                buyBtn.setOutlineThickness(2.2f);
                bTxt.setFillColor(isBuyHov ? sf::Color(255, 250, 225) : sf::Color(250, 232, 175));
            }
            else
            {
                buyBtn.setFillColor(sf::Color(68, 50, 38));
                buyBtn.setOutlineColor(sf::Color(120, 92, 65));
                buyBtn.setOutlineThickness(1.2f);
                bTxt.setFillColor(sf::Color(185, 165, 145));
            }
            window.draw(buyBtn);

            sf::FloatRect btb = bTxt.getLocalBounds();
            bTxt.setPosition({ buyRect.position.x + (buyRect.size.x - btb.size.x) / 2.f, buyRect.position.y + 10.f });
            window.draw(bTxt);
        }
    }
}
