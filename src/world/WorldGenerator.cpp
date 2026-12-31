#include "world/WorldGenerator.hpp"
#include "world/World.hpp"
#include <SFML/System/Vector2.hpp>
#include <algorithm>
#include <cmath>
#include <vector>

void WorldGenerator::generateFarm(World& world, int seed)
{
    world.objects.clear();
    world.trees.clear();

    // 1. Инициализация тайлов травы (взвешенное распределение 8 вариантов из grass_atlas)
    for (int y = 0; y < World::HEIGHT; y++)
    {
        for (int x = 0; x < World::WIDTH; x++)
        {
            Tile& t = world.map[y][x];
            t.type = TileType::Grass;
            t.watered = false;
            t.plantStage = 0;
            t.cropType = CropType::Berry;
            t.daysGrown = 0;
            t.overgrown = false;
            t.emptyDays = 0;
            t.plotId = -1;

            int hash = (((x + seed * 13) * 73856093) ^ ((y + seed * 17) * 19349663)) & 0x7FFFFFFF;
            int roll = hash % 100;
            int v = 0;
            if (roll < 44) v = 0;
            else if (roll < 69) v = 1;
            else if (roll < 83) v = 2;
            else if (roll < 90) v = 3;
            else if (roll < 95) v = 4;
            else if (roll < 97) v = 5;
            else if (roll < 99) v = 6;
            else v = 7;
            t.variant = v;
        }
    }

    // 2. Водоемы природной изогнутой формы
    auto paintPondRows = [&](int startY, const std::vector<std::pair<int, int>>& spans) {
        for (size_t i = 0; i < spans.size(); ++i)
        {
            int py = startY + static_cast<int>(i);
            if (py <= 1 || py >= World::HEIGHT - 2) continue;
            for (int px = spans[i].first; px <= spans[i].second; ++px)
            {
                if (px > 1 && px < World::WIDTH - 2)
                {
                    world.map[py][px].type = TileType::Water;
                }
            }
        }
    };

    paintPondRows(10, {
        { 23, 27 },
        { 21, 29 },
        { 20, 29 },
        { 20, 28 },
        { 21, 27 },
        { 21, 26 },
        { 22, 25 },
        { 23, 25 }
    });

    paintPondRows(30, {
        { 36, 41 },
        { 34, 43 },
        { 33, 43 },
        { 33, 42 },
        { 34, 41 },
        { 35, 42 },
        { 35, 42 },
        { 36, 41 },
        { 37, 40 }
    });

    // 2.5. Извилистые грунтовые тропинки
    auto stampPath2x2 = [&](int cx, int cy) {
        for (int dy = 0; dy <= 1; ++dy)
        {
            for (int dx = 0; dx <= 1; ++dx)
            {
                int nx = cx + dx;
                int ny = cy + dy;
                if (nx < 1 || nx >= World::WIDTH - 1 || ny < 1 || ny >= World::HEIGHT - 1) continue;
                if (nx >= 2 && nx <= 10 && ny >= 1 && ny <= 9) continue;
                if (world.map[ny][nx].type == TileType::Water) continue;
                world.map[ny][nx].type = TileType::Path;
            }
        }
    };

    auto drawWindingPath = [&](const std::vector<sf::Vector2i>& pts) {
        for (size_t i = 0; i + 1 < pts.size(); ++i)
        {
            int x0 = pts[i].x, y0 = pts[i].y;
            int x1 = pts[i + 1].x, y1 = pts[i + 1].y;
            int steps = std::max(std::abs(x1 - x0), std::abs(y1 - y0)) * 2;
            steps = std::max(1, steps);
            for (int s = 0; s <= steps; ++s)
            {
                float t = static_cast<float>(s) / static_cast<float>(steps);
                int px = static_cast<int>(std::round(x0 + (x1 - x0) * t));
                int py = static_cast<int>(std::round(y0 + (y1 - y0) * t));
                stampPath2x2(px, py);
            }
        }
    };

    drawWindingPath({ { 6, 10 }, { 9, 11 }, { 12, 12 }, { 15, 11 } });
    drawWindingPath({ { 15, 11 }, { 17, 9 }, { 20, 7 }, { 24, 5 }, { 26, 3 }, { 26, 1 } });
    drawWindingPath({ { 15, 12 }, { 17, 16 }, { 20, 19 }, { 26, 21 }, { 32, 20 }, { 38, 22 }, { 44, 21 }, { 49, 22 } });
    drawWindingPath({ { 9, 12 }, { 8, 17 }, { 10, 21 }, { 9, 26 }, { 12, 31 }, { 15, 36 }, { 18, 40 }, { 19, 43 } });

    // 2.7. Четыре огороженных огородных загона (открыт только центральный участок #1)
    for (const auto& plot : World::getGardenPlots())
    {
        for (int py = plot.y0; py <= plot.y1; ++py)
        {
            for (int px = plot.x0; px <= plot.x1; ++px)
            {
                bool isBorder = (px == plot.x0 || px == plot.x1 || py == plot.y0 || py == plot.y1);
                if (isBorder)
                {
                    if (plot.unlocked && px == plot.x0 && (py == 26 || py == 27))
                    {
                        world.map[py][px].type = TileType::Grass;
                        world.map[py][px].plotId = -1;
                    }
                    else
                    {
                        world.map[py][px].type = TileType::Fence;
                        world.map[py][px].plotId = plot.id;
                    }
                }
                else
                {
                    Tile& t = world.map[py][px];
                    t.type = TileType::Farmland;
                    t.overgrown = true;
                    t.emptyDays = 5;
                    t.watered = false;
                    t.plantStage = 0;
                    t.daysGrown = 0;
                    t.plotId = plot.id;
                }
            }
        }
    }

    // 3. Пограничный вековой лес по периметру карты
    auto isPathExitGap = [&](int tx, int ty) {
        if (ty == 1 && tx >= 25 && tx <= 28) return true;
        if (tx == World::WIDTH - 2 && ty >= 21 && ty <= 24) return true;
        if (ty == World::HEIGHT - 2 && tx >= 18 && tx <= 21) return true;
        return false;
    };

    auto tryAddTree = [&](int tx, int ty, int hp = 4, int stage = 2) {
        if (tx < 0 || tx > World::WIDTH || ty < 0 || ty > World::HEIGHT) return;
        if (tx < World::WIDTH && ty < World::HEIGHT && world.map[ty][tx].type != TileType::Grass) return;
        if (isPathExitGap(tx, ty)) return;
        for (const auto& existing : world.trees)
        {
            sf::Vector2i et = existing.getTileCoords(World::TILE_SIZE);
            if (et.x == tx && et.y == ty) return;
        }
        world.trees.push_back(Tree::createAtTile(tx, ty, hp, stage));
    };

    for (int x = 0; x < World::WIDTH; x += 2)
    {
        if (x < 2 || x > 11) tryAddTree(x, 0);
        if (x >= 13 && x + 1 <= World::WIDTH - 2) tryAddTree(x + 1, 1);
        tryAddTree(x, World::HEIGHT - 1);
        if (x + 1 < World::WIDTH - 1) tryAddTree(x + 1, World::HEIGHT - 2);
        tryAddTree(x, World::HEIGHT);
        tryAddTree(x + 1, World::HEIGHT);
    }
    tryAddTree(World::WIDTH, World::HEIGHT);
    for (int y = 0; y < World::HEIGHT; y += 2)
    {
        tryAddTree(0, y);
        if (y >= 12 && y + 1 <= World::HEIGHT - 2) tryAddTree(1, y + 1);
        tryAddTree(World::WIDTH - 1, y);
        if (y >= 2 && y + 1 <= World::HEIGHT - 2) tryAddTree(World::WIDTH - 2, y + 1);
    }
    tryAddTree(World::WIDTH - 1, World::HEIGHT - 1);

    // 4. Деревья на ферме (52x46)
    world.trees.push_back(Tree::createAtTile(3, 18, 4));
    world.trees.push_back(Tree::createAtTile(15, 5, 4));
    world.trees.push_back(Tree::createAtTile(31, 7, 4));
    world.trees.push_back(Tree::createAtTile(28, 25, 4));
    world.trees.push_back(Tree::createAtTile(15, 23, 4));

    world.trees.push_back(Tree::createAtTile(38, 6, 4));
    world.trees.push_back(Tree::createAtTile(46, 13, 4));
    world.trees.push_back(Tree::createAtTile(40, 14, 4));
    world.trees.push_back(Tree::createAtTile(46, 27, 4));
    world.trees.push_back(Tree::createAtTile(27, 28, 4));
    world.trees.push_back(Tree::createAtTile(25, 38, 4));
    world.trees.push_back(Tree::createAtTile(46, 39, 4));
    world.trees.push_back(Tree::createAtTile(4, 41, 4));

    world.trees.push_back(Tree::createAtTile(35, 8, 1));
    world.trees.push_back(Tree::createAtTile(44, 17, 0));
    world.trees.push_back(Tree::createAtTile(31, 25, 1));
    world.trees.push_back(Tree::createAtTile(29, 36, 0));

    // 4.5. Зарезервированная зона
    auto inReservedZone = [&](int x, int y) {
        if (x <= 12 && y <= 11) return true;
        if (x >= 12 && x <= 16 && y == 10) return true;
        if (x >= 19 && x <= 30 && y >= 9 && y <= 18) return true;
        if (x >= 32 && x <= 44 && y >= 29 && y <= 40) return true;
        for (const auto& plot : World::getGardenPlots())
        {
            if (x >= plot.x0 - 1 && x <= plot.x1 + 1 && y >= plot.y0 - 1 && y <= plot.y1 + 1)
                return true;
        }
        for (const auto& tr : world.trees)
        {
            sf::Vector2i tt = tr.getTileCoords(World::TILE_SIZE);
            if (x == tt.x && y == tt.y)
                return true;
        }
        return false;
    };

    // 5. Объекты расчистки (камни, пни, сорняки)
    for (int y = 1; y < World::HEIGHT - 1; y++)
    {
        for (int x = 1; x < World::WIDTH - 1; x++)
        {
            if (world.map[y][x].type != TileType::Grass) continue;
            if (inReservedZone(x, y)) continue;

            int h = (((x + seed * 7) * 45211) ^ ((y + seed * 19) * 982451)) & 0x7FFFFFFF;
            int r = h % 100;
            bool isQuarry = (x >= 4 && x <= 14 && y >= 27 && y <= 39);

            if (isQuarry)
            {
                if (r < 22)
                {
                    WorldObject rock;
                    rock.tileX = x;
                    rock.tileY = y;
                    rock.type = ObjectType::Rock;
                    rock.variant = (h / 7) % 2;
                    rock.hp = 1;
                    rock.maxHp = 1;
                    world.objects.push_back(rock);
                }
                else if (r < 27)
                {
                    WorldObject stump;
                    stump.tileX = x;
                    stump.tileY = y;
                    stump.type = ObjectType::Stump;
                    stump.hp = 1;
                    stump.maxHp = 1;
                    world.objects.push_back(stump);
                }
                else if (r < 35)
                {
                    WorldObject weed;
                    weed.tileX = x;
                    weed.tileY = y;
                    weed.type = ObjectType::Weed;
                    weed.hp = 1;
                    weed.maxHp = 1;
                    weed.variant = (h / 13) % 3;
                    world.objects.push_back(weed);
                }
            }
            else
            {
                if (r < 7)
                {
                    WorldObject rock;
                    rock.tileX = x;
                    rock.tileY = y;
                    rock.type = ObjectType::Rock;
                    rock.variant = (h / 7) % 2;
                    rock.hp = 1;
                    rock.maxHp = 1;
                    world.objects.push_back(rock);
                }
                else if (r < 17)
                {
                    WorldObject weed;
                    weed.tileX = x;
                    weed.tileY = y;
                    weed.type = ObjectType::Weed;
                    weed.hp = 1;
                    weed.maxHp = 1;
                    weed.variant = (h / 13) % 3;
                    world.objects.push_back(weed);
                }
            }
        }
    }
}
