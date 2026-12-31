#include "player/PlayerRenderer.hpp"
#include <iostream>

PlayerRenderer::PlayerRenderer()
{
    if (texture.loadFromFile("assets/sprites/player.png"))
    {
        sprite = std::make_unique<sf::Sprite>(texture);
        sprite->setTextureRect(sf::IntRect({ 0, 0 }, { 32, 32 }));
        sprite->setOrigin({ 16.f, 24.f });
        sprite->setScale({ 2.0f, 2.0f });
    }
    else
    {
        std::cerr << "PlayerRenderer: cannot load player.png" << std::endl;
    }

    if (actionsTexture.loadFromFile("assets/sprites/player_actions.png"))
    {
        actionSprite = std::make_unique<sf::Sprite>(actionsTexture);
        actionSprite->setTextureRect(sf::IntRect({ 0, 0 }, { 48, 48 }));
        actionSprite->setOrigin({ 24.f, 32.f });
        actionSprite->setScale({ 2.0f, 2.0f });
    }
    else
    {
        std::cerr << "PlayerRenderer: cannot load player_actions.png" << std::endl;
    }
}

void PlayerRenderer::draw(sf::RenderWindow& window, const Player& player)
{
    sf::Vector2f pos = player.shape.getPosition();

    if (player.isActing && actionSprite)
    {
        int frame = (player.actionTimer < (Player::ACTION_DURATION / 2.f)) ? 0 : 1;
        int baseRow = 0;
        switch (player.currentAction)
        {
        case PlayerAction::Pickaxe: baseRow = 0; break;
        case PlayerAction::Hoe:     baseRow = 3; break;
        case PlayerAction::Axe:     baseRow = 6; break;
        case PlayerAction::Water:   baseRow = 9; break;
        default:                    baseRow = 0; break;
        }

        int rowOffset = 0;
        float scaleX = 2.0f;

        if (player.currentAction == PlayerAction::Water)
        {
            if (player.dirY > 0) rowOffset = 0;
            else if (player.dirY < 0) rowOffset = 1;
            else
            {
                rowOffset = 2;
                scaleX = (player.dirX < 0) ? -2.0f : 2.0f;
            }
        }
        else
        {
            if (player.dirY > 0) rowOffset = 1;
            else if (player.dirY < 0) rowOffset = 2;
            else
            {
                rowOffset = 0;
                scaleX = (player.dirX < 0) ? -2.0f : 2.0f;
            }
        }

        int row = baseRow + rowOffset;
        actionSprite->setTextureRect(sf::IntRect({ frame * 48, row * 48 }, { 48, 48 }));
        actionSprite->setScale({ scaleX, 2.0f });
        actionSprite->setPosition({ pos.x + Player::SIZE / 2.f, pos.y + Player::SIZE / 2.f + 4.f });
        window.draw(*actionSprite);
        return;
    }

    if (sprite)
    {
        int frame = static_cast<int>(player.animTimer) % 6;
        int row = 0;
        if (player.isMoving)
        {
            if (player.dirY > 0) row = 3;
            else if (player.dirY < 0) row = 5;
            else row = 4;
        }
        else
        {
            if (player.dirY > 0) row = 0;
            else if (player.dirY < 0) row = 2;
            else row = 1;
        }

        sprite->setTextureRect(sf::IntRect({ frame * 32, row * 32 }, { 32, 32 }));
        float scaleX = (player.dirX < 0) ? -2.0f : 2.0f;
        sprite->setScale({ scaleX, 2.0f });
        sprite->setPosition({ pos.x + Player::SIZE / 2.f, pos.y + Player::SIZE / 2.f + 4.f });
        window.draw(*sprite);
        return;
    }

    window.draw(player.shape);
}
