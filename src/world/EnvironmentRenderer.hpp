#pragma once

#include <SFML/Graphics.hpp>
#include <vector>
#include <utility>
#include "core/GameConstants.hpp"
#include "world/TimeSystem.hpp"
#include "world/WeatherSystem.hpp"

// ============================================
// РЕНДЕРЕР ОКРУЖЕНИЯ (НОЧЬ, ЗАТЕМНЕНИЕ, ДОЖДЬ)
// ============================================

class EnvironmentRenderer {
public:
    sf::RenderTexture lightTexture;
    bool isLightingInitialized = false;

    void drawNightOverlay(sf::RenderWindow& window,
                          const TimeSystem& timeSystem,
                          const std::vector<std::pair<sf::Vector2f, float>>& lightSources,
                          sf::Vector2f viewTopLeft = { 0.f, 0.f },
                          sf::Vector2f viewSize = { GameConst::VIRTUAL_WIDTH, GameConst::VIRTUAL_HEIGHT });

    void drawFade(sf::RenderWindow& window, const TimeSystem& timeSystem);

    void drawRain(sf::RenderWindow& window,
                  const WeatherSystem& weather,
                  bool isRaining,
                  bool isInside,
                  float virtualWidth = GameConst::VIRTUAL_WIDTH,
                  float virtualHeight = GameConst::VIRTUAL_HEIGHT) const;
};
