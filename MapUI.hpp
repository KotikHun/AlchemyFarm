#pragma once

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

struct World;
struct Player;
class House;
struct Chest;
struct Furniture;

// ============================================
// КАРТА МИРА [M] И МИНИ-КАРТА (РАДАР)
// ============================================
// Процедурно строит пиксельную карту 60x60 на основе тайлов мира,
// деревьев, объектов, построек и мебели без дополнительных спрайтов.

class MapUI {
public:
    bool isFullMapOpen = false;
    bool showMinimap = true;

    sf::Image mapImage;
    sf::Texture mapTexture;
    bool textureInitialized = false;

    float refreshTimer = 0.f;
    float pulseTimer = 0.f;

    MapUI();

    void update(float dt,
                const World& world,
                const House& house,
                const std::vector<Chest>& chests,
                const std::vector<Furniture>& furniture);

    void forceRefresh(const World& world,
                      const House& house,
                      const std::vector<Chest>& chests,
                      const std::vector<Furniture>& furniture);

    void drawMinimap(sf::RenderWindow& window,
                     const sf::Font& font,
                     const Player& player,
                     const House& house,
                     sf::Vector2f mousePos) const;

    void drawFullMap(sf::RenderWindow& window,
                     const sf::Font& font,
                     const World& world,
                     const Player& player,
                     const House& house,
                     const std::vector<Chest>& chests,
                     const std::vector<Furniture>& furniture,
                     sf::Vector2f mousePos) const;

    static sf::FloatRect getMinimapCollapseRect(bool expanded);
    static sf::FloatRect getMinimapOpenFullRect();
    static sf::FloatRect getFullMapCloseButtonRect();
    static sf::FloatRect getFullMapCanvasRect();

    static std::string getZoneName(int tx, int ty, bool isInside);

private:
    void drawPlayerArrow(sf::RenderWindow& window,
                         sf::Vector2f pos,
                         int dirX,
                         int dirY,
                         float size,
                         sf::Color fillColor) const;
};
