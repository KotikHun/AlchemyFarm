#pragma once

#include <SFML/Graphics.hpp>
#include <vector>
#include "player/Player.hpp"

// ============================================
// ДОМ ИГРОКА: 2 НЕЗАВИСИМЫЕ СЦЕНЫ (ЛОКАЦИИ)
// ============================================
// Хранит только геометрию, коллизии, триггеры входа/выхода и переходы.

class House {
public:
    sf::Vector2f exteriorPos = { 208.f, 320.f };
    bool isInside = false;

    static constexpr float ROOM_X = 288.f;
    static constexpr float ROOM_Y = 192.f;
    static constexpr float ROOM_W = 384.f;
    static constexpr float ROOM_H = 256.f;

    sf::Vector2f exitDoorPos = { ROOM_X + ROOM_W / 2.f, ROOM_Y + ROOM_H - 12.f };

    std::vector<sf::FloatRect> getExteriorObstacles() const;
    std::vector<sf::FloatRect> getInteriorObstacles() const;

    bool isNearExteriorDoor(const sf::Vector2f& playerPos) const;
    bool isNearExitDoor(const sf::Vector2f& playerPos) const;

    void enter(Player& player);
    void exit(Player& player);
};
