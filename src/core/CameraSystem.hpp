#pragma once

#include <SFML/Graphics.hpp>
#include "core/GameConstants.hpp"

// ============================================
// СИСТЕМА КАМЕРЫ (СЛЕЖЕНИЕ, ДВА VIEW, ЗУМ)
// ============================================

class CameraSystem {
public:
    sf::View worldView; // Следит за миром, зуммируется, двигается за игроком
    sf::View uiView;    // Фиксированный слой UI с сохранением пропорций (Letterbox)

    float virtualWidth = GameConst::VIRTUAL_WIDTH;
    float virtualHeight = GameConst::VIRTUAL_HEIGHT;
    float zoomLevel = 1.0f;
    float targetZoom = 1.0f;

    sf::Vector2f currentCenter;
    sf::Vector2f targetCenter;

    CameraSystem();

    void init(float vw, float vh);
    void updateViewport(unsigned int windowWidth, unsigned int windowHeight, float vw, float vh);
    void update(float dt, const sf::Vector2f& playerPos, bool isInside, float mapWidthTiles, float mapHeightTiles);
    void snapTo(const sf::Vector2f& playerPos, bool isInside, float mapWidthTiles, float mapHeightTiles);
    void handleZoom(float delta);

    sf::Vector2f mapPixelToWorld(const sf::Vector2i& pixel, const sf::RenderWindow& window) const;
    sf::Vector2f mapPixelToUI(const sf::Vector2i& pixel, const sf::RenderWindow& window) const;

private:
    sf::Vector2f computeTargetCenter(const sf::Vector2f& playerPos, bool isInside) const;
    sf::Vector2f clampCenter(const sf::Vector2f& center, bool isInside, float mapWidthTiles, float mapHeightTiles) const;
};
