#pragma once

#include <SFML/Graphics.hpp>
#include <vector>
#include "core/GameConstants.hpp"

// ============================================
// ДЕЙСТВИЯ ИГРОКА
// ============================================
enum class PlayerAction {
    None,
    Water,
    Hoe,
    Axe,
    Pickaxe
};

// ============================================
// ИГРОК (модель, физика и состояние анимации)
// ============================================
// Отделена от текстур/отрисовки (см. PlayerRenderer) и опроса клавиатуры.

struct Player {
    static constexpr float SIZE = GameConst::TILE_SIZE;
    static constexpr float SPEED = 160.f;
    static constexpr float ACTION_DURATION = 0.28f;

    sf::RectangleShape shape;

    sf::FloatRect getHitbox(const sf::Vector2f& pos) const {
        return sf::FloatRect({ pos.x + 7.f, pos.y + 18.f }, { 18.f, 12.f });
    }

    sf::Vector2f getGroundPosition() const {
        sf::Vector2f pos = shape.getPosition();
        return { pos.x + SIZE / 2.f, pos.y + 22.f };
    }

    sf::Vector2i getTileCoords() const {
        sf::Vector2f gp = getGroundPosition();
        return {
            static_cast<int>(gp.x / GameConst::TILE_SIZE),
            static_cast<int>(gp.y / GameConst::TILE_SIZE)
        };
    }

    sf::Vector2i getTargetTileCoords() const {
        sf::Vector2i tc = getTileCoords();
        return { tc.x + dirX, tc.y + dirY };
    }

    // Направление взгляда
    int dirX = 0;
    int dirY = 1;  // по умолчанию вниз

    // Состояние анимации перемещения
    bool isMoving = false;
    float animTimer = 0.f;

    // Состояние действий инструментами
    bool isActing = false;
    float actionTimer = 0.f;
    PlayerAction currentAction = PlayerAction::None;

    // Энергия (стамина) и запас воды в лейке
    static constexpr int MAX_WATER = 12;
    float energy = 100.f;
    float maxEnergy = 100.f;
    bool isExhausted = false;
    int waterLevel = MAX_WATER;

    // Кошелек игрока (золото)
    int gold = 100;

    // Эффекты зелий
    float speedBuffTimer = 0.f;
    float speedBuffMult = 1.4f;
    bool chamomileProtection = false;
    float regenTimer = 0.f;
    float regenRate = 0.f;

    Player();

    void playAction(PlayerAction action);
    void useEnergy(float amount);
    void restoreEnergy(float amount);

    void update(float dt,
                sf::Vector2f moveDir,
                float boundsWidth,
                float boundsHeight,
                const std::vector<sf::FloatRect>& obstacles);
};
