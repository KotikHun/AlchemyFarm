#pragma once

#include <SFML/System/Vector2.hpp>
#include <vector>

// ============================================
// СИСТЕМА ПОГОДЫ И ДОЖДЯ (логика частиц)
// ============================================

struct RainDrop {
    sf::Vector2f pos;
    float speed = 520.f;
    float length = 14.f;
};

class WeatherSystem {
public:
    std::vector<RainDrop> rainDrops;

    WeatherSystem();

    void init();
    void update(float dt, bool isRaining);
};
