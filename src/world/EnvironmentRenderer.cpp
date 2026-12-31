#include "world/EnvironmentRenderer.hpp"
#include <algorithm>
#include <cstdint>

void EnvironmentRenderer::drawNightOverlay(sf::RenderWindow& window,
                                           const TimeSystem& timeSystem,
                                           const std::vector<std::pair<sf::Vector2f, float>>& lightSources,
                                           sf::Vector2f viewTopLeft,
                                           sf::Vector2f viewSize)
{
    float timeInMinutes = timeSystem.timeInMinutes;
    float alpha = 0.f;
    sf::Color tint(12, 16, 45);

    if (timeInMinutes < 720.f)
    {
        alpha = 0.f;
    }
    else if (timeInMinutes < 900.f)
    {
        float t = (timeInMinutes - 720.f) / 180.f;
        alpha = t * 78.f;
        tint = sf::Color(
            static_cast<std::uint8_t>(20 + 30 * (1.f - t)),
            static_cast<std::uint8_t>(18 + 10 * (1.f - t)),
            45
        );
    }
    else if (timeInMinutes < 1080.f)
    {
        float t = (timeInMinutes - 900.f) / 180.f;
        alpha = 78.f + t * 64.f;
        tint = sf::Color(10, 15, 45);
    }
    else
    {
        float t = std::min(1.f, (timeInMinutes - 1080.f) / 120.f);
        alpha = 142.f + t * 26.f;
        tint = sf::Color(8, 12, 40);
    }

    if (alpha <= 2.f) return;

    sf::Vector2u winSize = {
        static_cast<unsigned int>(GameConst::VIRTUAL_WIDTH),
        static_cast<unsigned int>(GameConst::VIRTUAL_HEIGHT)
    };

    if (!isLightingInitialized || lightTexture.getSize() != winSize)
    {
        if (lightTexture.resize(winSize))
        {
            isLightingInitialized = true;
        }
        else
        {
            sf::RectangleShape darkRect({ GameConst::VIRTUAL_WIDTH, GameConst::VIRTUAL_HEIGHT });
            darkRect.setFillColor(sf::Color(tint.r, tint.g, tint.b, static_cast<std::uint8_t>(alpha)));
            window.draw(darkRect);
            return;
        }
    }

    lightTexture.clear(sf::Color(tint.r, tint.g, tint.b, static_cast<std::uint8_t>(alpha)));

    float texScaleX = (viewSize.x > 0.f) ? (GameConst::VIRTUAL_WIDTH / viewSize.x) : 1.f;
    float texScaleY = (viewSize.y > 0.f) ? (GameConst::VIRTUAL_HEIGHT / viewSize.y) : 1.f;
    float radiusScale = 0.5f * (texScaleX + texScaleY);

    for (const auto& [pos, radius] : lightSources)
    {
        int steps = 10;
        for (int i = steps; i >= 1; i--)
        {
            float r = radius * radiusScale * (static_cast<float>(i) / steps);
            sf::CircleShape glow(r);
            glow.setOrigin({ r, r });
            glow.setPosition({ (pos.x - viewTopLeft.x) * texScaleX, (pos.y - viewTopLeft.y) * texScaleY });

            float factor = 1.f - (static_cast<float>(i) / steps);
            int lightAlpha = static_cast<int>(alpha * factor * 0.95f);
            glow.setFillColor(sf::Color(0, 0, 0, static_cast<std::uint8_t>(lightAlpha)));
            lightTexture.draw(glow, sf::BlendNone);
        }
    }

    lightTexture.display();

    sf::Sprite overlaySprite(lightTexture.getTexture());
    overlaySprite.setPosition(viewTopLeft);
    overlaySprite.setScale({ viewSize.x / GameConst::VIRTUAL_WIDTH, viewSize.y / GameConst::VIRTUAL_HEIGHT });
    window.draw(overlaySprite);
}

void EnvironmentRenderer::drawFade(sf::RenderWindow& window, const TimeSystem& timeSystem)
{
    if (timeSystem.fadeAlpha <= 1.f) return;

    sf::RectangleShape fadeRect({ GameConst::VIRTUAL_WIDTH, GameConst::VIRTUAL_HEIGHT });
    fadeRect.setFillColor(sf::Color(0, 0, 0, static_cast<std::uint8_t>(timeSystem.fadeAlpha)));
    window.draw(fadeRect);
}

void EnvironmentRenderer::drawRain(sf::RenderWindow& window,
                                   const WeatherSystem& weather,
                                   bool isRaining,
                                   bool isInside,
                                   float virtualWidth,
                                   float virtualHeight) const
{
    if (!isRaining || isInside) return;

    sf::RectangleShape rainMist({ virtualWidth, virtualHeight });
    rainMist.setFillColor(sf::Color(20, 35, 55, 45));
    window.draw(rainMist);

    for (const auto& d : weather.rainDrops)
    {
        sf::Vertex line[2] = {
            sf::Vertex(d.pos, sf::Color(170, 210, 255, 200)),
            sf::Vertex({ d.pos.x - d.length * 0.22f, d.pos.y + d.length }, sf::Color(220, 240, 255, 240))
        };
        window.draw(line, 2, sf::PrimitiveType::Lines);

        sf::Vertex line2[2] = {
            sf::Vertex({ d.pos.x + 1.f, d.pos.y }, sf::Color(160, 200, 255, 120)),
            sf::Vertex({ d.pos.x + 1.f - d.length * 0.22f, d.pos.y + d.length }, sf::Color(200, 230, 255, 150))
        };
        window.draw(line2, 2, sf::PrimitiveType::Lines);
    }
}
