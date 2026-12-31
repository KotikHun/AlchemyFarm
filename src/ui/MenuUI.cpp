#include "ui/MenuUI.hpp"
#include "core/GameConstants.hpp"
#include "ui/UIUtils.hpp"
#include "core/SaveManager.hpp"
#include <cmath>
#include <algorithm>

sf::FloatRect MenuUI::getMainMenuButtonRect(int index)
{
    float btnW = 260.f;
    float btnH = 46.f;
    float btnX = 350.f;
    float startY = 254.f;
    float spacing = 58.f;
    return sf::FloatRect({ btnX, startY + index * spacing }, { btnW, btnH });
}

sf::FloatRect MenuUI::getPauseMenuButtonRect(int index)
{
    float btnW = 250.f;
    float btnH = 42.f;
    float btnX = 355.f;
    float startY = 212.f;
    float spacing = 52.f;
    return sf::FloatRect({ btnX, startY + index * spacing }, { btnW, btnH });
}

sf::FloatRect MenuUI::getAboutBackButtonRect()
{
    float winX = 150.f;
    float winY = 120.f;
    float winW = 660.f;
    float winH = 540.f;
    float backW = 190.f;
    float backH = 42.f;
    float backX = winX + (winW - backW) / 2.f;
    float backY = winY + winH - 58.f;
    return sf::FloatRect({ backX, backY }, { backW, backH });
}

sf::FloatRect MenuUI::getControlsBackButtonRect()
{
    float winX = 70.f;
    float winY = 65.f;
    float winW = 820.f;
    float winH = 665.f;
    float backW = 200.f;
    float backH = 42.f;
    float backX = winX + (winW - backW) / 2.f;
    float backY = winY + winH - 58.f;
    return sf::FloatRect({ backX, backY }, { backW, backH });
}

sf::FloatRect MenuUI::getSettingsBackButtonRect()
{
    float winX = 180.f;
    float winY = 175.f;
    float winW = 600.f;
    float winH = 390.f;
    float backW = 190.f;
    float backH = 42.f;
    float backX = winX + (winW - backW) / 2.f;
    float backY = winY + winH - 58.f;
    return sf::FloatRect({ backX, backY }, { backW, backH });
}

sf::FloatRect MenuUI::getSettingsSoundMinusRect()
{
    float winX = 180.f;
    float winY = 175.f;
    return sf::FloatRect({ winX + 275.f, winY + 75.f }, { 32.f, 28.f });
}

sf::FloatRect MenuUI::getSettingsSoundPlusRect()
{
    float winX = 180.f;
    float winY = 175.f;
    return sf::FloatRect({ winX + 528.f, winY + 75.f }, { 32.f, 28.f });
}

sf::FloatRect MenuUI::getSettingsMusicMinusRect()
{
    float winX = 180.f;
    float winY = 175.f;
    return sf::FloatRect({ winX + 275.f, winY + 128.f }, { 32.f, 28.f });
}

sf::FloatRect MenuUI::getSettingsMusicPlusRect()
{
    float winX = 180.f;
    float winY = 175.f;
    return sf::FloatRect({ winX + 528.f, winY + 128.f }, { 32.f, 28.f });
}

sf::FloatRect MenuUI::getSavesBackButtonRect()
{
    float winW = 580.f;
    float winH = 540.f;
    float winX = (GameConst::VIRTUAL_WIDTH - winW) / 2.f;
    float winY = (GameConst::VIRTUAL_HEIGHT - winH) / 2.f;
    float backW = 180.f;
    float backH = 40.f;
    float backX = winX + (winW - backW) / 2.f;
    float backY = winY + winH - 52.f;
    return sf::FloatRect({ backX, backY }, { backW, backH });
}

sf::FloatRect MenuUI::getSavesActionBtnRect(int slotIndex)
{
    float winW = 580.f;
    float winH = 540.f;
    float winX = (GameConst::VIRTUAL_WIDTH - winW) / 2.f;
    float winY = (GameConst::VIRTUAL_HEIGHT - winH) / 2.f;
    float slotY = winY + 82.f + slotIndex * 116.f;
    float slotW = winW - 40.f;
    float slotH = 98.f;
    float slotX = winX + 20.f;
    float btn1W = 100.f;
    float btn1H = 36.f;
    float btn1X = slotX + slotW - 200.f;
    float btn1Y = slotY + (slotH - btn1H) / 2.f;
    return sf::FloatRect({ btn1X, btn1Y }, { btn1W, btn1H });
}

sf::FloatRect MenuUI::getSavesDeleteBtnRect(int slotIndex)
{
    float winW = 580.f;
    float winH = 540.f;
    float winX = (GameConst::VIRTUAL_WIDTH - winW) / 2.f;
    float winY = (GameConst::VIRTUAL_HEIGHT - winH) / 2.f;
    float slotY = winY + 82.f + slotIndex * 116.f;
    float slotW = winW - 40.f;
    float slotH = 98.f;
    float slotX = winX + 20.f;
    float delW = 80.f;
    float delH = 36.f;
    float delX = slotX + slotW - 90.f;
    float delY = slotY + (slotH - delH) / 2.f;
    return sf::FloatRect({ delX, delY }, { delW, delH });
}

sf::FloatRect MenuUI::getSavesEmptyBtnRect(int slotIndex)
{
    float winW = 580.f;
    float winH = 540.f;
    float winX = (GameConst::VIRTUAL_WIDTH - winW) / 2.f;
    float winY = (GameConst::VIRTUAL_HEIGHT - winH) / 2.f;
    float slotY = winY + 82.f + slotIndex * 116.f;
    float slotW = winW - 40.f;
    float slotH = 98.f;
    float slotX = winX + 20.f;
    float btnW = 120.f;
    float btnH = 36.f;
    float btnX = slotX + slotW - 135.f;
    float btnY = slotY + (slotH - btnH) / 2.f;
    return sf::FloatRect({ btnX, btnY }, { btnW, btnH });
}

void MenuUI::drawMainMenu(sf::RenderWindow& window,
    const sf::Font& font,
    float animTime,
    int hoveredButton,
    MenuModal modal,
    const GameSettings& settings,
    const std::vector<SaveSlotInfo>& saveSlots,
    bool isSaveMode,
    int pendingDeleteSlot,
    const std::vector<MenuParticle>& particles)
{
    float winW = static_cast<float>(window.getView().getSize().x);
    float winH = static_cast<float>(window.getView().getSize().y);

    // 1. Атмосферный градиентный фон (сумерки / рассвет)
    sf::VertexArray bgGrad(sf::PrimitiveType::TriangleStrip, 4);
    bgGrad[0].position = { 0.f, 0.f };
    bgGrad[0].color = sf::Color(16, 18, 28);
    bgGrad[1].position = { winW, 0.f };
    bgGrad[1].color = sf::Color(20, 22, 36);
    bgGrad[2].position = { 0.f, winH };
    bgGrad[2].color = sf::Color(48, 30, 42);
    bgGrad[3].position = { winW, winH };
    bgGrad[3].color = sf::Color(55, 34, 38);
    window.draw(bgGrad);

    // Мягкое золотистое свечение на горизонте
    sf::RectangleShape horizonGlow({ winW, 140.f });
    horizonGlow.setPosition({ 0.f, winH - 140.f });
    horizonGlow.setFillColor(sf::Color(90, 55, 35, 75));
    window.draw(horizonGlow);

    // 2. Парящие магические частицы
    for (const auto& p : particles)
    {
        sf::CircleShape part(p.size);
        part.setPosition(p.pos);
        sf::Color c = p.color;
        float alphaFactor = std::sin((p.life / p.maxLife) * 3.14159f);
        if (alphaFactor < 0.f) alphaFactor = 0.f;
        c.a = static_cast<std::uint8_t>(p.alpha * alphaFactor);
        part.setFillColor(c);
        window.draw(part);
    }

    // 3. Заголовок игры (Title Logo) + светящиеся алхимические колбы по бокам
    float titleY = 68.f;
    float glowVal = 0.5f + 0.5f * std::sin(animTime * 2.f);

    // Мягкие алхимические ореолы слева и справа
    sf::CircleShape leftAura(28.f + 3.f * glowVal);
    leftAura.setOrigin({ leftAura.getRadius(), leftAura.getRadius() });
    leftAura.setPosition({ 245.f, titleY + 34.f });
    leftAura.setFillColor(sf::Color(90, 225, 145, 45));
    window.draw(leftAura);

    sf::CircleShape rightAura(28.f + 3.f * (1.f - glowVal));
    rightAura.setOrigin({ rightAura.getRadius(), rightAura.getRadius() });
    rightAura.setPosition({ winW - 245.f, titleY + 34.f });
    rightAura.setFillColor(sf::Color(180, 105, 245, 45));
    window.draw(rightAura);

    auto drawMiniPotion = [&](float px, float py, sf::Color liqCol) {
        sf::CircleShape bulb(12.f);
        bulb.setOrigin({ 12.f, 12.f });
        bulb.setPosition({ px, py + 4.f });
        bulb.setFillColor(liqCol);
        bulb.setOutlineColor(sf::Color(225, 185, 95));
        bulb.setOutlineThickness(1.8f);
        window.draw(bulb);

        sf::RectangleShape neck({ 8.f, 8.f });
        neck.setPosition({ px - 4.f, py - 12.f });
        neck.setFillColor(sf::Color(60, 48, 72));
        neck.setOutlineColor(sf::Color(225, 185, 95));
        neck.setOutlineThickness(1.2f);
        window.draw(neck);

        sf::RectangleShape cork({ 10.f, 4.f });
        cork.setPosition({ px - 5.f, py - 15.f });
        cork.setFillColor(sf::Color(185, 130, 75));
        window.draw(cork);
    };
    drawMiniPotion(245.f, titleY + 32.f, sf::Color(85, 215, 130));
    drawMiniPotion(winW - 245.f, titleY + 32.f, sf::Color(175, 95, 235));

    // Тень заголовка
    sf::Text shadowTitle(font);
    shadowTitle.setString("ALCHEMY FARM");
    shadowTitle.setCharacterSize(46);
    shadowTitle.setFillColor(sf::Color(12, 8, 10, 230));
    shadowTitle.setStyle(sf::Text::Bold);
    sf::FloatRect tb = shadowTitle.getLocalBounds();
    shadowTitle.setPosition({ (winW - tb.size.x) / 2.f + 3.f, titleY + 3.f });
    window.draw(shadowTitle);

    // Основной текст заголовка с переливающимся золотом
    sf::Text mainTitle(font);
    mainTitle.setString("ALCHEMY FARM");
    mainTitle.setCharacterSize(46);
    std::uint8_t goldR = static_cast<std::uint8_t>(245 + 10 * glowVal);
    std::uint8_t goldG = static_cast<std::uint8_t>(208 + 38 * glowVal);
    std::uint8_t goldB = static_cast<std::uint8_t>(90 + 30 * glowVal);
    mainTitle.setFillColor(sf::Color(goldR, goldG, goldB));
    mainTitle.setStyle(sf::Text::Bold);
    mainTitle.setPosition({ (winW - tb.size.x) / 2.f, titleY });
    window.draw(mainTitle);

    // Подзаголовок
    sf::Text subTitle(font);
    subTitle.setString(toUtf8("Магическая Ферма & Искусство Зельеварения"));
    subTitle.setCharacterSize(16);
    subTitle.setFillColor(sf::Color(200, 238, 205));
    sf::FloatRect sb = subTitle.getLocalBounds();
    subTitle.setPosition({ (winW - sb.size.x) / 2.f, titleY + 60.f });
    window.draw(subTitle);

    // Декоративная золотая линия с ромбами по центру
    sf::RectangleShape decoBar({ 320.f, 2.f });
    decoBar.setPosition({ (winW - 320.f) / 2.f, titleY + 90.f });
    decoBar.setFillColor(sf::Color(225, 180, 90, 175));
    window.draw(decoBar);

    sf::CircleShape centerGem(5.f, 4);
    centerGem.setOrigin({ 5.f, 5.f });
    centerGem.setPosition({ winW / 2.f, titleY + 91.f });
    centerGem.setFillColor(sf::Color(255, 225, 105));
    window.draw(centerGem);

    // 4. Главная панель кнопок (тёплое дерево + золото)
    float panelX = 310.f;
    float panelY = 205.f;
    float panelW = 340.f;
    float panelH = 475.f;

    sf::RectangleShape panelBg({ panelW, panelH });
    panelBg.setPosition({ panelX, panelY });
    panelBg.setFillColor(sf::Color(62, 43, 30, 238));
    panelBg.setOutlineColor(sf::Color(225, 180, 90));
    panelBg.setOutlineThickness(2.5f);
    window.draw(panelBg);

    sf::RectangleShape innerBorder({ panelW - 12.f, panelH - 12.f });
    innerBorder.setPosition({ panelX + 6.f, panelY + 6.f });
    innerBorder.setFillColor(sf::Color::Transparent);
    innerBorder.setOutlineColor(sf::Color(155, 118, 72, 140));
    innerBorder.setOutlineThickness(1.2f);
    window.draw(innerBorder);

    // Золотые декоративные заклёпки в углах панели
    const sf::Vector2f corners[4] = {
        { panelX + 12.f, panelY + 12.f },
        { panelX + panelW - 16.f, panelY + 12.f },
        { panelX + 12.f, panelY + panelH - 16.f },
        { panelX + panelW - 16.f, panelY + panelH - 16.f }
    };
    for (const auto& cp : corners)
    {
        sf::RectangleShape stud({ 5.f, 5.f });
        stud.setPosition(cp);
        stud.setFillColor(sf::Color(245, 200, 95));
        window.draw(stud);
    }

    // Заголовок панели
    sf::Text menuHeader(font);
    menuHeader.setString(toUtf8("ГЛАВНОЕ МЕНЮ"));
    menuHeader.setCharacterSize(15);
    menuHeader.setStyle(sf::Text::Bold);
    menuHeader.setFillColor(sf::Color(255, 228, 150));
    sf::FloatRect mhb = menuHeader.getLocalBounds();
    menuHeader.setPosition({ panelX + (panelW - mhb.size.x) / 2.f, panelY + 18.f });
    window.draw(menuHeader);

    // Список кнопок
    const std::vector<std::string> buttonLabels = {
        "Новая игра",
        "Загрузить игру",
        "Настройки",
        "Управление",
        "Об игре",
        "Выход"
    };

    for (int i = 0; i < static_cast<int>(buttonLabels.size()); i++)
    {
        sf::FloatRect r = getMainMenuButtonRect(i);
        bool isHovered = (hoveredButton == i);

        sf::RectangleShape btn({ r.size.x, r.size.y });
        btn.setPosition({ r.position.x, r.position.y });

        if (isHovered)
        {
            btn.setFillColor(sf::Color(115, 80, 48, 255));
            btn.setOutlineColor(sf::Color(255, 222, 90));
            btn.setOutlineThickness(2.5f);
        }
        else
        {
            btn.setFillColor(sf::Color(82, 58, 40, 232));
            btn.setOutlineColor(sf::Color(168, 128, 78));
            btn.setOutlineThickness(2.f);
        }
        window.draw(btn);

        // Текст кнопки
        sf::Text btnText(font);
        std::string label = isHovered ? (">  " + buttonLabels[i] + "  <") : buttonLabels[i];
        btnText.setString(toUtf8(label));
        btnText.setCharacterSize(17);
        btnText.setStyle(isHovered ? sf::Text::Bold : sf::Text::Regular);
        btnText.setFillColor(isHovered ? sf::Color(255, 248, 210) : sf::Color(242, 226, 198));
        sf::FloatRect b = btnText.getLocalBounds();
        btnText.setPosition({ r.position.x + (r.size.x - b.size.x) / 2.f, r.position.y + 11.f });
        window.draw(btnText);
    }

    // Подсказка внизу панели
    sf::Text promptText(font);
    promptText.setString(toUtf8("Выберите действие для начала приключения"));
    promptText.setCharacterSize(12);
    promptText.setFillColor(sf::Color(215, 195, 165, 195));
    sf::FloatRect pb = promptText.getLocalBounds();
    promptText.setPosition({ panelX + (panelW - pb.size.x) / 2.f, panelY + panelH - 32.f });
    window.draw(promptText);

    // Нижний футер
    sf::Text footer(font);
    footer.setString(toUtf8("Alchemy Farm v2.2.0 • Разработано KotikHun • SFML 3 & C++20"));
    footer.setCharacterSize(12);
    footer.setFillColor(sf::Color(195, 190, 185, 185));
    sf::FloatRect fb = footer.getLocalBounds();
    footer.setPosition({ (winW - fb.size.x) / 2.f, winH - 28.f });
    window.draw(footer);

    // 5. Модальные окна (если открыты)
    if (modal != MenuModal::None)
    {
        sf::RectangleShape darkOverlay({ winW, winH });
        darkOverlay.setFillColor(sf::Color(0, 0, 0, 180));
        window.draw(darkOverlay);

        if (modal == MenuModal::Settings)
        {
            drawSettingsModal(window, font, settings, hoveredButton);
        }
        else if (modal == MenuModal::Saves)
        {
            drawSavesModal(window, font, saveSlots, isSaveMode, pendingDeleteSlot);
        }
        else if (modal == MenuModal::Controls)
        {
            drawControlsModal(window, font, hoveredButton);
        }
        else if (modal == MenuModal::About)
        {
            drawAboutModal(window, font, hoveredButton);
        }
    }
}

void MenuUI::drawLoadingScreen(sf::RenderWindow& window,
    const sf::Font& font,
    float progress,
    const std::string& stageText,
    const std::string& tipText,
    float animTime)
{
    float winW = static_cast<float>(window.getView().getSize().x);
    float winH = static_cast<float>(window.getView().getSize().y);

    // Фон загрузки (тёплое уютное дерево / вечерняя мастерская)
    sf::VertexArray bgGrad(sf::PrimitiveType::TriangleStrip, 4);
    bgGrad[0].position = { 0.f, 0.f };
    bgGrad[0].color = sf::Color(32, 22, 17);
    bgGrad[1].position = { winW, 0.f };
    bgGrad[1].color = sf::Color(40, 28, 21);
    bgGrad[2].position = { 0.f, winH };
    bgGrad[2].color = sf::Color(58, 39, 28);
    bgGrad[3].position = { winW, winH };
    bgGrad[3].color = sf::Color(48, 32, 23);
    window.draw(bgGrad);

    sf::RectangleShape warmHorizon({ winW, 160.f });
    warmHorizon.setPosition({ 0.f, winH - 160.f });
    warmHorizon.setFillColor(sf::Color(110, 72, 38, 65));
    window.draw(warmHorizon);

    // Анимированная алхимическая колба / котел в центре
    float iconX = winW / 2.f;
    float iconY = 230.f;

    // Свечение котла
    float pulse = 0.5f + 0.5f * std::sin(animTime * 3.f);
    sf::CircleShape aura(48.f + 4.f * pulse);
    aura.setOrigin({ aura.getRadius(), aura.getRadius() });
    aura.setPosition({ iconX, iconY });
    aura.setFillColor(sf::Color(165, 110, 235, static_cast<std::uint8_t>(45 + 35 * pulse)));
    window.draw(aura);

    // Рисуем котел
    sf::CircleShape cauldronPot(36.f);
    cauldronPot.setOrigin({ 36.f, 36.f });
    cauldronPot.setPosition({ iconX, iconY });
    cauldronPot.setFillColor(sf::Color(52, 32, 74));
    cauldronPot.setOutlineColor(sf::Color(225, 180, 90));
    cauldronPot.setOutlineThickness(2.5f);
    window.draw(cauldronPot);

    // Зелье внутри
    sf::CircleShape potionLiquid(23.f);
    potionLiquid.setOrigin({ 23.f, 23.f });
    potionLiquid.setPosition({ iconX, iconY + 5.f });
    potionLiquid.setFillColor(sf::Color(95, 220, 145));
    window.draw(potionLiquid);

    // Пузырьки пара над котлом
    for (int i = 0; i < 4; i++)
    {
        float bubblePhase = std::fmod(animTime * 1.5f + i * 0.4f, 1.0f);
        float bx = iconX - 14.f + i * 9.f + std::sin(animTime * 4.f + i) * 4.f;
        float by = iconY - 24.f - bubblePhase * 35.f;
        sf::CircleShape bubble(3.f * (1.f - bubblePhase * 0.4f));
        bubble.setPosition({ bx, by });
        bubble.setFillColor(sf::Color(175, 255, 200, static_cast<std::uint8_t>(220 * (1.f - bubblePhase))));
        window.draw(bubble);
    }

    // Заголовок загрузки
    sf::Text loadTitle(font);
    loadTitle.setString(toUtf8("ПОДГОТОВКА К ПРИКЛЮЧЕНИЮ"));
    loadTitle.setCharacterSize(25);
    loadTitle.setFillColor(sf::Color(255, 228, 135));
    loadTitle.setStyle(sf::Text::Bold);
    sf::FloatRect tb = loadTitle.getLocalBounds();
    loadTitle.setPosition({ (winW - tb.size.x) / 2.f - tb.position.x, 302.f });
    window.draw(loadTitle);

    // Текст текущего этапа
    sf::Text stageTxt(font);
    stageTxt.setString(toUtf8(stageText));
    stageTxt.setCharacterSize(16);
    stageTxt.setFillColor(sf::Color(238, 228, 205));
    sf::FloatRect sb = stageTxt.getLocalBounds();
    stageTxt.setPosition({ (winW - sb.size.x) / 2.f - sb.position.x, 352.f });
    window.draw(stageTxt);

    // Полоса прогресса
    float barW = 580.f;
    float barH = 30.f;
    float barX = (winW - barW) / 2.f;
    float barY = 402.f;

    sf::RectangleShape barFrame({ barW, barH });
    barFrame.setPosition({ barX, barY });
    barFrame.setFillColor(sf::Color(36, 25, 18, 245));
    barFrame.setOutlineColor(sf::Color(225, 180, 90));
    barFrame.setOutlineThickness(2.2f);
    window.draw(barFrame);

    float clProgress = progress;
    if (clProgress < 0.f) clProgress = 0.f;
    if (clProgress > 1.f) clProgress = 1.f;

    if (clProgress > 0.01f)
    {
        sf::RectangleShape barFill({ (barW - 6.f) * clProgress, barH - 6.f });
        barFill.setPosition({ barX + 3.f, barY + 3.f });
        barFill.setFillColor(sf::Color(78, 200, 118));
        window.draw(barFill);

        // Блик на полосе
        sf::RectangleShape barShine({ (barW - 6.f) * clProgress, 4.f });
        barShine.setPosition({ barX + 3.f, barY + 4.f });
        barShine.setFillColor(sf::Color(185, 255, 205, 165));
        window.draw(barShine);
    }

    // Процент загрузки
    int percent = static_cast<int>(clProgress * 100.f);
    sf::Text pctTxt(font);
    pctTxt.setString(std::to_string(percent) + "%");
    pctTxt.setCharacterSize(15);
    pctTxt.setFillColor(sf::Color(255, 252, 235));
    pctTxt.setStyle(sf::Text::Bold);
    sf::FloatRect pb = pctTxt.getLocalBounds();
    pctTxt.setPosition({ barX + (barW - pb.size.x) / 2.f - pb.position.x, barY + 5.f });
    window.draw(pctTxt);

    // Карточка с советом внизу (тёплое дерево + перенос строк)
    float tipBoxW = 720.f;
    float tipBoxH = 104.f;
    float tipBoxX = (winW - tipBoxW) / 2.f;
    float tipBoxY = 515.f;

    sf::RectangleShape tipBox({ tipBoxW, tipBoxH });
    tipBox.setPosition({ tipBoxX, tipBoxY });
    tipBox.setFillColor(sf::Color(54, 38, 28, 240));
    tipBox.setOutlineColor(sf::Color(215, 170, 80));
    tipBox.setOutlineThickness(2.f);
    window.draw(tipBox);

    sf::RectangleShape tipInner({ tipBoxW - 8.f, tipBoxH - 8.f });
    tipInner.setPosition({ tipBoxX + 4.f, tipBoxY + 4.f });
    tipInner.setFillColor(sf::Color::Transparent);
    tipInner.setOutlineColor(sf::Color(150, 112, 68, 145));
    tipInner.setOutlineThickness(1.f);
    window.draw(tipInner);

    // Векторная иконка лампочки
    sf::CircleShape bulbGlow(9.f);
    bulbGlow.setPosition({ tipBoxX + 18.f, tipBoxY + 12.f });
    bulbGlow.setFillColor(sf::Color(255, 215, 70, 60));
    window.draw(bulbGlow);

    sf::CircleShape bulbTop(5.f);
    bulbTop.setPosition({ tipBoxX + 22.f, tipBoxY + 15.f });
    bulbTop.setFillColor(sf::Color(255, 225, 100));
    bulbTop.setOutlineColor(sf::Color(180, 130, 40));
    bulbTop.setOutlineThickness(1.f);
    window.draw(bulbTop);

    sf::RectangleShape bulbBase({ 6.f, 3.f });
    bulbBase.setPosition({ tipBoxX + 24.f, tipBoxY + 24.f });
    bulbBase.setFillColor(sf::Color(185, 165, 130));
    window.draw(bulbBase);

    sf::Text tipHeader(font);
    tipHeader.setString(toUtf8("СОВЕТ АЛХИМИКА"));
    tipHeader.setCharacterSize(14);
    tipHeader.setStyle(sf::Text::Bold);
    tipHeader.setFillColor(sf::Color(255, 222, 100));
    tipHeader.setPosition({ tipBoxX + 42.f, tipBoxY + 13.f });
    window.draw(tipHeader);

    sf::Text tipBody(font);
    tipBody.setString(toUtf8(wrapString(font, tipText, 14, tipBoxW - 48.f)));
    tipBody.setCharacterSize(14);
    tipBody.setFillColor(sf::Color(242, 232, 212));
    tipBody.setPosition({ tipBoxX + 24.f, tipBoxY + 40.f });
    window.draw(tipBody);

    // Подсказка пропуска
    sf::Text skipHint(font);
    skipHint.setString(toUtf8("(Нажмите ПРОБЕЛ или ЛКМ для мгновенного входа в игру)"));
    skipHint.setCharacterSize(13);
    skipHint.setFillColor(sf::Color(215, 200, 178, 200));
    sf::FloatRect shb = skipHint.getLocalBounds();
    skipHint.setPosition({ (winW - shb.size.x) / 2.f - shb.position.x, tipBoxY + tipBoxH + 18.f });
    window.draw(skipHint);
}

void MenuUI::drawPauseMenu(sf::RenderWindow& window,
    const sf::Font& font,
    int hoveredButton,
    MenuModal modal,
    const GameSettings& settings,
    const std::vector<SaveSlotInfo>& saveSlots,
    bool isSaveMode,
    int pendingDeleteSlot)
{
    float winW = static_cast<float>(window.getView().getSize().x);
    float winH = static_cast<float>(window.getView().getSize().y);

    // Затемнение игрового мира
    sf::RectangleShape darkBg({ winW, winH });
    darkBg.setFillColor(sf::Color(0, 0, 0, 160));
    window.draw(darkBg);

    float panelW = 330.f;
    float panelH = 496.f;
    float panelX = (winW - panelW) / 2.f;
    float panelY = 148.f;

    sf::RectangleShape panel({ panelW, panelH });
    panel.setPosition({ panelX, panelY });
    panel.setFillColor(sf::Color(62, 43, 30, 246));
    panel.setOutlineColor(sf::Color(225, 180, 90));
    panel.setOutlineThickness(2.5f);
    window.draw(panel);

    sf::RectangleShape pauseInner({ panelW - 10.f, panelH - 10.f });
    pauseInner.setPosition({ panelX + 5.f, panelY + 5.f });
    pauseInner.setFillColor(sf::Color::Transparent);
    pauseInner.setOutlineColor(sf::Color(155, 118, 72, 150));
    pauseInner.setOutlineThickness(1.f);
    window.draw(pauseInner);

    sf::Text title(font);
    title.setString(toUtf8("ПАУЗА"));
    title.setCharacterSize(24);
    title.setFillColor(sf::Color(255, 228, 135));
    title.setStyle(sf::Text::Bold);
    sf::FloatRect tb = title.getLocalBounds();
    title.setPosition({ panelX + (panelW - tb.size.x) / 2.f, panelY + 16.f });
    window.draw(title);

    const std::vector<std::string> pauseLabels = {
        "Продолжить",
        "Сохранить игру",
        "Загрузить игру",
        "Настройки",
        "Управление",
        "В главное меню",
        "Выйти из игры"
    };

    for (int i = 0; i < static_cast<int>(pauseLabels.size()); i++)
    {
        sf::FloatRect r = getPauseMenuButtonRect(i);
        bool isHovered = (hoveredButton == i);

        sf::RectangleShape btn({ r.size.x, r.size.y });
        btn.setPosition({ r.position.x, r.position.y });

        if (isHovered)
        {
            btn.setFillColor(sf::Color(115, 80, 48, 255));
            btn.setOutlineColor(sf::Color(255, 222, 90));
            btn.setOutlineThickness(2.5f);
        }
        else
        {
            btn.setFillColor(sf::Color(82, 58, 40, 232));
            btn.setOutlineColor(sf::Color(168, 128, 78));
            btn.setOutlineThickness(2.f);
        }
        window.draw(btn);

        sf::Text txt(font);
        std::string label = isHovered ? (">  " + pauseLabels[i] + "  <") : pauseLabels[i];
        txt.setString(toUtf8(label));
        txt.setCharacterSize(15);
        txt.setStyle(isHovered ? sf::Text::Bold : sf::Text::Regular);
        txt.setFillColor(isHovered ? sf::Color(255, 248, 210) : sf::Color(242, 226, 198));
        sf::FloatRect b = txt.getLocalBounds();
        txt.setPosition({ r.position.x + (r.size.x - b.size.x) / 2.f, r.position.y + 10.f });
        window.draw(txt);
    }

    if (modal != MenuModal::None)
    {
        if (modal == MenuModal::Settings)
        {
            drawSettingsModal(window, font, settings, hoveredButton);
        }
        else if (modal == MenuModal::Saves)
        {
            drawSavesModal(window, font, saveSlots, isSaveMode, pendingDeleteSlot);
        }
        else if (modal == MenuModal::Controls)
        {
            drawControlsModal(window, font, hoveredButton);
        }
    }
}

void MenuUI::drawSettingsModal(sf::RenderWindow& window,
    const sf::Font& font,
    const GameSettings& settings,
    int hoveredButton)
{
    float winX = 180.f;
    float winY = 175.f;
    float winW = 600.f;
    float winH = 390.f;

    sf::RectangleShape bg({ winW, winH });
    bg.setPosition({ winX, winY });
    bg.setFillColor(sf::Color(62, 43, 30, 250));
    bg.setOutlineColor(sf::Color(225, 180, 90));
    bg.setOutlineThickness(2.5f);
    window.draw(bg);

    sf::RectangleShape inner({ winW - 10.f, winH - 10.f });
    inner.setPosition({ winX + 5.f, winY + 5.f });
    inner.setFillColor(sf::Color::Transparent);
    inner.setOutlineColor(sf::Color(155, 118, 72, 150));
    inner.setOutlineThickness(1.f);
    window.draw(inner);

    // Заголовок
    sf::Text header(font);
    header.setString(toUtf8("НАСТРОЙКИ ЗВУКА И СИСТЕМЫ"));
    header.setCharacterSize(21);
    header.setFillColor(sf::Color(255, 228, 135));
    header.setStyle(sf::Text::Bold);
    sf::FloatRect hb = header.getLocalBounds();
    header.setPosition({ winX + (winW - hb.size.x) / 2.f - hb.position.x, winY + 18.f });
    window.draw(header);

    sf::RectangleShape line({ winW - 44.f, 1.5f });
    line.setPosition({ winX + 22.f, winY + 52.f });
    line.setFillColor(sf::Color(165, 126, 75));
    window.draw(line);

    auto drawVolumeSlider = [&](const std::string& label, int val, float rowY, const sf::FloatRect& minR, const sf::FloatRect& plsR, sf::Color fillCol) {
        sf::Text lbl(font);
        lbl.setString(toUtf8(label));
        lbl.setCharacterSize(15);
        lbl.setFillColor(sf::Color(242, 228, 204));
        lbl.setPosition({ winX + 30.f, rowY + 3.f });
        window.draw(lbl);

        sf::RectangleShape minB(minR.size);
        minB.setPosition(minR.position);
        minB.setFillColor(sf::Color(86, 60, 40));
        minB.setOutlineColor(sf::Color(200, 155, 85));
        minB.setOutlineThickness(1.5f);
        window.draw(minB);

        sf::Text minTxt(font);
        minTxt.setString("-");
        minTxt.setCharacterSize(18);
        minTxt.setFillColor(sf::Color::White);
        minTxt.setPosition({ minR.position.x + 11.f, minR.position.y + 2.f });
        window.draw(minTxt);

        // Полоска громкости + %
        float barX = minR.position.x + 42.f;
        float barW = plsR.position.x - barX - 10.f;
        float barY = rowY + 8.f;
        sf::RectangleShape barBg({ barW, 12.f });
        barBg.setPosition({ barX, barY });
        barBg.setFillColor(sf::Color(34, 24, 18));
        barBg.setOutlineColor(sf::Color(135, 102, 65));
        barBg.setOutlineThickness(1.f);
        window.draw(barBg);

        float pct = std::clamp(static_cast<float>(val) / 100.f, 0.f, 1.f);
        if (pct > 0.f)
        {
            sf::RectangleShape barFill({ (barW - 2.f) * pct, 10.f });
            barFill.setPosition({ barX + 1.f, barY + 1.f });
            barFill.setFillColor(fillCol);
            window.draw(barFill);
        }

        sf::Text valTxt(font);
        valTxt.setString(std::to_string(val) + "%");
        valTxt.setCharacterSize(13);
        valTxt.setStyle(sf::Text::Bold);
        valTxt.setFillColor(sf::Color(255, 232, 150));
        valTxt.setPosition({ barX + barW / 2.f - 14.f, rowY + 22.f });
        window.draw(valTxt);

        sf::RectangleShape plsB(plsR.size);
        plsB.setPosition(plsR.position);
        plsB.setFillColor(sf::Color(86, 60, 40));
        plsB.setOutlineColor(sf::Color(200, 155, 85));
        plsB.setOutlineThickness(1.5f);
        window.draw(plsB);

        sf::Text plsTxt(font);
        plsTxt.setString("+");
        plsTxt.setCharacterSize(18);
        plsTxt.setFillColor(sf::Color::White);
        plsTxt.setPosition({ plsR.position.x + 9.f, plsR.position.y + 2.f });
        window.draw(plsTxt);
    };

    drawVolumeSlider("Звуковые эффекты:", settings.soundVolume, winY + 75.f, getSettingsSoundMinusRect(), getSettingsSoundPlusRect(), sf::Color(115, 215, 130));
    drawVolumeSlider("Фоновая музыка:", settings.musicVolume, winY + 128.f, getSettingsMusicMinusRect(), getSettingsMusicPlusRect(), sf::Color(240, 195, 85));

    // Системная памятка и ссылка на раздел «Управление»
    sf::RectangleShape sysBox({ winW - 56.f, 128.f });
    sysBox.setPosition({ winX + 28.f, winY + 186.f });
    sysBox.setFillColor(sf::Color(44, 31, 22, 235));
    sysBox.setOutlineColor(sf::Color(155, 118, 72));
    sysBox.setOutlineThickness(1.5f);
    window.draw(sysBox);

    sf::Text sysHdr(font);
    sysHdr.setString(toUtf8("БЫСТРЫЕ КЛАВИШИ И ПОДСКАЗКА"));
    sysHdr.setCharacterSize(14);
    sysHdr.setStyle(sf::Text::Bold);
    sysHdr.setFillColor(sf::Color(255, 222, 110));
    sysHdr.setPosition({ winX + 46.f, winY + 198.f });
    window.draw(sysHdr);

    sf::Text sysBody(font);
    sysBody.setString(toUtf8(
        "F5 — быстрое сохранение  •  F11 — полный экран  •  ESC — пауза / закрыть\n\n"
        "Подробное описание всех клавиш, фермерства, стопок и алхимии\n"
        "находится в отдельном разделе «Управление» в меню."));
    sysBody.setCharacterSize(13);
    sysBody.setFillColor(sf::Color(235, 222, 200));
    sysBody.setPosition({ winX + 46.f, winY + 226.f });
    window.draw(sysBody);

    // Кнопка [ НАЗАД ]
    sf::FloatRect backR = getSettingsBackButtonRect();
    sf::RectangleShape backBtn(backR.size);
    backBtn.setPosition(backR.position);
    backBtn.setFillColor(sf::Color(95, 65, 42));
    backBtn.setOutlineColor(sf::Color(225, 180, 90));
    backBtn.setOutlineThickness(2.f);
    window.draw(backBtn);

    sf::Text backTxt(font);
    backTxt.setString(toUtf8("НАЗАД"));
    backTxt.setCharacterSize(16);
    backTxt.setStyle(sf::Text::Bold);
    backTxt.setFillColor(sf::Color(255, 248, 215));
    sf::FloatRect bb = backTxt.getLocalBounds();
    backTxt.setPosition({ backR.position.x + (backR.size.x - bb.size.x) / 2.f - bb.position.x, backR.position.y + 10.f });
    window.draw(backTxt);
}

void MenuUI::drawSavesModal(sf::RenderWindow& window,
    const sf::Font& font,
    const std::vector<SaveSlotInfo>& saveSlots,
    bool isSaveMode,
    int pendingDeleteSlot)
{
    float winW = 580.f;
    float winH = 540.f;
    float winX = (static_cast<float>(window.getView().getSize().x) - winW) / 2.f;
    float winY = (static_cast<float>(window.getView().getSize().y) - winH) / 2.f;

    sf::Vector2i mpos = getMousePos(window);
    float mx = static_cast<float>(mpos.x);
    float my = static_cast<float>(mpos.y);

    // Подложка модального окна (тёплое дерево + золото)
    sf::RectangleShape bg({ winW, winH });
    bg.setPosition({ winX, winY });
    bg.setFillColor(sf::Color(62, 43, 30, 252));
    bg.setOutlineColor(sf::Color(225, 180, 90));
    bg.setOutlineThickness(2.5f);
    window.draw(bg);

    sf::RectangleShape savesInner({ winW - 10.f, winH - 10.f });
    savesInner.setPosition({ winX + 5.f, winY + 5.f });
    savesInner.setFillColor(sf::Color::Transparent);
    savesInner.setOutlineColor(sf::Color(155, 118, 72, 150));
    savesInner.setOutlineThickness(1.f);
    window.draw(savesInner);

    // Заголовок
    sf::Text header(font);
    header.setString(toUtf8(isSaveMode ? "СОХРАНИТЬ ПРОГРЕСС" : "ЗАГРУЗИТЬ ИГРУ"));
    header.setCharacterSize(22);
    header.setFillColor(sf::Color(255, 228, 135));
    header.setStyle(sf::Text::Bold);
    sf::FloatRect hb = header.getLocalBounds();
    header.setPosition({ winX + (winW - hb.size.x) / 2.f - hb.position.x, winY + 18.f });
    window.draw(header);

    // Подзаголовок
    sf::Text sub(font);
    sub.setString(toUtf8(isSaveMode ? "Выберите ячейку для сохранения данных вашей фермы"
                                    : "Выберите ячейку для продолжения игры"));
    sub.setCharacterSize(13);
    sub.setFillColor(sf::Color(220, 200, 175));
    sf::FloatRect sb = sub.getLocalBounds();
    sub.setPosition({ winX + (winW - sb.size.x) / 2.f - sb.position.x, winY + 48.f });
    window.draw(sub);

    sf::RectangleShape line({ winW - 40.f, 1.5f });
    line.setPosition({ winX + 20.f, winY + 72.f });
    line.setFillColor(sf::Color(165, 126, 75));
    window.draw(line);

    // 3 ячейки сохранения
    for (int i = 0; i < 3; i++)
    {
        const SaveSlotInfo& sInfo = (i < static_cast<int>(saveSlots.size())) ? saveSlots[i] : SaveSlotInfo{};
        float slotY = winY + 82.f + i * 116.f;
        float slotW = winW - 40.f;
        float slotH = 98.f;
        float slotX = winX + 20.f;

        sf::RectangleShape card({ slotW, slotH });
        card.setPosition({ slotX, slotY });

        if (sInfo.exists)
        {
            card.setFillColor(sf::Color(48, 34, 24, 242));
            card.setOutlineColor(sf::Color(215, 170, 80));
            card.setOutlineThickness(2.f);
        }
        else
        {
            card.setFillColor(sf::Color(38, 27, 20, 220));
            card.setOutlineColor(sf::Color(135, 102, 68));
            card.setOutlineThickness(1.5f);
        }
        window.draw(card);

        // Текст слота
        sf::Text sTitle(font);
        if (sInfo.exists)
        {
            sTitle.setString(toUtf8("Слот " + std::to_string(i + 1) + ": " + sInfo.farmName + " (День " + std::to_string(sInfo.day) + ")"));
            sTitle.setFillColor(sf::Color(255, 230, 140));
            sTitle.setStyle(sf::Text::Bold);
        }
        else
        {
            sTitle.setString(toUtf8("Слот " + std::to_string(i + 1) + ": [ Пустая ячейка ]"));
            sTitle.setFillColor(sf::Color(145, 140, 135));
            sTitle.setStyle(sf::Text::Regular);
        }
        sTitle.setCharacterSize(15);
        sTitle.setPosition({ slotX + 16.f, slotY + 14.f });
        window.draw(sTitle);

        sf::Text sSub(font);
        if (sInfo.exists)
        {
            sSub.setString(toUtf8("Время: " + sInfo.timeStr + "  •  Золото: " + std::to_string(sInfo.gold) + " G\nСохранено: " + sInfo.timestamp));
            sSub.setFillColor(sf::Color(175, 215, 185));
        }
        else
        {
            sSub.setString(toUtf8("Свободно для записи игрового прогресса"));
            sSub.setFillColor(sf::Color(115, 110, 105));
        }
        sSub.setCharacterSize(12);
        sSub.setPosition({ slotX + 16.f, slotY + 40.f });
        window.draw(sSub);

        // Кнопки справа в карточке
        if (sInfo.exists)
        {
            // Главная кнопка действия (Сохранить или Загрузить)
            sf::FloatRect b1R = getSavesActionBtnRect(i);
            bool hov1 = b1R.contains({ mx, my });
            sf::RectangleShape b1(b1R.size);
            b1.setPosition(b1R.position);
            if (isSaveMode)
            {
                b1.setFillColor(hov1 ? sf::Color(160, 110, 45) : sf::Color(125, 80, 30));
                b1.setOutlineColor(sf::Color(255, 205, 100));
            }
            else
            {
                b1.setFillColor(hov1 ? sf::Color(55, 130, 55) : sf::Color(40, 95, 40));
                b1.setOutlineColor(sf::Color(140, 255, 140));
            }
            b1.setOutlineThickness(1.5f);
            window.draw(b1);

            sf::Text b1Txt(font);
            b1Txt.setString(toUtf8(isSaveMode ? "Записать" : "Загрузить"));
            b1Txt.setCharacterSize(14);
            b1Txt.setFillColor(sf::Color::White);
            sf::FloatRect b1b = b1Txt.getLocalBounds();
            b1Txt.setPosition({ b1R.position.x + (b1R.size.x - b1b.size.x) / 2.f, b1R.position.y + 8.f });
            window.draw(b1Txt);

            // Кнопка [Удалить]
            sf::FloatRect delR = getSavesDeleteBtnRect(i);
            bool isPending = (pendingDeleteSlot == (i + 1));
            bool hovDel = delR.contains({ mx, my });

            sf::RectangleShape delBtn(delR.size);
            delBtn.setPosition(delR.position);
            delBtn.setFillColor(isPending ? sf::Color(200, 40, 40) : (hovDel ? sf::Color(145, 40, 40) : sf::Color(100, 30, 30)));
            delBtn.setOutlineColor(sf::Color(240, 100, 100));
            delBtn.setOutlineThickness(isPending ? 2.f : 1.5f);
            window.draw(delBtn);

            sf::Text delTxt(font);
            delTxt.setString(toUtf8(isPending ? "Точно?" : "Удалить"));
            delTxt.setCharacterSize(13);
            delTxt.setFillColor(sf::Color(255, 235, 235));
            sf::FloatRect db = delTxt.getLocalBounds();
            delTxt.setPosition({ delR.position.x + (delR.size.x - db.size.x) / 2.f, delR.position.y + 9.f });
            window.draw(delTxt);
        }
        else
        {
            // Пустой слот
            if (isSaveMode)
            {
                sf::FloatRect bR = getSavesEmptyBtnRect(i);
                bool hov = bR.contains({ mx, my });
                sf::RectangleShape b(bR.size);
                b.setPosition(bR.position);
                b.setFillColor(hov ? sf::Color(55, 130, 55) : sf::Color(40, 95, 40));
                b.setOutlineColor(sf::Color(140, 255, 140));
                b.setOutlineThickness(1.5f);
                window.draw(b);

                sf::Text bTxt(font);
                bTxt.setString(toUtf8("Сохранить"));
                bTxt.setCharacterSize(14);
                bTxt.setFillColor(sf::Color::White);
                sf::FloatRect bb = bTxt.getLocalBounds();
                bTxt.setPosition({ bR.position.x + (bR.size.x - bb.size.x) / 2.f, bR.position.y + 8.f });
                window.draw(bTxt);
            }
            else
            {
                sf::Text emptyTxt(font);
                emptyTxt.setString(toUtf8("Пусто"));
                emptyTxt.setCharacterSize(14);
                emptyTxt.setFillColor(sf::Color(120, 115, 110));
                emptyTxt.setPosition({ slotX + slotW - 80.f, slotY + (slotH - 18.f) / 2.f });
                window.draw(emptyTxt);
            }
        }
    }

    // Кнопка [ НАЗАД ]
    sf::FloatRect backR = getSavesBackButtonRect();
    bool hovBack = backR.contains({ mx, my });
    sf::RectangleShape backBtn(backR.size);
    backBtn.setPosition(backR.position);
    backBtn.setFillColor(hovBack ? sf::Color(85, 60, 40) : sf::Color(65, 45, 30));
    backBtn.setOutlineColor(hovBack ? sf::Color(255, 215, 120) : sf::Color(215, 170, 80));
    backBtn.setOutlineThickness(2.f);
    window.draw(backBtn);

    sf::Text backTxt(font);
    backTxt.setString(toUtf8("НАЗАД"));
    backTxt.setCharacterSize(16);
    backTxt.setFillColor(sf::Color(255, 255, 220));
    sf::FloatRect bb = backTxt.getLocalBounds();
    backTxt.setPosition({ backR.position.x + (backR.size.x - bb.size.x) / 2.f, backR.position.y + 9.f });
    window.draw(backTxt);
}

void MenuUI::drawAboutModal(sf::RenderWindow& window,
    const sf::Font& font,
    int hoveredButton)
{
    float winX = 150.f;
    float winY = 120.f;
    float winW = 660.f;
    float winH = 540.f;

    sf::RectangleShape bg({ winW, winH });
    bg.setPosition({ winX, winY });
    bg.setFillColor(sf::Color(62, 43, 30, 250));
    bg.setOutlineColor(sf::Color(225, 180, 90));
    bg.setOutlineThickness(2.5f);
    window.draw(bg);

    sf::RectangleShape inner({ winW - 10.f, winH - 10.f });
    inner.setPosition({ winX + 5.f, winY + 5.f });
    inner.setFillColor(sf::Color::Transparent);
    inner.setOutlineColor(sf::Color(155, 118, 72, 150));
    inner.setOutlineThickness(1.f);
    window.draw(inner);

    sf::Text header(font);
    header.setString(toUtf8("ОБ ИГРЕ"));
    header.setCharacterSize(23);
    header.setFillColor(sf::Color(255, 228, 135));
    header.setStyle(sf::Text::Bold);
    sf::FloatRect hb = header.getLocalBounds();
    header.setPosition({ winX + (winW - hb.size.x) / 2.f - hb.position.x, winY + 18.f });
    window.draw(header);

    sf::RectangleShape line({ winW - 44.f, 1.5f });
    line.setPosition({ winX + 22.f, winY + 54.f });
    line.setFillColor(sf::Color(165, 126, 75));
    window.draw(line);

    sf::Text subHeader(font);
    subHeader.setString(toUtf8("Alchemy Farm — уютный симулятор фермы и алхимии"));
    subHeader.setCharacterSize(17);
    subHeader.setStyle(sf::Text::Bold);
    subHeader.setFillColor(sf::Color(255, 218, 110));
    sf::FloatRect shb = subHeader.getLocalBounds();
    subHeader.setPosition({ winX + (winW - shb.size.x) / 2.f - shb.position.x, winY + 68.f });
    window.draw(subHeader);

    sf::Text introTxt(font);
    introTxt.setString(toUtf8(
        "Обустраивайте старую алхимическую усадьбу в своём темпе:\n"
        "взращивайте ягоды и целебную ромашку, ухаживайте за участком,\n"
        "перемалывайте травы в ступке и варите эликсиры в волшебном котле."));
    introTxt.setCharacterSize(14);
    introTxt.setFillColor(sf::Color(242, 232, 214));
    sf::FloatRect itb = introTxt.getLocalBounds();
    introTxt.setPosition({ winX + (winW - itb.size.x) / 2.f - itb.position.x, winY + 102.f });
    window.draw(introTxt);

    sf::RectangleShape featBox({ winW - 56.f, 252.f });
    featBox.setPosition({ winX + 28.f, winY + 178.f });
    featBox.setFillColor(sf::Color(44, 31, 22, 235));
    featBox.setOutlineColor(sf::Color(155, 118, 72));
    featBox.setOutlineThickness(1.5f);
    window.draw(featBox);

    sf::Text featHdr(font);
    featHdr.setString(toUtf8("ЧТО ЖДЁТ ВАС В ИГРЕ:"));
    featHdr.setCharacterSize(15);
    featHdr.setStyle(sf::Text::Bold);
    featHdr.setFillColor(sf::Color(255, 220, 120));
    featHdr.setPosition({ winX + 48.f, winY + 190.f });
    window.draw(featHdr);

    const std::vector<std::string> features = {
        "• Фермерство и погода: грядки, лейка с пополнением у пруда и тёплый дождь.",
        "• Навыки и качество: развивайте Травничество, Собирательство и Алхимию (0-10 ур.),",
        "  чтобы чаще находить Серебряный и Золотой урожай и экономить силы.",
        "• Алхимическая мастерская: каменная ступка для помола порошков и котел для зелий",
        "  с шансом на двойную варку и усиление качества.",
        "• Жизнь усадьбы: доска заказов жителей, лавка припасов, ночной ящик сбыта,",
        "  подробная карта мира, мини-радар, сундуки и 3 слота сохранений."
    };

    float fy = winY + 220.f;
    for (const auto& f : features)
    {
        sf::Text ft(font);
        ft.setString(toUtf8(f));
        ft.setCharacterSize(13);
        ft.setFillColor(sf::Color(236, 224, 205));
        ft.setPosition({ winX + 48.f, fy });
        window.draw(ft);
        fy += 28.f;
    }

    sf::Text verTxt(font);
    verTxt.setString(toUtf8("Версия: 2.2.0 dev  •  Разработчик: KotikHun  •  C++20 & SFML 3"));
    verTxt.setCharacterSize(13);
    verTxt.setFillColor(sf::Color(185, 232, 195));
    sf::FloatRect vb = verTxt.getLocalBounds();
    verTxt.setPosition({ winX + (winW - vb.size.x) / 2.f - vb.position.x, winY + 446.f });
    window.draw(verTxt);

    // Кнопка [ НАЗАД ]
    sf::FloatRect backR = getAboutBackButtonRect();
    sf::RectangleShape backBtn(backR.size);
    backBtn.setPosition(backR.position);
    backBtn.setFillColor(hoveredButton == 0 ? sf::Color(115, 80, 48) : sf::Color(86, 60, 40));
    backBtn.setOutlineColor(hoveredButton == 0 ? sf::Color(255, 222, 95) : sf::Color(215, 170, 80));
    backBtn.setOutlineThickness(2.f);
    window.draw(backBtn);

    sf::Text backTxt(font);
    backTxt.setString(toUtf8("НАЗАД"));
    backTxt.setCharacterSize(16);
    backTxt.setStyle(sf::Text::Bold);
    backTxt.setFillColor(sf::Color(255, 248, 220));
    sf::FloatRect bb = backTxt.getLocalBounds();
    backTxt.setPosition({ backR.position.x + (backR.size.x - bb.size.x) / 2.f - bb.position.x, backR.position.y + 10.f });
    window.draw(backTxt);
}

void MenuUI::drawControlsModal(sf::RenderWindow& window,
    const sf::Font& font,
    int hoveredButton)
{
    float winX = 70.f;
    float winY = 65.f;
    float winW = 820.f;
    float winH = 665.f;

    sf::RectangleShape bg({ winW, winH });
    bg.setPosition({ winX, winY });
    bg.setFillColor(sf::Color(62, 43, 30, 252));
    bg.setOutlineColor(sf::Color(225, 180, 90));
    bg.setOutlineThickness(2.5f);
    window.draw(bg);

    sf::RectangleShape inner({ winW - 10.f, winH - 10.f });
    inner.setPosition({ winX + 5.f, winY + 5.f });
    inner.setFillColor(sf::Color::Transparent);
    inner.setOutlineColor(sf::Color(155, 118, 72, 150));
    inner.setOutlineThickness(1.f);
    window.draw(inner);

    sf::Text header(font);
    header.setString(toUtf8("УПРАВЛЕНИЕ И КАК ИГРАТЬ"));
    header.setCharacterSize(22);
    header.setFillColor(sf::Color(255, 228, 135));
    header.setStyle(sf::Text::Bold);
    sf::FloatRect hb = header.getLocalBounds();
    header.setPosition({ winX + (winW - hb.size.x) / 2.f - hb.position.x, winY + 16.f });
    window.draw(header);

    sf::RectangleShape line({ winW - 44.f, 1.5f });
    line.setPosition({ winX + 22.f, winY + 50.f });
    line.setFillColor(sf::Color(165, 126, 75));
    window.draw(line);

    struct GuideEntry {
        std::string key;
        std::string text;
    };
    struct GuideCard {
        std::string title;
        sf::Color accent;
        std::vector<GuideEntry> entries;
    };

    const GuideCard cards[4] = {
        {
            "1. Движение, мир и ферма",
            sf::Color(125, 225, 135),
            {
                { "WASD / Стрелки", "Ходить по усадьбе и дому" },
                { "E / ЛКМ", "Работать инструментом на грядках и в лесу" },
                { "E (у объектов)", "Дверь, сундук, ящик сбыта, кровать, доска" },
                { "E (у пруда)", "Наполнить лейку (12 порций) или флакон" },
                { "M / N / Колесо", "Карта мира (M), мини-карта (N), зум" }
            }
        },
        {
            "2. Хотбар, еда и перестановка",
            sf::Color(255, 215, 105),
            {
                { "1 - 9 / ЛКМ", "Выбрать предмет в нижней панели" },
                { "ПКМ (в мире)", "Съесть ягоду или выпить готовое зелье" },
                { "Q", "Выбросить 1 предмет из руки на землю" },
                { "ЛКМ x3 (инстр.)", "Забрать сундук или мебель (кирка/топор)" },
                { "E / ЛКМ по сетке", "Установить сундук или мебель на клетку" }
            }
        },
        {
            "3. Рюкзак, сундуки и стопки",
            sf::Color(145, 215, 255),
            {
                { "I / Tab", "Открыть рюкзак, крафт, дневник и навыки" },
                { "Дв. клик / Shift", "Быстро переложить вещь в сундук / сумку" },
                { "Клик ПКМ / Ctrl", "Разделить стопку пополам (держится у мыши)" },
                { "ПКМ (несёшь)", "Положить ровно 1 шт. в ячейку под мышкой" },
                { "Удержать ПКМ", "Посмотреть подробную карточку предмета" }
            }
        },
        {
            "4. Алхимия, деньги и сон",
            sf::Color(205, 155, 255),
            {
                { "Ступка [E]", "Перемолоть травы в порошки (2 к 1)" },
                { "Котёл [E] / [R]", "Сварить эликсиры (R — книга рецептов)" },
                { "Ящик сбыта", "Сложите урожай и зелья на продажу перед сном" },
                { "Кровать [E]", "Сон до утра и подведение выручки (до 02:00)" },
                { "F5 / F11 / ESC", "Быстрое сохр., полный экран, пауза" }
            }
        }
    };

    float cardW = 376.f;
    float cardH = 216.f;
    float gapX = 20.f;
    float gapY = 16.f;
    float startX = winX + 24.f;
    float startY = winY + 64.f;

    for (int ci = 0; ci < 4; ++ci)
    {
        int col = ci % 2;
        int row = ci / 2;
        float cx = startX + col * (cardW + gapX);
        float cy = startY + row * (cardH + gapY);

        sf::RectangleShape card({ cardW, cardH });
        card.setPosition({ cx, cy });
        card.setFillColor(sf::Color(44, 31, 22, 238));
        card.setOutlineColor(sf::Color(155, 118, 72));
        card.setOutlineThickness(1.5f);
        window.draw(card);

        sf::Text cTitle(font);
        cTitle.setString(toUtf8(cards[ci].title));
        cTitle.setCharacterSize(15);
        cTitle.setStyle(sf::Text::Bold);
        cTitle.setFillColor(cards[ci].accent);
        cTitle.setPosition({ cx + 14.f, cy + 10.f });
        window.draw(cTitle);

        sf::RectangleShape cLine({ cardW - 28.f, 1.f });
        cLine.setPosition({ cx + 14.f, cy + 34.f });
        cLine.setFillColor(sf::Color(135, 102, 65, 160));
        window.draw(cLine);

        float ey = cy + 44.f;
        for (const auto& e : cards[ci].entries)
        {
            sf::RectangleShape badge({ 112.f, 24.f });
            badge.setPosition({ cx + 12.f, ey });
            badge.setFillColor(sf::Color(78, 56, 39));
            badge.setOutlineColor(sf::Color(195, 150, 82));
            badge.setOutlineThickness(1.1f);
            window.draw(badge);

            sf::Text kTxt(font);
            kTxt.setString(toUtf8(e.key));
            kTxt.setCharacterSize(10);
            kTxt.setStyle(sf::Text::Bold);
            kTxt.setFillColor(sf::Color(255, 228, 130));
            sf::FloatRect kb = kTxt.getLocalBounds();
            kTxt.setPosition({ cx + 12.f + (112.f - kb.size.x) / 2.f - kb.position.x, ey + 6.f });
            window.draw(kTxt);

            sf::Text dTxt(font);
            dTxt.setString(toUtf8(e.text));
            dTxt.setCharacterSize(11);
            dTxt.setFillColor(sf::Color(238, 226, 206));
            dTxt.setPosition({ cx + 132.f, ey + 5.f });
            window.draw(dTxt);

            ey += 33.f;
        }
    }

    // Нижняя памятка «Как начать день»
    float tipY = startY + 2 * (cardH + gapY) - 2.f;
    sf::RectangleShape tipBox({ winW - 48.f, 72.f });
    tipBox.setPosition({ startX, tipY });
    tipBox.setFillColor(sf::Color(50, 36, 25, 240));
    tipBox.setOutlineColor(sf::Color(195, 150, 80, 180));
    tipBox.setOutlineThickness(1.4f);
    window.draw(tipBox);

    sf::Text tipTitle(font);
    tipTitle.setString(toUtf8("КАК НАЧАТЬ ИГРУ ПРОСТЫМИ ШАГАМИ:"));
    tipTitle.setCharacterSize(13);
    tipTitle.setStyle(sf::Text::Bold);
    tipTitle.setFillColor(sf::Color(255, 222, 110));
    tipTitle.setPosition({ startX + 16.f, tipY + 10.f });
    window.draw(tipTitle);

    sf::Text tipBody(font);
    tipBody.setString(toUtf8(
        "1) Взрыхлите заросшие грядки в открытом огороде мотыгой (через 5 дней простоя зарастают) -> посадите семена -> полейте [E].\n"
        "2) Собирайте урожай и заказы на доске; перед сном кладите лишнее на продажу в ящик сбыта и спите до 02:00."));
    tipBody.setCharacterSize(12);
    tipBody.setFillColor(sf::Color(236, 224, 204));
    tipBody.setPosition({ startX + 16.f, tipY + 32.f });
    window.draw(tipBody);

    // Кнопка [ НАЗАД ]
    sf::FloatRect backR = getControlsBackButtonRect();
    sf::RectangleShape backBtn(backR.size);
    backBtn.setPosition(backR.position);
    backBtn.setFillColor(hoveredButton == 0 ? sf::Color(115, 80, 48) : sf::Color(86, 60, 40));
    backBtn.setOutlineColor(hoveredButton == 0 ? sf::Color(255, 222, 95) : sf::Color(215, 170, 80));
    backBtn.setOutlineThickness(2.f);
    window.draw(backBtn);

    sf::Text backTxt(font);
    backTxt.setString(toUtf8("НАЗАД"));
    backTxt.setCharacterSize(16);
    backTxt.setStyle(sf::Text::Bold);
    backTxt.setFillColor(sf::Color(255, 248, 220));
    sf::FloatRect bb = backTxt.getLocalBounds();
    backTxt.setPosition({ backR.position.x + (backR.size.x - bb.size.x) / 2.f - bb.position.x, backR.position.y + 10.f });
    window.draw(backTxt);
}

// ============================================
// ЭКРАН НОЧНОГО ОТЧЁТА О ПРОДАЖАХ И СНЕ
// ============================================

