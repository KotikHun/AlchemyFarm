#pragma once

#include <SFML/Graphics.hpp>
#include <string>
#include "items/ItemDatabase.hpp"

struct Furniture {
    std::string id;        // "bed", "alchemist_table", "cauldron", "carpet"
    sf::Vector2f position;
    bool isInside = false;

    float animTimer = 0.f;
    int animFrame = 0;

    bool isPassable(const ItemDatabase& itemDB) const {
        const ItemData* d = itemDB.find(id);
        return d && d->furniture.isFurniture && d->furniture.passable;
    }

    sf::FloatRect getObstacle(const ItemDatabase& itemDB) const {
        const ItemData* d = itemDB.find(id);
        if (!d || !d->furniture.isFurniture) {
            return sf::FloatRect(position, { 32.f, 32.f });
        }
        const auto& spec = d->furniture;
        if (spec.passable || spec.obsWidth <= 0.f || spec.obsHeight <= 0.f) {
            return sf::FloatRect({ 0.f, 0.f }, { 0.f, 0.f });
        }
        return sf::FloatRect(
            { position.x - spec.originOffsetX + spec.obsOffsetX,
              position.y - spec.originOffsetY + spec.obsOffsetY },
            { spec.obsWidth, spec.obsHeight }
        );
    }

    sf::FloatRect getBounds(const ItemDatabase& itemDB) const {
        const ItemData* d = itemDB.find(id);
        if (!d || !d->furniture.isFurniture) {
            return sf::FloatRect(position, { 32.f, 32.f });
        }
        const auto& spec = d->furniture;
        return sf::FloatRect(
            { position.x - spec.originOffsetX,
              position.y - spec.originOffsetY },
            { spec.width, spec.height }
        );
    }

    float getSortY(const ItemDatabase& itemDB) const {
        const ItemData* d = itemDB.find(id);
        if (!d || !d->furniture.isFurniture) {
            return position.y + 32.f;
        }
        const auto& spec = d->furniture;
        return (position.y - spec.originOffsetY) + spec.sortOffsetY;
    }
};
