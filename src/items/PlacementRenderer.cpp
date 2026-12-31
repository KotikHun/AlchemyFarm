#include "items/PlacementRenderer.hpp"
#include "core/GameConstants.hpp"
#include "items/ItemIds.hpp"
#include "items/Inventory.hpp"
#include "items/ItemDatabase.hpp"
#include "player/Player.hpp"
#include "world/House.hpp"
#include "world/World.hpp"
#include <cmath>

PlacementRenderer::PlacementRenderer()
{
    if (chestTexture.loadFromFile("assets/sprites/chest.png"))
    {
        chestSprite = std::make_unique<sf::Sprite>(chestTexture);
        chestSprite->setTextureRect(sf::IntRect({ 0, 0 }, { 16, 16 }));
        chestSprite->setScale({ 2.f, 2.f });
    }

    if (bedTexture.loadFromFile("assets/sprites/bed_wooden.png"))
    {
        bedSprite = std::make_unique<sf::Sprite>(bedTexture);
        bedSprite->setOrigin({ 16.f, 55.f });
        bedSprite->setScale({ 1.5f, 1.5f });
    }

    if (tableTexture.loadFromFile("assets/sprites/alchemy_table_clean.png") ||
        tableTexture.loadFromFile("assets/sprites/alchemy_table_anim.png"))
    {
        tableSprite = std::make_unique<sf::Sprite>(tableTexture);
    }

    if (cauldronAnimTexture.loadFromFile("assets/sprites/cauldron_anim.png"))
    {
        cauldronAnimSprite = std::make_unique<sf::Sprite>(cauldronAnimTexture);
    }

    if (carpetTexture.loadFromFile("assets/sprites/carpet.png"))
    {
        carpetSprite = std::make_unique<sf::Sprite>(carpetTexture);
    }
}

void PlacementRenderer::drawChest(sf::RenderWindow& window, sf::Vector2f position)
{
    if (chestSprite)
    {
        chestSprite->setPosition(position);
        window.draw(*chestSprite);
    }
}

void PlacementRenderer::drawFurniturePiece(sf::RenderWindow& window, const Furniture& f)
{
    if (f.id == ItemId::Bed)
    {
        if (bedSprite)
        {
            bedSprite->setPosition(f.position);
            window.draw(*bedSprite);
        }
    }
    else if (f.id == ItemId::Carpet)
    {
        if (carpetSprite)
        {
            carpetSprite->setPosition(f.position);
            window.draw(*carpetSprite);
        }
    }
    else if (f.id == ItemId::AlchemistTable)
    {
        if (tableSprite)
        {
            tableSprite->setTextureRect(sf::IntRect({ 0, 0 }, { 48, 64 }));
            tableSprite->setPosition(f.position);
            window.draw(*tableSprite);
        }
    }
    else if (f.id == ItemId::Cauldron)
    {
        if (cauldronAnimSprite)
        {
            cauldronAnimSprite->setTextureRect(sf::IntRect({ f.animFrame * 36, 0 }, { 36, 40 }));
            cauldronAnimSprite->setPosition(f.position);
            window.draw(*cauldronAnimSprite);
        }
    }
}

void PlacementRenderer::drawPlacementGrid(sf::RenderWindow& window,
                                          const PlacementSystem& placement,
                                          const Inventory& inv,
                                          int activeSlot,
                                          const Player& player,
                                          const House& house,
                                          const World& world,
                                          const std::vector<Chest>& chests,
                                          const std::vector<Furniture>& furniture,
                                          const ItemDatabase& itemDB,
                                          sf::Vector2i mousePix)
{
    const Item& actItm = inv.getSlot(activeSlot);
    const ItemData* actData = itemDB.find(actItm.id);
    if (!actData || !actData->furniture.isFurniture) return;
    const auto& spec = actData->furniture;
    constexpr float ts = GameConst::TILE_SIZE;

    sf::Vector2i tc = player.getTileCoords();
    int ptx = tc.x;
    int pty = tc.y;

    sf::RectangleShape cell({ ts, ts });
    cell.setFillColor(sf::Color(255, 255, 255, 12));
    cell.setOutlineThickness(1.f);

    for (int dy = -3; dy <= 3; dy++)
    {
        for (int dx = -3; dx <= 3; dx++)
        {
            int tx = ptx + dx;
            int ty = pty + dy;

            if (house.isInside)
            {
                if (tx * ts < House::ROOM_X || tx * ts >= House::ROOM_X + House::ROOM_W ||
                    ty * ts < House::ROOM_Y || ty * ts >= House::ROOM_Y + House::ROOM_H)
                {
                    continue;
                }
            }
            else
            {
                if (tx < 0 || tx >= World::WIDTH || ty < 0 || ty >= World::HEIGHT)
                {
                    continue;
                }
            }

            cell.setPosition({ tx * ts, ty * ts });
            cell.setOutlineColor(sf::Color(255, 255, 255, 45));
            window.draw(cell);
        }
    }

    int htx = static_cast<int>(std::floor(mousePix.x / ts));
    int hty = static_cast<int>(std::floor(mousePix.y / ts));

    if (std::abs(htx - ptx) <= 3 && std::abs(hty - pty) <= 3)
    {
        bool valid = placement.isPlacementValid(actItm.id, htx, hty, house, world, player, chests, furniture, itemDB);

        for (int dy = 0; dy < spec.tileHeight; dy++)
        {
            for (int dx = 0; dx < spec.tileWidth; dx++)
            {
                sf::RectangleShape hCell({ ts, ts });
                hCell.setPosition({ (htx + dx) * ts, (hty + dy) * ts });
                if (valid)
                {
                    hCell.setFillColor(sf::Color(40, 220, 60, 75));
                    hCell.setOutlineColor(sf::Color(80, 255, 100, 210));
                }
                else
                {
                    hCell.setFillColor(sf::Color(220, 40, 40, 75));
                    hCell.setOutlineColor(sf::Color(255, 80, 80, 210));
                }
                hCell.setOutlineThickness(1.5f);
                window.draw(hCell);
            }
        }

        if (valid)
        {
            sf::Vector2f previewPos = { htx * ts + spec.originOffsetX, hty * ts + spec.originOffsetY };
            sf::Sprite* spr = nullptr;
            if (actItm.id == ItemId::Chest && chestSprite) spr = chestSprite.get();
            else if (actItm.id == ItemId::Carpet && carpetSprite) spr = carpetSprite.get();
            else if (actItm.id == ItemId::AlchemistTable && tableSprite)
            {
                tableSprite->setTextureRect(sf::IntRect({ 0, 0 }, { 48, 64 }));
                spr = tableSprite.get();
            }
            else if (actItm.id == ItemId::Cauldron && cauldronAnimSprite)
            {
                cauldronAnimSprite->setTextureRect(sf::IntRect({ 0, 0 }, { 36, 40 }));
                spr = cauldronAnimSprite.get();
            }
            else if (actItm.id == ItemId::Bed && bedSprite) spr = bedSprite.get();

            if (spr)
            {
                spr->setPosition(previewPos);
                spr->setColor(sf::Color(255, 255, 255, 150));
                window.draw(*spr);
                spr->setColor(sf::Color::White);
            }
        }
    }

    int frontTx = ptx + player.dirX;
    int frontTy = pty + player.dirY;
    sf::RectangleShape frontCell({ ts, ts });
    frontCell.setPosition({ frontTx * ts, frontTy * ts });
    frontCell.setFillColor(sf::Color(255, 255, 0, 30));
    frontCell.setOutlineColor(sf::Color(255, 255, 100, 160));
    frontCell.setOutlineThickness(1.5f);
    window.draw(frontCell);
}
