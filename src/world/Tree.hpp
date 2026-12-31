#pragma once

#include <SFML/Graphics.hpp>
#include <cmath>
#include "core/GameConstants.hpp"

// ============================================
// ДЕРЕВО (OAK TREE)
// ============================================
// Стадии роста:
// 0: Саженец (sapling, посаженный желудь дал росток, 1-3 день)
// 1: Молодое дерево (medium tree, 4-6 день)
// 2: Взрослый вековой дуб (mature oak, 7+ день, 4 удара топором)

struct Tree {
    sf::Vector2f position; // верхний левый угол спрайта для взрослого дуба
    int hp = 4;
    int stage = 2; // 0, 1, 2
    int daysGrown = 7;
    static constexpr float WIDTH = 128.f;
    static constexpr float HEIGHT = 160.f;

    // Создание дерева с привязкой основания ствола ровно к 1 тайлу (32x32)
    static Tree createAtTile(int trunkTx, int trunkTy, int hp = 4, int stage = 2) {
        Tree t;
        t.hp = hp;
        t.stage = stage;
        t.daysGrown = (stage == 2) ? 7 : 0;
        t.position = sf::Vector2f(trunkTx * GameConst::TILE_SIZE - 48.f,
                                  trunkTy * GameConst::TILE_SIZE - 110.f);
        return t;
    }

    // Координаты тайла основания ствола
    sf::Vector2i getTileCoords(float tileSize = GameConst::TILE_SIZE) const {
        return {
            static_cast<int>(std::round((position.x + 48.f) / tileSize)),
            static_cast<int>(std::round((position.y + 110.f) / tileSize))
        };
    }

    // Коллизия ствола — ровно 1 тайл (32x32), откуда растёт ствол
    // Саженцы (0) и молодые деревья (1) полностью проходимы!
    // Только взрослый вековой дуб (2) имеет твердый непроходимый ствол.
    bool isSolid() const {
        return stage == 2;
    }

    sf::FloatRect getTrunkBounds() const {
        return sf::FloatRect(
            { position.x + 48.f, position.y + 110.f },
            { GameConst::TILE_SIZE, GameConst::TILE_SIZE }
        );
    }

    // Находится ли игрок за пышной кроной
    bool isBehindCrown(float px, float py) const {
        if (stage != 2) return false;
        return (px >= position.x + 10.f && px <= position.x + WIDTH - 10.f &&
                py >= position.y + 5.f && py <= position.y + 120.f);
    }
};
