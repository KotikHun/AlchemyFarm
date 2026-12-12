#include "ui/SleepReportUI.hpp"
#include "ui/UI.hpp"
#include <cmath>
#include <algorithm>

sf::FloatRect SleepReportUI::getNextButtonRect()
{
    return sf::FloatRect({ 320.f, 614.f }, { 320.f, 48.f });
}

void SleepReportUI::draw(sf::RenderWindow& window,
                         const sf::Font& font,
                         const UI& ui,
                         const SleepReport& report,
                         float animTime,
                         bool isNextHovered)
{
    float winW = static_cast<float>(window.getView().getSize().x);
    float winH = static_cast<float>(window.getView().getSize().y);

    // 1. Ночной градиентный фон со звёздами
    sf::VertexArray nightSky(sf::PrimitiveType::TriangleStrip, 4);
    nightSky[0].position = { 0.f, 0.f };
    nightSky[0].color = sf::Color(8, 10, 20);
    nightSky[1].position = { winW, 0.f };
    nightSky[1].color = sf::Color(14, 12, 28);
    nightSky[2].position = { 0.f, winH };
    nightSky[2].color = sf::Color(18, 16, 32);
    nightSky[3].position = { winW, winH };
    nightSky[3].color = sf::Color(26, 20, 36);
    window.draw(nightSky);

    // Мерцающие звёзды на фоне
    for (int i = 0; i < 30; i++)
    {
        float sx = std::fmod((i * 137.f + 53.f), winW);
        float sy = std::fmod((i * 93.f + 31.f), winH);
        float starAlpha = 100.f + 80.f * std::sin(animTime * 2.f + i * 1.5f);
        sf::CircleShape star(1.5f);
        star.setPosition({ sx, sy });
        star.setFillColor(sf::Color(230, 240, 255, static_cast<std::uint8_t>(starAlpha)));
        window.draw(star);
    }

    // Луна в верхнем правом углу
    sf::CircleShape moon(28.f);
    moon.setPosition({ winW - 90.f, 35.f });
    moon.setFillColor(sf::Color(255, 245, 200, 220));
    window.draw(moon);

    sf::CircleShape moonShadow(25.f);
    moonShadow.setPosition({ winW - 80.f, 31.f });
    moonShadow.setFillColor(sf::Color(10, 11, 22));
    window.draw(moonShadow);

    // 2. Центральная панель отчёта (тёплый древесно-золотой стиль, увеличенный размер)
    float panelW = 700.f;
    float panelH = 595.f;
    float panelX = (winW - panelW) / 2.f;
    float panelY = 85.f;

    sf::RectangleShape panelBg({ panelW, panelH });
    panelBg.setPosition({ panelX, panelY });
    panelBg.setFillColor(sf::Color(52, 37, 27, 250));
    panelBg.setOutlineColor(sf::Color(225, 180, 90));
    panelBg.setOutlineThickness(2.5f);
    window.draw(panelBg);

    sf::RectangleShape innerBorder({ panelW - 10.f, panelH - 10.f });
    innerBorder.setPosition({ panelX + 5.f, panelY + 5.f });
    innerBorder.setFillColor(sf::Color::Transparent);
    innerBorder.setOutlineColor(sf::Color(155, 116, 70, 150));
    innerBorder.setOutlineThickness(1.2f);
    window.draw(innerBorder);

    // Заголовок
    sf::Text mainTitle(font);
    if (report.fullRest)
    {
        mainTitle.setString(toUtf8("СПОКОЙНОЙ НОЧИ..."));
        mainTitle.setFillColor(sf::Color(255, 226, 130));
    }
    else
    {
        mainTitle.setString(toUtf8("ПОТЕРЯ СОЗНАНИЯ В 02:00..."));
        mainTitle.setFillColor(sf::Color(255, 120, 120));
    }
    mainTitle.setCharacterSize(26);
    mainTitle.setStyle(sf::Text::Bold);
    sf::FloatRect mtb = mainTitle.getLocalBounds();
    mainTitle.setPosition({ panelX + (panelW - mtb.size.x) / 2.f - mtb.position.x, panelY + 18.f });
    window.draw(mainTitle);

    sf::Text subTitle(font);
    if (report.fullRest)
    {
        subTitle.setString(toUtf8("День " + std::to_string(report.dayNumber) + " завершён — Итоги отправки товаров"));
        subTitle.setFillColor(sf::Color(200, 232, 200));
    }
    else
    {
        subTitle.setString(toUtf8("Вас нашли без сил и доставили в кровать. Восстановлено 50% энергии."));
        subTitle.setFillColor(sf::Color(245, 190, 190));
    }
    subTitle.setCharacterSize(14);
    sf::FloatRect stb = subTitle.getLocalBounds();
    subTitle.setPosition({ panelX + (panelW - stb.size.x) / 2.f - stb.position.x, panelY + 54.f });
    window.draw(subTitle);

    sf::RectangleShape divLine({ panelW - 44.f, 1.5f });
    divLine.setPosition({ panelX + 22.f, panelY + 82.f });
    divLine.setFillColor(sf::Color(150, 112, 68));
    window.draw(divLine);

    // 3. Список проданных товаров
    float listY = panelY + 96.f;
    float listH = 345.f;

    sf::RectangleShape listBg({ panelW - 44.f, listH });
    listBg.setPosition({ panelX + 22.f, listY });
    listBg.setFillColor(sf::Color(38, 27, 20, 235));
    listBg.setOutlineColor(sf::Color(145, 108, 68));
    listBg.setOutlineThickness(1.4f);
    window.draw(listBg);

    if (report.soldItems.empty())
    {
        sf::Text emptyTxt(font);
        emptyTxt.setString(toUtf8("В ящик сбыта за сегодня ничего не отправлено.\nСкладывайте урожай, древесину, камни и зелья\nв деревянный ящик сбыта у дома перед сном!"));
        emptyTxt.setCharacterSize(15);
        emptyTxt.setFillColor(sf::Color(220, 208, 190));
        sf::FloatRect etb = emptyTxt.getLocalBounds();
        emptyTxt.setPosition({ panelX + (panelW - etb.size.x) / 2.f - etb.position.x, listY + 110.f });
        window.draw(emptyTxt);

        sf::Text zeroEarned(font);
        zeroEarned.setString(toUtf8("Выручка: 0 G"));
        zeroEarned.setCharacterSize(17);
        zeroEarned.setStyle(sf::Text::Bold);
        zeroEarned.setFillColor(sf::Color(255, 218, 95));
        sf::FloatRect ztb = zeroEarned.getLocalBounds();
        zeroEarned.setPosition({ panelX + (panelW - ztb.size.x) / 2.f - ztb.position.x, listY + 210.f });
        window.draw(zeroEarned);
    }
    else
    {
        float itemRowY = listY + 10.f;
        int maxShown = std::min(8, static_cast<int>(report.soldItems.size()));

        for (int i = 0; i < maxShown; i++)
        {
            const auto& item = report.soldItems[i];

            sf::RectangleShape rowBg({ panelW - 64.f, 36.f });
            rowBg.setPosition({ panelX + 32.f, itemRowY });
            rowBg.setFillColor(i % 2 == 0 ? sf::Color(60, 43, 31, 180) : sf::Color(50, 36, 26, 180));
            window.draw(rowBg);

            // Иконка предмета
            ui.drawItemIcon(window, panelX + 36.f, itemRowY - 6.f, Item{ item.id, item.count, item.quality });

            // Название, качество и количество
            std::string qLabel;
            sf::Color nameCol(255, 245, 225);
            if (item.quality == ItemQuality::Silver)
            {
                qLabel = " [Сер.]";
                nameCol = sf::Color(200, 232, 255);
            }
            else if (item.quality == ItemQuality::Gold)
            {
                qLabel = " [Зол.]";
                nameCol = sf::Color(255, 225, 100);
            }

            sf::Text nameTxt(font);
            nameTxt.setString(toUtf8(item.name + qLabel + "  x" + std::to_string(item.count)));
            nameTxt.setCharacterSize(15);
            nameTxt.setFillColor(nameCol);
            nameTxt.setPosition({ panelX + 86.f, itemRowY + 8.f });
            window.draw(nameTxt);

            // Формула цены: "15g x 3 = "
            sf::Text formulaTxt(font);
            formulaTxt.setString(toUtf8(std::to_string(item.priceEach) + "g x " + std::to_string(item.count) + " ="));
            formulaTxt.setCharacterSize(14);
            formulaTxt.setFillColor(sf::Color(200, 188, 170));
            formulaTxt.setPosition({ panelX + 415.f, itemRowY + 9.f });
            window.draw(formulaTxt);

            // Сумма
            sf::Text totalTxt(font);
            totalTxt.setString("+" + std::to_string(item.totalPrice) + " G");
            totalTxt.setCharacterSize(16);
            totalTxt.setFillColor(sf::Color(145, 250, 145));
            totalTxt.setStyle(sf::Text::Bold);
            totalTxt.setPosition({ panelX + 555.f, itemRowY + 7.f });
            window.draw(totalTxt);

            itemRowY += 39.f;
        }

        if (report.soldItems.size() > 8)
        {
            sf::Text moreTxt(font);
            moreTxt.setString(toUtf8("... и ещё " + std::to_string(report.soldItems.size() - 8) + " позиций в списке"));
            moreTxt.setCharacterSize(13);
            moreTxt.setFillColor(sf::Color(215, 198, 175));
            moreTxt.setPosition({ panelX + 86.f, itemRowY + 2.f });
            window.draw(moreTxt);
        }
    }

    // 4. Блок итогов и баланса
    sf::Text earnSum(font);
    earnSum.setString(toUtf8("Итого за ночь: +" + std::to_string(report.totalEarned) + " G"));
    earnSum.setCharacterSize(19);
    earnSum.setFillColor(sf::Color(255, 225, 95));
    earnSum.setStyle(sf::Text::Bold);
    earnSum.setPosition({ panelX + 36.f, panelY + listH + 114.f });
    window.draw(earnSum);

    sf::Text walletSum(font);
    walletSum.setString(toUtf8("Кошелек: " + std::to_string(report.currentGold) + " G"));
    walletSum.setCharacterSize(18);
    walletSum.setFillColor(sf::Color(255, 248, 225));
    sf::FloatRect wsb = walletSum.getLocalBounds();
    walletSum.setPosition({ panelX + panelW - wsb.size.x - 36.f - wsb.position.x, panelY + listH + 115.f });
    window.draw(walletSum);

    // 5. Кнопка "ПРОСНУТЬСЯ (ДАЛЕЕ)"
    sf::FloatRect nextRect = getNextButtonRect();
    sf::RectangleShape nextBtn({ nextRect.size.x, nextRect.size.y });
    nextBtn.setPosition({ nextRect.position.x, nextRect.position.y });

    if (isNextHovered)
    {
        nextBtn.setFillColor(sf::Color(115, 80, 48));
        nextBtn.setOutlineColor(sf::Color(255, 225, 90));
        nextBtn.setOutlineThickness(2.5f);
    }
    else
    {
        nextBtn.setFillColor(sf::Color(76, 52, 34));
        nextBtn.setOutlineColor(sf::Color(200, 152, 80));
        nextBtn.setOutlineThickness(2.f);
    }
    window.draw(nextBtn);

    sf::Text nextTxt(font);
    nextTxt.setString(toUtf8("ПРОСНУТЬСЯ (ДАЛЕЕ)"));
    nextTxt.setCharacterSize(17);
    nextTxt.setStyle(sf::Text::Bold);
    nextTxt.setFillColor(isNextHovered ? sf::Color(255, 255, 230) : sf::Color(245, 228, 195));
    sf::FloatRect ntb = nextTxt.getLocalBounds();
    nextTxt.setPosition({ nextRect.position.x + (nextRect.size.x - ntb.size.x) / 2.f - ntb.position.x, nextRect.position.y + 13.f });
    window.draw(nextTxt);

    sf::Text keyHint(font);
    keyHint.setString(toUtf8("(Нажмите ПРОБЕЛ, ENTER или [E])"));
    keyHint.setCharacterSize(12);
    keyHint.setFillColor(sf::Color(205, 195, 180, 200));
    sf::FloatRect khb = keyHint.getLocalBounds();
    keyHint.setPosition({ (winW - khb.size.x) / 2.f - khb.position.x, nextRect.position.y + nextRect.size.y + 6.f });
    window.draw(keyHint);
}
