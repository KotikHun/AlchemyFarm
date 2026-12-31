#include "world/WeatherSystem.hpp"
#include "core/GameConstants.hpp"
#include <cstdlib>

WeatherSystem::WeatherSystem()
{
    init();
}

void WeatherSystem::init()
{
    rainDrops.clear();
    int spawnW = static_cast<int>(GameConst::VIRTUAL_WIDTH + 200.f);
    int spawnH = static_cast<int>(GameConst::VIRTUAL_HEIGHT + 20.f);
    for (int i = 0; i < 160; i++)
    {
        RainDrop d;
        d.pos = { static_cast<float>(std::rand() % spawnW), static_cast<float>(std::rand() % spawnH) };
        d.speed = 460.f + (std::rand() % 160);
        d.length = 12.f + (std::rand() % 8);
        rainDrops.push_back(d);
    }
}

void WeatherSystem::update(float dt, bool isRaining)
{
    if (!isRaining) return;

    int spawnW = static_cast<int>(GameConst::VIRTUAL_WIDTH + 220.f);
    float resetY = GameConst::VIRTUAL_HEIGHT + 15.f;
    for (auto& d : rainDrops)
    {
        d.pos.y += d.speed * dt;
        d.pos.x -= d.speed * 0.22f * dt;

        if (d.pos.y > resetY || d.pos.x < -25.f)
        {
            d.pos.y = -15.f - (std::rand() % 40);
            d.pos.x = static_cast<float>(std::rand() % spawnW);
            d.speed = 460.f + (std::rand() % 160);
            d.length = 12.f + (std::rand() % 8);
        }
    }
}
