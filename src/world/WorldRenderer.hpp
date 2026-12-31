#pragma once

#include <SFML/Graphics.hpp>
#include <memory>
#include "world/World.hpp"

// ============================================
// РЕНДЕРЕР МИРА (ТЕКСТУРЫ, АВТОТАЙЛИНГ, CULLING)
// ============================================

class WorldRenderer {
public:
    sf::Texture grassTexture;
    std::unique_ptr<sf::Sprite> grassSprite;

    sf::Texture pathTexture;
    std::unique_ptr<sf::Sprite> pathSprite;

    sf::Texture farmlandTexture;
    std::unique_ptr<sf::Sprite> farmlandSprite;

    sf::Texture waterTexture;
    std::unique_ptr<sf::Sprite> waterSprite;

    sf::Texture decorTexture;
    std::unique_ptr<sf::Sprite> decorSprite;

    sf::Texture treeTexture;
    std::unique_ptr<sf::Sprite> treeSprite;

    sf::Texture saplingTexture;
    std::unique_ptr<sf::Sprite> saplingSprite;

    sf::Texture cropsTexture;
    std::unique_ptr<sf::Sprite> cropsSprite;

    sf::Texture chamomileTexture;
    std::unique_ptr<sf::Sprite> chamomileSprite;

    sf::Texture seedMoundTexture;
    std::unique_ptr<sf::Sprite> seedMoundSprite;

    sf::Texture furrowFillTexture;
    std::unique_ptr<sf::Sprite> furrowFillSprite;

    sf::Texture fenceTexture;
    std::unique_ptr<sf::Sprite> fenceSprite;

    sf::Texture overgrownSoilTexture;
    std::unique_ptr<sf::Sprite> overgrownSoilSprite;

    WorldRenderer();

    void drawWorld(sf::RenderWindow& window, const World& world);
    void drawTrees(sf::RenderWindow& window, const World& world, const Player& player, bool behind);
    void drawFences(sf::RenderWindow& window, const World& world, const Player& player, bool behind);

private:
    struct TileBounds {
        int startX = 0;
        int endX = 0;
        int startY = 0;
        int endY = 0;
    };

    struct AutotileCoord {
        int col = 1;
        int row = 1;
        bool up = false;
        bool down = false;
        bool left = false;
        bool right = false;
    };

    TileBounds getViewTileBounds(const sf::View& view) const;
    AutotileCoord computeAutotile3x3(const World& world, int x, int y, TileType target) const;
    sf::IntRect getFarmlandRect(const World& world, int x, int y) const;
    sf::IntRect getWaterRect(const World& world, int x, int y) const;
    void drawSingleTree(sf::RenderWindow& window, const Tree& tr, const Player& player);
    void drawSingleFence(sf::RenderWindow& window, const World& world, int tx, int ty);
};
