#include "core/CameraSystem.hpp"
#include "world/House.hpp"
#include "player/Player.hpp"
#include <algorithm>
#include <cmath>

CameraSystem::CameraSystem()
    : currentCenter(GameConst::VIRTUAL_WIDTH / 2.f, GameConst::VIRTUAL_HEIGHT / 2.f),
      targetCenter(GameConst::VIRTUAL_WIDTH / 2.f, GameConst::VIRTUAL_HEIGHT / 2.f)
{
}

void CameraSystem::init(float vw, float vh)
{
    virtualWidth = vw;
    virtualHeight = vh;

    worldView.setSize({ virtualWidth, virtualHeight });
    worldView.setCenter({ virtualWidth / 2.f, virtualHeight / 2.f });

    uiView.setSize({ virtualWidth, virtualHeight });
    uiView.setCenter({ virtualWidth / 2.f, virtualHeight / 2.f });

    currentCenter = { virtualWidth / 2.f, virtualHeight / 2.f };
    targetCenter = currentCenter;
}

void CameraSystem::updateViewport(unsigned int windowWidth, unsigned int windowHeight, float vw, float vh)
{
    virtualWidth = vw;
    virtualHeight = vh;

    float windowRatio = static_cast<float>(windowWidth) / static_cast<float>(windowHeight);
    float viewRatio = virtualWidth / virtualHeight;

    float sizeX = 1.0f;
    float sizeY = 1.0f;
    float posX = 0.0f;
    float posY = 0.0f;

    if (windowRatio >= viewRatio)
    {
        // Окно шире -> черные полосы по бокам (pillarbox)
        sizeX = viewRatio / windowRatio;
        posX = (1.0f - sizeX) / 2.0f;
    }
    else
    {
        // Окно выше -> черные полосы сверху и снизу (letterbox)
        sizeY = windowRatio / viewRatio;
        posY = (1.0f - sizeY) / 2.0f;
    }

    sf::FloatRect vp({ posX, posY }, { sizeX, sizeY });
    uiView.setSize({ virtualWidth, virtualHeight });
    uiView.setCenter({ virtualWidth / 2.f, virtualHeight / 2.f });
    uiView.setViewport(vp);

    worldView.setViewport(vp);
    worldView.setSize({ virtualWidth * zoomLevel, virtualHeight * zoomLevel });
}

sf::Vector2f CameraSystem::computeTargetCenter(const sf::Vector2f& playerPos, bool isInside) const
{
    if (isInside)
    {
        return { House::ROOM_X + House::ROOM_W / 2.f, House::ROOM_Y + House::ROOM_H / 2.f };
    }
    return { playerPos.x + Player::SIZE / 2.f, playerPos.y + Player::SIZE / 2.f };
}

sf::Vector2f CameraSystem::clampCenter(const sf::Vector2f& center, bool isInside, float mapWidthTiles, float mapHeightTiles) const
{
    if (isInside) return center;

    sf::Vector2f clamped = center;
    float mapWidthPx = mapWidthTiles * GameConst::TILE_SIZE;
    float mapHeightPx = mapHeightTiles * GameConst::TILE_SIZE;

    float halfW = worldView.getSize().x / 2.f;
    float halfH = worldView.getSize().y / 2.f;

    if (halfW * 2.f >= mapWidthPx)
    {
        clamped.x = mapWidthPx / 2.f;
    }
    else
    {
        clamped.x = std::clamp(center.x, halfW, mapWidthPx - halfW);
    }

    if (halfH * 2.f >= mapHeightPx)
    {
        clamped.y = mapHeightPx / 2.f;
    }
    else
    {
        clamped.y = std::clamp(center.y, halfH, mapHeightPx - halfH);
    }

    return clamped;
}

void CameraSystem::update(float dt, const sf::Vector2f& playerPos, bool isInside, float mapWidthTiles, float mapHeightTiles)
{
    if (std::abs(zoomLevel - targetZoom) > 0.001f)
    {
        float lerpZoom = 1.f - std::exp(-10.f * dt);
        zoomLevel += (targetZoom - zoomLevel) * lerpZoom;
        worldView.setSize({ virtualWidth * zoomLevel, virtualHeight * zoomLevel });
    }

    targetCenter = computeTargetCenter(playerPos, isInside);

    float lerpFactor = 1.f - std::exp(-8.f * dt);
    currentCenter += (targetCenter - currentCenter) * lerpFactor;

    worldView.setCenter(clampCenter(currentCenter, isInside, mapWidthTiles, mapHeightTiles));
}

void CameraSystem::snapTo(const sf::Vector2f& playerPos, bool isInside, float mapWidthTiles, float mapHeightTiles)
{
    targetCenter = computeTargetCenter(playerPos, isInside);
    currentCenter = targetCenter;
    worldView.setCenter(clampCenter(currentCenter, isInside, mapWidthTiles, mapHeightTiles));
}

void CameraSystem::handleZoom(float delta)
{
    // Зум колесиком мыши в диапазоне от 0.5x до 1.5x (1.0x — стандарт)
    targetZoom = std::clamp(targetZoom - delta * 0.1f, 0.5f, 1.5f);
}

sf::Vector2f CameraSystem::mapPixelToWorld(const sf::Vector2i& pixel, const sf::RenderWindow& window) const
{
    return window.mapPixelToCoords(pixel, worldView);
}

sf::Vector2f CameraSystem::mapPixelToUI(const sf::Vector2i& pixel, const sf::RenderWindow& window) const
{
    return window.mapPixelToCoords(pixel, uiView);
}
