#include "world/World.hpp"
#include "world/WorldGenerator.hpp"
#include "items/ItemIds.hpp"
#include "player/SkillSystem.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>

int CropSpec::stageForDay(int days) const
{
    if (stageByDay.empty()) return 4;
    int idx = std::clamp(days, 0, static_cast<int>(stageByDay.size()) - 1);
    return stageByDay[static_cast<size_t>(idx)];
}

World::World()
{
    generateNewMap(0);
}

const std::array<World::GardenPlot, 4>& World::getGardenPlots()
{
    static const std::array<GardenPlot, 4> plots = {{
        { 0,  2, 23,  8, 30, false, "Юго-западный участок" },
        { 1, 17, 23, 24, 30, true,  "Центральный огород" },
        { 2, 32, 11, 39, 18, false, "Восточный участок" },
        { 3, 42,  3, 48,  9, false, "Угловой участок" }
    }};
    return plots;
}

bool World::isPlotUnlocked(int plotId)
{
    for (const auto& p : getGardenPlots())
    {
        if (p.id == plotId) return p.unlocked;
    }
    return false;
}

const CropSpec& World::getCropSpec(CropType type)
{
    static const CropSpec berrySpec = {
        CropType::Berry,
        ItemId::Berry,
        2,
        ItemId::Seeds,
        30,
        5,
        { 1, 2, 3, 4 }
    };
    static const CropSpec chamomileSpec = {
        CropType::Chamomile,
        ItemId::Chamomile,
        2,
        ItemId::ChamomileSeeds,
        40,
        7,
        { 1, 2, 3, 3, 4 }
    };
    return (type == CropType::Chamomile) ? chamomileSpec : berrySpec;
}

void World::generateNewMap(int seed)
{
    WorldGenerator::generateFarm(*this, seed);
}

void World::updateGrowth()
{
    for (int y = 0; y < HEIGHT; y++)
    {
        for (int x = 0; x < WIDTH; x++)
        {
            Tile& t = map[y][x];
            if (t.type == TileType::Farmland)
            {
                if (t.plantStage > 0)
                {
                    t.emptyDays = 0;
                    t.overgrown = false;
                    if (t.watered && t.plantStage < 4)
                    {
                        t.daysGrown++;
                        t.plantStage = getCropSpec(t.cropType).stageForDay(t.daysGrown);
                    }
                }
                else
                {
                    if (!t.overgrown)
                    {
                        t.emptyDays++;
                        if (t.emptyDays >= 5)
                        {
                            t.overgrown = true;
                        }
                    }
                }
            }
            t.watered = false;
        }
    }

    for (auto& tr : trees)
    {
        if (tr.stage < 2)
        {
            tr.daysGrown++;
            if (tr.daysGrown >= 3 && tr.stage == 0)
            {
                tr.stage = 1;
                tr.hp = 2;
            }
            else if (tr.daysGrown >= 7 && tr.stage == 1)
            {
                tr.stage = 2;
                tr.hp = 4;
            }
        }
    }
}

WorldObject* World::getObjectAt(int tx, int ty)
{
    for (auto& obj : objects)
    {
        if (obj.tileX == tx && obj.tileY == ty)
            return &obj;
    }
    return nullptr;
}

bool World::removeObjectAt(int tx, int ty)
{
    for (auto it = objects.begin(); it != objects.end(); ++it)
    {
        if (it->tileX == tx && it->tileY == ty)
        {
            objects.erase(it);
            return true;
        }
    }
    return false;
}

bool World::isBorderForestTile(int tx, int ty)
{
    return (tx <= 1 || tx >= WIDTH - 2 || ty <= 1 || ty >= HEIGHT - 2);
}

bool World::hasTreeNear(int tx, int ty, int radius) const
{
    for (const auto& tr : trees)
    {
        sf::Vector2i tt = tr.getTileCoords(TILE_SIZE);
        if (std::abs(tt.x - tx) <= radius && std::abs(tt.y - ty) <= radius)
            return true;
    }
    return false;
}

std::vector<sf::FloatRect> World::getObstacles() const
{
    std::vector<sf::FloatRect> obs;

    for (int y = 0; y < HEIGHT; y++)
    {
        for (int x = 0; x < WIDTH; x++)
        {
            if (map[y][x].type == TileType::Water || x == 0 || x == WIDTH - 1 || y == 0 || y == HEIGHT - 1)
            {
                obs.push_back(sf::FloatRect({ x * TILE_SIZE, y * TILE_SIZE }, { TILE_SIZE, TILE_SIZE }));
            }
            else if (map[y][x].type == TileType::Fence)
            {
                bool connU = (y > 0 && map[y - 1][x].type == TileType::Fence);
                bool connD = (y + 1 < HEIGHT && map[y + 1][x].type == TileType::Fence);
                bool connL = (x > 0 && map[y][x - 1].type == TileType::Fence);
                bool connR = (x + 1 < WIDTH && map[y][x + 1].type == TileType::Fence);
                float left   = x * TILE_SIZE + (connL ? 0.f : 8.f);
                float right  = (x + 1) * TILE_SIZE - (connR ? 0.f : 8.f);
                float top    = y * TILE_SIZE + (connU ? 0.f : 8.f);
                float bottom = (y + 1) * TILE_SIZE - (connD ? 0.f : 6.f);
                obs.push_back(sf::FloatRect({ left, top }, { right - left, bottom - top }));
            }
        }
    }

    for (const auto& obj : objects)
    {
        if (obj.isSolid())
        {
            obs.push_back(obj.getBounds(TILE_SIZE));
        }
    }

    for (const auto& tr : trees)
    {
        if (tr.isSolid())
        {
            obs.push_back(tr.getTrunkBounds());
        }
    }

    return obs;
}

void World::interact(Player& player,
                     const std::string& itemId,
                     Inventory& inv,
                     std::vector<DroppedItem>& droppedItems,
                     bool isRaining,
                     SkillSystem* skills,
                     InteractionFeedback* feedback)
{
    auto emitSound = [&](GameSoundEvent ev) {
        if (feedback) feedback->addSound(ev);
    };
    auto emitText = [&](const std::string& text, sf::Vector2f pos, sf::Color col, float dur = 1.6f) {
        if (feedback) feedback->addText(text, pos, col, dur);
    };

    auto grantXp = [&](SkillType type, int amount) {
        if (!skills) return;
        int newLevel = 0;
        if (skills->addXp(type, amount, newLevel))
        {
            emitSound(GameSoundEvent::LevelUp);
            sf::Vector2f ppos = player.shape.getPosition();
            emitText("Новый уровень: " + SkillSystem::getSkillName(type) + " " + std::to_string(newLevel) + "!",
                     { ppos.x - 45.f, ppos.y - 36.f }, sf::Color(255, 225, 85), 2.6f);
        }
    };

    auto rollBonus = [&](float chance) -> bool {
        if (chance <= 0.f) return false;
        return (static_cast<float>(std::rand() % 1000) / 1000.f) < chance;
    };

    auto harvestCropTile = [&](Tile& tile, int tx, int ty) {
        if (tile.plantStage == 4)
        {
            float dropX = tx * TILE_SIZE + 4.f;
            float dropY = ty * TILE_SIZE + 4.f;
            ItemQuality q = skills ? skills->rollCropQuality() : ItemQuality::Normal;
            const CropSpec& spec = getCropSpec(tile.cropType);

            droppedItems.push_back(DroppedItem{ Item{ spec.harvestItemId, spec.harvestCount, q }, { dropX, dropY }, 0.f });
            if (!spec.seedItemId.empty() && (std::rand() % 100) < spec.seedDropChancePct)
            {
                droppedItems.push_back(DroppedItem{ Item{ spec.seedItemId, 1 }, { dropX + 8.f, dropY - 8.f }, 0.f });
            }
            if (skills)
            {
                skills->stats.cropsHarvested += spec.harvestCount;
                if (tile.cropType == CropType::Chamomile) skills->stats.chamomileHarvested += spec.harvestCount;
                else skills->stats.berriesHarvested += spec.harvestCount;
                if (q == ItemQuality::Silver) skills->stats.silverItemsFound += spec.harvestCount;
                else if (q == ItemQuality::Gold) skills->stats.goldItemsFound += spec.harvestCount;
            }
            grantXp(SkillType::Herbalism, spec.harvestXp);
        }
        tile.plantStage = 0;
        tile.cropType = CropType::Berry;
        tile.watered = false;
        tile.daysGrown = 0;
        tile.emptyDays = 0;
        tile.overgrown = false;
        emitSound(GameSoundEvent::Rustle);
    };

    sf::Vector2i tc = player.getTileCoords();
    int targetX = tc.x + player.dirX;
    int targetY = tc.y + player.dirY;

    if (targetX < 0 || targetX >= WIDTH || targetY < 0 || targetY >= HEIGHT)
    {
        return;
    }

    float targetCenterX = targetX * TILE_SIZE + TILE_SIZE / 2.f;

    // 1. Рубка дерева
    for (auto it = trees.begin(); it != trees.end(); ++it)
    {
        sf::Vector2i trTile = it->getTileCoords(TILE_SIZE);
        if (targetX == trTile.x && targetY == trTile.y)
        {
            if (isBorderForestTile(trTile.x, trTile.y))
            {
                if (itemId == ItemId::Axe)
                {
                    emitText("Густой лес: дальше не пройти",
                             { targetCenterX - 75.f, targetY * TILE_SIZE - 14.f },
                             sf::Color(220, 220, 180));
                }
                return;
            }
            if (itemId == ItemId::Axe)
            {
                it->hp--;
                sf::FloatRect trunk = it->getTrunkBounds();
                sf::Vector2f dropPos = { trunk.position.x, trunk.position.y };

                if (it->hp <= 0)
                {
                    float bonusChance = skills ? skills->getForagingBonusDropChance() : 0.f;
                    if (it->stage == 2)
                    {
                        int woodCount = 4 + (rollBonus(bonusChance) ? 1 : 0);
                        droppedItems.push_back(DroppedItem{ Item{ ItemId::Wood, woodCount }, dropPos, 0.f });
                        int acornCount = (std::rand() % 100 < 50) ? 2 : 1;
                        droppedItems.push_back(DroppedItem{ Item{ ItemId::Acorn, acornCount }, { dropPos.x + 8.f, dropPos.y - 6.f }, 0.f });
                        if (skills) skills->stats.treesChopped++;
                        grantXp(SkillType::Foraging, 10);
                    }
                    else if (it->stage == 1)
                    {
                        int woodCount = 2 + (rollBonus(bonusChance) ? 1 : 0);
                        droppedItems.push_back(DroppedItem{ Item{ ItemId::Wood, woodCount }, dropPos, 0.f });
                        droppedItems.push_back(DroppedItem{ Item{ ItemId::Acorn, 1 }, dropPos, 0.f });
                        grantXp(SkillType::Foraging, 5);
                    }
                    else
                    {
                        droppedItems.push_back(DroppedItem{ Item{ ItemId::Acorn, 1 }, dropPos, 0.f });
                        grantXp(SkillType::Foraging, 2);
                    }
                    trees.erase(it);
                }
            }
            return;
        }
    }

    // 2. Камни, пни и сорняки
    WorldObject* obj = getObjectAt(targetX, targetY);
    if (obj != nullptr)
    {
        sf::Vector2f dropPos = { targetX * TILE_SIZE + 4.f, targetY * TILE_SIZE + 4.f };

        if (obj->type == ObjectType::Rock)
        {
            if (itemId == ItemId::Pickaxe)
            {
                obj->hp--;
                if (obj->hp <= 0)
                {
                    float bonusChance = skills ? skills->getForagingBonusDropChance() : 0.f;
                    int dropCount = ((obj->variant == 3) ? 2 : 1) + (rollBonus(bonusChance) ? 1 : 0);
                    removeObjectAt(targetX, targetY);
                    droppedItems.push_back(DroppedItem{ Item{ ItemId::Stone, dropCount }, dropPos, 0.f });
                    if (skills) skills->stats.rocksBroken++;
                    grantXp(SkillType::Foraging, 4);
                }
            }
            return;
        }
        else if (obj->type == ObjectType::Stump)
        {
            if (itemId == ItemId::Axe)
            {
                obj->hp--;
                if (obj->hp <= 0)
                {
                    float bonusChance = skills ? skills->getForagingBonusDropChance() : 0.f;
                    int woodCount = 2 + (rollBonus(bonusChance) ? 1 : 0);
                    removeObjectAt(targetX, targetY);
                    droppedItems.push_back(DroppedItem{ Item{ ItemId::Wood, woodCount }, dropPos, 0.f });
                    grantXp(SkillType::Foraging, 5);
                }
            }
            return;
        }
        else if (obj->type == ObjectType::Weed)
        {
            if (itemId == ItemId::Hoe || itemId == ItemId::Axe || itemId.empty())
            {
                obj->hp--;
                if (obj->hp <= 0)
                {
                    removeObjectAt(targetX, targetY);
                    droppedItems.push_back(DroppedItem{ Item{ ItemId::Fiber, 1 }, dropPos, 0.f });
                    emitSound(GameSoundEvent::Rustle);
                    if (skills) skills->stats.weedsCleared++;
                    grantXp(SkillType::Foraging, 2);
                }
            }
            return;
        }
    }

    // 3. Действие с грядкой / землей
    Tile& t = map[targetY][targetX];
    if (t.type == TileType::Water) return;

    auto showNotice = [&](const std::string& msg, sf::Color col = sf::Color(255, 195, 130)) {
        emitText(msg, { targetCenterX - 80.f, targetY * TILE_SIZE - 14.f }, col);
    };

    if (itemId == ItemId::Hoe)
    {
        if (t.type == TileType::Fence)
        {
            showNotice(isPlotUnlocked(t.plotId) ? "Забор нельзя сломать" : "Участок закрыт (нужен крафт)");
        }
        else if (t.type == TileType::Grass)
        {
            showNotice("Грядки можно делать только в огородном загоне");
        }
        else if (t.type == TileType::Farmland)
        {
            if (!isPlotUnlocked(t.plotId))
            {
                showNotice("Этот огородный участок пока закрыт");
                return;
            }
            if (t.overgrown)
            {
                t.overgrown = false;
                t.emptyDays = 0;
                t.plantStage = 0;
                t.daysGrown = 0;
                t.watered = isRaining;
                emitSound(GameSoundEvent::Rustle);
                grantXp(SkillType::Herbalism, 1);
            }
            else if (t.plantStage > 0)
            {
                harvestCropTile(t, targetX, targetY);
            }
        }
        else if (t.type == TileType::Path)
        {
            showNotice("Тропинку нельзя разрушить!");
        }
    }
    else if (itemId == ItemId::Seeds || itemId == ItemId::ChamomileSeeds)
    {
        if (t.type == TileType::Farmland && !isPlotUnlocked(t.plotId))
        {
            showNotice("Этот огородный участок пока закрыт");
            return;
        }
        if (t.type == TileType::Farmland && t.overgrown)
        {
            showNotice("Грядка заросла — сначала взрыхлите мотыгой!");
            return;
        }
        if (t.type == TileType::Farmland && t.plantStage == 0 && inv.countItem(itemId) > 0)
        {
            if (hasTreeNear(targetX, targetY, 1))
            {
                showNotice("Рядом с саженцем сажать нельзя");
                return;
            }
            t.plantStage = 1;
            t.cropType = (itemId == ItemId::ChamomileSeeds) ? CropType::Chamomile : CropType::Berry;
            t.daysGrown = 0;
            t.emptyDays = 0;
            inv.removeItem(itemId, 1);
            if (!skills || !rollBonus(skills->getHerbalismEnergySaveChance()))
                player.useEnergy(1.f);
            emitSound(GameSoundEvent::Rustle);
            if (skills) skills->stats.cropsPlanted++;
            grantXp(SkillType::Herbalism, 2);
        }
    }
    else if (itemId == ItemId::Acorn)
    {
        if (inv.countItem(ItemId::Acorn) > 0)
        {
            if (t.type == TileType::Farmland || t.type == TileType::Fence)
            {
                showNotice("Саженцы нельзя сажать на грядки и заборы");
                return;
            }
            if (t.type != TileType::Grass || isBorderForestTile(targetX, targetY))
            {
                showNotice("Здесь нельзя посадить саженец");
                return;
            }
            bool occupied = (getObjectAt(targetX, targetY) != nullptr) || hasTreeNear(targetX, targetY, 1);
            if (occupied)
            {
                showNotice("Рядом уже есть дерево или препятствие");
                return;
            }
            bool nearCrop = false;
            for (int dy = -1; dy <= 1 && !nearCrop; ++dy)
            {
                for (int dx = -1; dx <= 1; ++dx)
                {
                    int nx = targetX + dx;
                    int ny = targetY + dy;
                    if (nx >= 0 && nx < WIDTH && ny >= 0 && ny < HEIGHT &&
                        (map[ny][nx].type == TileType::Farmland || map[ny][nx].type == TileType::Fence || map[ny][nx].plantStage > 0))
                    {
                        nearCrop = true;
                        break;
                    }
                }
            }
            if (nearCrop)
            {
                showNotice("Рядом с огородными зонами сажать нельзя");
                return;
            }

            Tree sapling = Tree::createAtTile(targetX, targetY, 1, 0);
            trees.push_back(sapling);
            inv.removeItem(ItemId::Acorn, 1);
            if (!skills || !rollBonus(skills->getForagingEnergySaveChance()))
                player.useEnergy(1.f);
            emitSound(GameSoundEvent::Rustle);
            grantXp(SkillType::Foraging, 2);
        }
    }
    else if (itemId == ItemId::WateringCan)
    {
        if (t.type == TileType::Farmland && !t.overgrown && isPlotUnlocked(t.plotId) && !t.watered && player.waterLevel > 0)
        {
            t.watered = true;
            player.waterLevel--;
            grantXp(SkillType::Herbalism, 1);
            if (player.waterLevel == 0)
            {
                sf::Vector2f ppos = player.shape.getPosition();
                emitText("Вода в лейке закончилась!",
                         { ppos.x - 50.f, ppos.y - 22.f },
                         sf::Color(145, 215, 255), 1.8f);
            }
        }
        else if (t.type == TileType::Farmland && t.overgrown)
        {
            showNotice("Сначала взрыхлите заросшую грядку мотыгой");
        }
    }
    else if (itemId.empty())
    {
        if (t.type == TileType::Farmland && !t.overgrown && t.plantStage == 4)
        {
            harvestCropTile(t, targetX, targetY);
        }
        else if (t.type == TileType::Fence && !isPlotUnlocked(t.plotId))
        {
            showNotice("Закрытый участок (откроется позже)");
        }
    }
}
