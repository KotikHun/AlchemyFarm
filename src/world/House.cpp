#include "world/House.hpp"

std::vector<sf::FloatRect> House::getExteriorObstacles() const
{
    return {
        sf::FloatRect({ exteriorPos.x - 144.f, exteriorPos.y - 144.f }, { 288.f, 96.f }),
        sf::FloatRect({ exteriorPos.x - 144.f, exteriorPos.y - 48.f }, { 150.f, 48.f }),
        sf::FloatRect({ exteriorPos.x + 58.f, exteriorPos.y - 48.f }, { 86.f, 48.f })
    };
}

std::vector<sf::FloatRect> House::getInteriorObstacles() const
{
    return {
        sf::FloatRect({ ROOM_X - 20.f, ROOM_Y - 20.f }, { ROOM_W + 40.f, 25.f }),
        sf::FloatRect({ ROOM_X - 20.f, ROOM_Y }, { 25.f, ROOM_H }),
        sf::FloatRect({ ROOM_X + ROOM_W - 5.f, ROOM_Y }, { 25.f, ROOM_H }),
        sf::FloatRect({ ROOM_X - 20.f, ROOM_Y + ROOM_H - 6.f }, { ROOM_W + 40.f, 30.f })
    };
}

bool House::isNearExteriorDoor(const sf::Vector2f& playerPos) const
{
    sf::Vector2f doorCenter = { exteriorPos.x + 32.f, exteriorPos.y - 44.f };
    float dx = playerPos.x - doorCenter.x;
    float dy = playerPos.y - doorCenter.y;
    return (dx * dx + dy * dy) < (45.f * 45.f);
}

bool House::isNearExitDoor(const sf::Vector2f& playerPos) const
{
    float dx = playerPos.x - exitDoorPos.x;
    float dy = playerPos.y - exitDoorPos.y;
    return (dx * dx + dy * dy) < (45.f * 45.f);
}

void House::enter(Player& player)
{
    isInside = true;
    player.shape.setPosition({ exitDoorPos.x - 16.f, exitDoorPos.y - 50.f });
    player.dirX = 0;
    player.dirY = -1;
}

void House::exit(Player& player)
{
    isInside = false;
    player.shape.setPosition({ exteriorPos.x + 32.f - 16.f, exteriorPos.y - 40.f });
    player.dirX = 0;
    player.dirY = 1;
}
