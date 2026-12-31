#pragma once

#include <SFML/Graphics.hpp>
#include <memory>
#include "world/House.hpp"

// ============================================
// РЕНДЕРЕР ДОМА (ЭКСТЕРЬЕР И ИНТЕРЬЕР)
// ============================================

class HouseRenderer {
public:
    sf::Texture exteriorTexture;
    std::unique_ptr<sf::Sprite> exteriorSprite;

    sf::Texture floorTexture;
    std::unique_ptr<sf::Sprite> floorSprite;

    sf::Texture wallTexture;
    std::unique_ptr<sf::Sprite> wallSprite;

    HouseRenderer();

    void drawExterior(sf::RenderWindow& window, const House& house);
    void drawInterior(sf::RenderWindow& window, const House& house);
};
