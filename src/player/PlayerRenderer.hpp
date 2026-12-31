#pragma once

#include <SFML/Graphics.hpp>
#include <memory>
#include "player/Player.hpp"

// ============================================
// РЕНДЕРЕР ПЕРСОНАЖА
// ============================================

class PlayerRenderer {
public:
    sf::Texture texture;
    sf::Texture actionsTexture;
    std::unique_ptr<sf::Sprite> sprite;
    std::unique_ptr<sf::Sprite> actionSprite;

    PlayerRenderer();

    void draw(sf::RenderWindow& window, const Player& player);
};
