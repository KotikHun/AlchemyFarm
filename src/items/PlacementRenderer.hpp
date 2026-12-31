#pragma once

#include <SFML/Graphics.hpp>
#include <memory>
#include <vector>
#include "world/Furniture.hpp"
#include "items/Chest.hpp"
#include "items/PlacementSystem.hpp"

struct Inventory;
struct Player;
class House;
struct World;
struct ItemDatabase;

// ============================================
// РЕНДЕРЕР МЕБЕЛИ, СУНДУКОВ И СЕТКИ РАЗМЕЩЕНИЯ
// ============================================

class PlacementRenderer {
public:
    sf::Texture chestTexture;
    std::unique_ptr<sf::Sprite> chestSprite;

    sf::Texture bedTexture;
    std::unique_ptr<sf::Sprite> bedSprite;

    sf::Texture tableTexture;
    std::unique_ptr<sf::Sprite> tableSprite;

    sf::Texture cauldronAnimTexture;
    std::unique_ptr<sf::Sprite> cauldronAnimSprite;

    sf::Texture carpetTexture;
    std::unique_ptr<sf::Sprite> carpetSprite;

    PlacementRenderer();

    void drawChest(sf::RenderWindow& window, sf::Vector2f position);
    void drawFurniturePiece(sf::RenderWindow& window, const Furniture& f);
    void drawPlacementGrid(sf::RenderWindow& window,
                           const PlacementSystem& placement,
                           const Inventory& inv,
                           int activeSlot,
                           const Player& player,
                           const House& house,
                           const World& world,
                           const std::vector<Chest>& chests,
                           const std::vector<Furniture>& furniture,
                           const ItemDatabase& itemDB,
                           sf::Vector2i mousePix);
};
