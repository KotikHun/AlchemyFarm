#include "world/HouseRenderer.hpp"
#include <iostream>

HouseRenderer::HouseRenderer()
{
    if (exteriorTexture.loadFromFile("assets/sprites/house_pack5_var1_clean.png"))
    {
        exteriorSprite = std::make_unique<sf::Sprite>(exteriorTexture);
        exteriorSprite->setOrigin({ 72.f, 144.f });
        exteriorSprite->setScale({ 2.0f, 2.0f });
    }
    else
    {
        std::cerr << "HouseRenderer: failed to load house_pack5_var1_clean.png" << std::endl;
    }

    if (floorTexture.loadFromFile("assets/sprites/interior_floor_stardew.png") ||
        floorTexture.loadFromFile("assets/sprites/interior_floor_dark.png"))
    {
        floorTexture.setRepeated(true);
        floorSprite = std::make_unique<sf::Sprite>(floorTexture);
        floorSprite->setScale({ 1.5f, 1.5f });
        floorSprite->setTextureRect(sf::IntRect({ 0, 0 },
            { static_cast<int>(House::ROOM_W / 1.5f), static_cast<int>(House::ROOM_H / 1.5f) }));
        floorSprite->setPosition({ House::ROOM_X, House::ROOM_Y });
    }
    else
    {
        std::cerr << "HouseRenderer: failed to load floor texture" << std::endl;
    }

    if (wallTexture.loadFromFile("assets/sprites/interior_wall_stardew.png"))
    {
        wallTexture.setRepeated(true);
        wallSprite = std::make_unique<sf::Sprite>(wallTexture);
        wallSprite->setTextureRect(sf::IntRect({ 0, 0 }, { static_cast<int>(House::ROOM_W), 90 }));
        wallSprite->setPosition({ House::ROOM_X, House::ROOM_Y - 90.f });
    }
    else
    {
        std::cerr << "HouseRenderer: failed to load interior_wall_stardew.png" << std::endl;
    }
}

void HouseRenderer::drawExterior(sf::RenderWindow& window, const House& house)
{
    if (exteriorSprite)
    {
        exteriorSprite->setPosition(house.exteriorPos);
        window.draw(*exteriorSprite);
    }
}

void HouseRenderer::drawInterior(sf::RenderWindow& window, const House& house)
{
    const sf::Color cMahogany(137, 69, 51);
    const sf::Color cGold(249, 161, 55);
    const sf::Color cAmber(224, 123, 40);

    if (wallSprite)
    {
        window.draw(*wallSprite);
    }
    else
    {
        sf::RectangleShape fallbackWall({ House::ROOM_W, 90.f });
        fallbackWall.setPosition({ House::ROOM_X, House::ROOM_Y - 90.f });
        fallbackWall.setFillColor(sf::Color(228, 164, 86));
        window.draw(fallbackWall);
    }

    struct FrameRing { float outD; float inD; float thick; sf::Color col; };
    const FrameRing rings[4] = {
        { 10.f, 8.f, 2.f, cMahogany },
        {  8.f, 6.f, 2.f, cAmber    },
        {  6.f, 4.f, 2.f, cGold     },
        {  4.f, 0.f, 4.f, cMahogany }
    };
    const float topY0 = House::ROOM_Y - 90.f;
    const float totalH = House::ROOM_H + 90.f;
    for (int i = 0; i < 4; ++i)
    {
        const auto& r = rings[i];
        sf::RectangleShape topBar({ House::ROOM_W + 2.f * r.outD, r.thick });
        topBar.setPosition({ House::ROOM_X - r.outD, topY0 - r.outD });
        topBar.setFillColor(r.col);
        window.draw(topBar);

        sf::RectangleShape leftBar({ r.thick, totalH + 2.f * r.outD });
        leftBar.setPosition({ House::ROOM_X - r.outD, topY0 - r.outD });
        leftBar.setFillColor(r.col);
        window.draw(leftBar);

        sf::RectangleShape rightBar({ r.thick, totalH + 2.f * r.outD });
        rightBar.setPosition({ House::ROOM_X + House::ROOM_W + r.inD, topY0 - r.outD });
        rightBar.setFillColor(r.col);
        window.draw(rightBar);
    }

    if (floorSprite)
    {
        window.draw(*floorSprite);
    }
    else
    {
        sf::RectangleShape fallbackFloor({ House::ROOM_W, House::ROOM_H });
        fallbackFloor.setPosition({ House::ROOM_X, House::ROOM_Y });
        fallbackFloor.setFillColor(sf::Color(45, 30, 20));
        window.draw(fallbackFloor);
    }

    float doorLeft = house.exitDoorPos.x - 27.f;
    float doorRight = house.exitDoorPos.x + 27.f;
    for (int i = 0; i < 4; ++i)
    {
        const auto& r = rings[i];
        float sx = House::ROOM_X - r.outD;
        sf::RectangleShape botLeft({ doorLeft - sx, r.thick });
        botLeft.setPosition({ sx, House::ROOM_Y + House::ROOM_H + r.inD });
        botLeft.setFillColor(r.col);
        window.draw(botLeft);

        sf::RectangleShape botRight({ (House::ROOM_X + House::ROOM_W + r.outD) - doorRight, r.thick });
        botRight.setPosition({ doorRight, House::ROOM_Y + House::ROOM_H + r.inD });
        botRight.setFillColor(r.col);
        window.draw(botRight);
    }

    sf::RectangleShape doorCapL({ 2.f, 10.f });
    doorCapL.setPosition({ doorLeft - 2.f, House::ROOM_Y + House::ROOM_H });
    doorCapL.setFillColor(cMahogany);
    window.draw(doorCapL);
    sf::RectangleShape doorCapR({ 2.f, 10.f });
    doorCapR.setPosition({ doorRight, House::ROOM_Y + House::ROOM_H });
    doorCapR.setFillColor(cMahogany);
    window.draw(doorCapR);

    sf::RectangleShape doorMat({ 54.f, 14.f });
    doorMat.setPosition({ house.exitDoorPos.x - 27.f, house.exitDoorPos.y - 12.f });
    doorMat.setFillColor(sf::Color(65, 45, 30));
    doorMat.setOutlineColor(sf::Color(90, 65, 45));
    doorMat.setOutlineThickness(1.5f);
    window.draw(doorMat);
}
