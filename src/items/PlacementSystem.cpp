#include "items/PlacementSystem.hpp"
#include "core/GameConstants.hpp"
#include "items/ItemIds.hpp"
#include "world/World.hpp"
#include "world/House.hpp"
#include "player/Player.hpp"
#include "items/Inventory.hpp"
#include "items/ItemDatabase.hpp"
#include "ui/FloatingText.hpp"
#include "world/DroppedItem.hpp"
#include <cmath>

bool PlacementSystem::isPlacementValid(const std::string& itemId,
                                      int tx,
                                      int ty,
                                      const House& house,
                                      const World& world,
                                      const Player& player,
                                      const std::vector<Chest>& chests,
                                      const std::vector<Furniture>& furniture,
                                      const ItemDatabase& itemDB,
                                      std::string* outReason) const
{
    const ItemData* data = itemDB.find(itemId);
    if (!data || !data->furniture.isFurniture)
    {
        return false;
    }
    const auto& spec = data->furniture;
    constexpr float ts = GameConst::TILE_SIZE;

    sf::Vector2f ppos = player.shape.getPosition();
    sf::Vector2f targetPos = { tx * ts, ty * ts };

    if (spec.insideOnly && !house.isInside)
    {
        if (outReason) *outReason = "Этот предмет можно ставить только в доме!";
        return false;
    }

    sf::FloatRect bounds(targetPos, { spec.width, spec.height });
    sf::FloatRect obstacle = spec.passable
        ? sf::FloatRect({ 0.f, 0.f }, { 0.f, 0.f })
        : sf::FloatRect({ targetPos.x + spec.obsOffsetX, targetPos.y + spec.obsOffsetY },
                        { spec.obsWidth, spec.obsHeight });

    if (house.isInside)
    {
        if (bounds.position.x < House::ROOM_X ||
            bounds.position.x + bounds.size.x > House::ROOM_X + House::ROOM_W ||
            bounds.position.y < House::ROOM_Y ||
            bounds.position.y + bounds.size.y > House::ROOM_Y + House::ROOM_H)
        {
            if (outReason) *outReason = "Нельзя ставить за пределы пола комнаты!";
            return false;
        }

        sf::FloatRect doorArea({ house.exitDoorPos.x - 28.f, house.exitDoorPos.y - 18.f }, { 56.f, 24.f });
        if (bounds.findIntersection(doorArea).has_value())
        {
            if (outReason) *outReason = "Нельзя перекрывать выход!";
            return false;
        }
    }
    else
    {
        if (tx < 0 || tx >= World::WIDTH || ty < 0 || ty >= World::HEIGHT)
        {
            return false;
        }

        int checkTilesX = static_cast<int>(std::ceil(bounds.size.x / ts));
        int checkTilesY = static_cast<int>(std::ceil(bounds.size.y / ts));
        for (int dy = 0; dy < checkTilesY; dy++)
        {
            for (int dx = 0; dx < checkTilesX; dx++)
            {
                int cx = tx + dx;
                int cy = ty + dy;
                if (cx >= 0 && cx < World::WIDTH && cy >= 0 && cy < World::HEIGHT)
                {
                    if (world.map[cy][cx].type == TileType::Water)
                    {
                        if (outReason) *outReason = "Нельзя ставить в воду!";
                        return false;
                    }
                    if (world.map[cy][cx].type == TileType::Farmland)
                    {
                        if (outReason) *outReason = "Нельзя ставить на огородные грядки!";
                        return false;
                    }
                }
            }
        }

        if (obstacle.size.x > 0.f && obstacle.size.y > 0.f)
        {
            for (const auto& obs : world.getObstacles())
            {
                if (obstacle.findIntersection(obs).has_value())
                {
                    if (outReason) *outReason = "Здесь уже есть препятствие!";
                    return false;
                }
            }
            for (const auto& obs : house.getExteriorObstacles())
            {
                if (obstacle.findIntersection(obs).has_value())
                {
                    if (outReason) *outReason = "Нельзя ставить в стены дома!";
                    return false;
                }
            }
        }
    }

    if (obstacle.size.x > 0.f && obstacle.size.y > 0.f)
    {
        sf::FloatRect pHitbox = player.getHitbox(ppos);
        if (obstacle.findIntersection(pHitbox).has_value())
        {
            if (outReason) *outReason = "Нельзя ставить под себя!";
            return false;
        }

        for (const auto& c : chests)
        {
            if (c.isInside == house.isInside)
            {
                sf::FloatRect cRect(c.position, { ts, ts });
                if (obstacle.findIntersection(cRect).has_value())
                {
                    if (outReason) *outReason = "Это место уже занято!";
                    return false;
                }
            }
        }

        for (const auto& f : furniture)
        {
            if (f.isInside == house.isInside && !f.isPassable(itemDB))
            {
                auto fObs = f.getObstacle(itemDB);
                if (obstacle.findIntersection(fObs).has_value())
                {
                    if (outReason) *outReason = "Это место уже занято!";
                    return false;
                }
            }
        }
    }

    return true;
}

bool PlacementSystem::tryPlaceFurnitureAt(const std::string& itemId,
                                         int tx,
                                         int ty,
                                         House& house,
                                         const World& world,
                                         Player& player,
                                         Inventory& inv,
                                         std::vector<Chest>& chests,
                                         std::vector<Furniture>& furniture,
                                         std::vector<FloatingText>& floatingTexts,
                                         const ItemDatabase& itemDB)
{
    std::string reason;
    if (!isPlacementValid(itemId, tx, ty, house, world, player, chests, furniture, itemDB, &reason))
    {
        if (!reason.empty())
        {
            FloatingText ft;
            ft.text = reason;
            ft.position = { tx * GameConst::TILE_SIZE, ty * GameConst::TILE_SIZE };
            ft.color = sf::Color(255, 120, 120);
            ft.timer = 1.4f;
            floatingTexts.push_back(ft);
        }
        return false;
    }

    sf::Vector2f targetPos = { tx * GameConst::TILE_SIZE, ty * GameConst::TILE_SIZE };
    const ItemData* d = itemDB.find(itemId);

    if (itemId == ItemId::Chest)
    {
        Chest c;
        c.slotCount = 18;
        c.type = ChestType::Wooden;
        c.position = targetPos;
        c.isInside = house.isInside;
        chests.push_back(c);
    }
    else
    {
        Furniture f;
        f.id = itemId;
        f.isInside = house.isInside;
        float ox = d ? d->furniture.originOffsetX : 0.f;
        float oy = d ? d->furniture.originOffsetY : 0.f;
        f.position = { targetPos.x + ox, targetPos.y + oy };
        furniture.push_back(f);
    }

    inv.removeItem(itemId, 1);

    FloatingText ft;
    ft.text = "+" + (d ? d->name : itemId) + " установлен!";
    ft.position = targetPos;
    ft.color = sf::Color(140, 255, 160);
    ft.timer = 1.4f;
    floatingTexts.push_back(ft);
    return true;
}

bool PlacementSystem::tryPlaceFurniture(const std::string& itemId,
                                       House& house,
                                       const World& world,
                                       Player& player,
                                       Inventory& inv,
                                       std::vector<Chest>& chests,
                                       std::vector<Furniture>& furniture,
                                       std::vector<FloatingText>& floatingTexts,
                                       const ItemDatabase& itemDB)
{
    sf::Vector2i tt = player.getTargetTileCoords();
    return tryPlaceFurnitureAt(itemId, tt.x, tt.y, house, world, player, inv, chests, furniture, floatingTexts, itemDB);
}

bool PlacementSystem::tryPickupFurniture(const House& house,
                                        Player& player,
                                        Inventory& inv,
                                        std::vector<Chest>& chests,
                                        std::vector<Furniture>& furniture,
                                        std::vector<FloatingText>& floatingTexts,
                                        const ItemDatabase& itemDB,
                                        Chest*& nearbyChest,
                                        int& nearbyFurnitureIdx,
                                        std::vector<DroppedItem>* droppedItems)
{
    sf::Vector2f ppos = player.shape.getPosition();
    sf::Vector2f checkPos = { ppos.x + 16.f + player.dirX * 28.f, ppos.y + 22.f + player.dirY * 28.f };

    if (hitTimer.getElapsedTime().asSeconds() > 1.2f)
    {
        hitCount = 0;
        hitTargetType = 0;
    }

    for (size_t i = 0; i < chests.size(); i++)
    {
        auto& c = chests[i];
        if (c.isInside == house.isInside)
        {
            sf::FloatRect bounds(c.position, { GameConst::TILE_SIZE, GameConst::TILE_SIZE });
            if (bounds.contains(checkPos) || (bounds.position.x - 16.f <= checkPos.x && checkPos.x <= bounds.position.x + bounds.size.x + 16.f &&
                                              bounds.position.y - 16.f <= checkPos.y && checkPos.y <= bounds.position.y + bounds.size.y + 16.f))
            {
                if (c.type == ChestType::ShippingBin)
                {
                    FloatingText ft;
                    ft.text = "Ящик сбыта товаров закреплён на ферме!";
                    ft.position = ppos;
                    ft.color = sf::Color(255, 140, 140);
                    ft.timer = 1.5f;
                    floatingTexts.push_back(ft);
                    return true;
                }

                bool hasItems = false;
                for (int s = 0; s < c.slotCount; s++)
                {
                    if (!c.inventory.getSlot(s).isEmpty())
                    {
                        hasItems = true;
                        break;
                    }
                }
                if (hasItems)
                {
                    FloatingText ft;
                    ft.text = "Сначала освободите сундук!";
                    ft.position = ppos;
                    ft.color = sf::Color(255, 120, 120);
                    ft.timer = 1.3f;
                    floatingTexts.push_back(ft);
                    return true;
                }

                if (hitTargetType != 1 || hitTargetIndex != i)
                {
                    hitCount = 0;
                    hitTargetType = 1;
                    hitTargetIndex = i;
                }

                hitCount++;
                hitTimer.restart();

                if (hitCount < 3)
                {
                    FloatingText ft;
                    ft.text = "Удар по сундуку (" + std::to_string(hitCount) + "/3)";
                    ft.position = c.position;
                    ft.color = sf::Color(255, 205, 90);
                    ft.timer = 0.9f;
                    floatingTexts.push_back(ft);
                    return true;
                }

                hitCount = 0;
                hitTargetType = 0;

                bool added = inv.addItem(ItemId::Chest, 1, itemDB.getMaxStack(ItemId::Chest));
                if (!added && droppedItems)
                {
                    droppedItems->push_back(DroppedItem{ Item{ ItemId::Chest, 1 }, ppos, 0.f });
                }
                chests.erase(chests.begin() + i);
                nearbyChest = nullptr;

                FloatingText ft;
                ft.text = added ? "Сундук убран в инвентарь!" : "Сундук выпал на землю!";
                ft.position = ppos;
                ft.color = sf::Color(255, 230, 130);
                ft.timer = 1.3f;
                floatingTexts.push_back(ft);
                return true;
            }
        }
    }

    for (size_t i = 0; i < furniture.size(); i++)
    {
        auto& f = furniture[i];
        if (f.isInside == house.isInside)
        {
            sf::FloatRect bounds = f.getBounds(itemDB);
            sf::FloatRect hitBox({ bounds.position.x - 12.f, bounds.position.y - 12.f },
                                 { bounds.size.x + 24.f, bounds.size.y + 24.f });
            if (hitBox.contains(checkPos))
            {
                if (hitTargetType != 2 || hitTargetIndex != i)
                {
                    hitCount = 0;
                    hitTargetType = 2;
                    hitTargetIndex = i;
                }

                hitCount++;
                hitTimer.restart();

                const ItemData* d = itemDB.find(f.id);
                std::string fName = (d ? d->name : f.id);

                if (hitCount < 3)
                {
                    FloatingText ft;
                    ft.text = fName + ": Удар (" + std::to_string(hitCount) + "/3)";
                    ft.position = { bounds.position.x, bounds.position.y };
                    ft.color = sf::Color(255, 205, 90);
                    ft.timer = 0.9f;
                    floatingTexts.push_back(ft);
                    return true;
                }

                hitCount = 0;
                hitTargetType = 0;

                std::string pickedId = f.id;
                bool added = inv.addItem(pickedId, 1, itemDB.getMaxStack(pickedId));
                if (!added && droppedItems)
                {
                    droppedItems->push_back(DroppedItem{ Item{ pickedId, 1 }, ppos, 0.f });
                }
                furniture.erase(furniture.begin() + i);
                nearbyFurnitureIdx = -1;

                FloatingText ft;
                ft.text = added ? (fName + " убран в инвентарь!") : (fName + " выпал на землю!");
                ft.position = ppos;
                ft.color = sf::Color(255, 230, 130);
                ft.timer = 1.3f;
                floatingTexts.push_back(ft);
                return true;
            }
        }
    }

    return false;
}
