#include "world/World.hpp"
#include "core/SoundManager.hpp"
#include "player/SkillSystem.hpp"
#include <iostream>
#include <cstdlib>
#include <cmath>

// ============================================
// КОНСТРУКТОР
// ============================================
World::World()
{
    // 1. Трава (новый атлас из grass_15: 8 вариантов 32x32)
    if (!grassTexture.loadFromFile("assets/sprites/grass_atlas.png"))
    {
        if (!grassTexture.loadFromFile("assets/sprites/grass.png"))
        {
            std::cerr << "World: cannot load grass texture" << std::endl;
        }
    }
    grassSprite = std::make_unique<sf::Sprite>(grassTexture);
    if (grassTexture.getSize().x <= 32 && grassTexture.getSize().y <= 32)
    {
        grassSprite->setScale({ 2.f, 2.f });
    }
    else
    {
        grassSprite->setScale({ 1.f, 1.f });
    }

    // 1.5. Тропинки (автотайл-атлас 192x96)
    if (!pathTexture.loadFromFile("assets/sprites/path_atlas.png"))
    {
        std::cerr << "World: cannot load path_atlas.png" << std::endl;
    }
    pathSprite = std::make_unique<sf::Sprite>(pathTexture);
    pathSprite->setScale({ 1.f, 1.f });

    // 2. Грядка (бороздчатый атлас 96x96 в стиле грядок/клумб)
    if (!farmlandTexture.loadFromFile("assets/sprites/farmland_furrowed.png"))
    {
        if (!farmlandTexture.loadFromFile("assets/sprites/farmland_tile.png"))
        {
            if (!farmlandTexture.loadFromFile("assets/sprites/farmland.png"))
            {
                std::cerr << "World: cannot load farmland texture" << std::endl;
            }
        }
    }
    farmlandSprite = std::make_unique<sf::Sprite>(farmlandTexture);
    if (farmlandTexture.getSize().x > 48)
    {
        farmlandSprite->setScale({ 1.f, 1.f });
    }
    else
    {
        farmlandSprite->setScale({ 2.f, 2.f });
    }

    // 3. Вода (тайлсет с берегами и прозрачной окантовкой)
    if (!waterTexture.loadFromFile("assets/sprites/water_tile_alpha.png"))
    {
        if (!waterTexture.loadFromFile("assets/sprites/water_tile.png"))
        {
            std::cerr << "World: cannot load water_tile texture" << std::endl;
        }
    }
    waterSprite = std::make_unique<sf::Sprite>(waterTexture);
    waterSprite->setScale({ 2.f, 2.f });

    // 4. Декорации (камни, сорняки, пни)
    if (!decorTexture.loadFromFile("assets/sprites/outdoor_decor.png"))
    {
        std::cerr << "World: cannot load outdoor_decor.png" << std::endl;
    }
    decorSprite = std::make_unique<sf::Sprite>(decorTexture);
    decorSprite->setScale({ 2.f, 2.f });

    // 5. Деревья
    if (!treeTexture.loadFromFile("assets/sprites/tree.png"))
    {
        std::cerr << "World: cannot load tree.png" << std::endl;
    }
    treeSprite = std::make_unique<sf::Sprite>(treeTexture);
    treeSprite->setScale({ 2.f, 2.f });

    // Саженцы дуба
    if (!saplingTexture.loadFromFile("assets/sprites/sapling.png"))
    {
        std::cerr << "World: cannot load sapling.png" << std::endl;
    }
    saplingSprite = std::make_unique<sf::Sprite>(saplingTexture);

    // 6. Посевы ягод (4 стадии)
    if (!cropsTexture.loadFromFile("assets/sprites/crops.png"))
    {
        std::cerr << "World: cannot load crops.png" << std::endl;
    }
    cropsSprite = std::make_unique<sf::Sprite>(cropsTexture);
    cropsSprite->setScale({ 2.f, 2.f });

    // 7. Посевы ромашки (4 стадии: семена -> New Piskel 5 -> New Piskel 6 -> цветущая ромашка)
    if (!chamomileTexture.loadFromFile("assets/sprites/crops/chamomile/chamomile_strip.png"))
    {
        std::cerr << "World: cannot load chamomile_strip.png" << std::endl;
    }
    chamomileSprite = std::make_unique<sf::Sprite>(chamomileTexture);
    chamomileSprite->setScale({ 1.f, 1.f });

    // Лунка присыпанной земли для свежепосаженных семян
    if (seedMoundTexture.loadFromFile("assets/sprites/seed_mound.png"))
    {
        seedMoundSprite = std::make_unique<sf::Sprite>(seedMoundTexture);
        seedMoundSprite->setScale({ 1.f, 1.f });
    }
    if (furrowFillTexture.loadFromFile("assets/sprites/furrow_fill.png"))
    {
        furrowFillSprite = std::make_unique<sf::Sprite>(furrowFillTexture);
        furrowFillSprite->setScale({ 1.f, 1.f });
    }
    if (fenceTexture.loadFromFile("assets/sprites/fence_atlas.png"))
    {
        fenceSprite = std::make_unique<sf::Sprite>(fenceTexture);
    }
    if (overgrownSoilTexture.loadFromFile("assets/sprites/overgrown_soil.png"))
    {
        overgrownSoilSprite = std::make_unique<sf::Sprite>(overgrownSoilTexture);
    }

    // Генерация карты
    generateNewMap(0);
}

const std::array<World::GardenPlot, 4>& World::getGardenPlots()
{
    static const std::array<GardenPlot, 4> plots = {{
        { 0,  2, 23,  8, 30, false, "Юго-западный участок" }, // Закрыт
        { 1, 17, 23, 24, 30, true,  "Центральный огород" },   // Открыт со старта (вход слева со стороны тропы)
        { 2, 32, 11, 39, 18, false, "Восточный участок" },    // Закрыт
        { 3, 42,  3, 48,  9, false, "Угловой участок" }       // Закрыт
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

// ============================================
// ГЕНЕРАЦИЯ КАРТЫ
// ============================================
void World::generateNewMap(int seed)
{
    // Очистка старых объектов и деревьев
    objects.clear();
    trees.clear();

    // 1. Инициализация тайлов травы (взвешенное распределение 8 вариантов из grass_atlas)
    for (int y = 0; y < HEIGHT; y++)
    {
        for (int x = 0; x < WIDTH; x++)
        {
            map[y][x].type = 0; // трава
            map[y][x].watered = false;
            map[y][x].plantStage = 0;
            map[y][x].daysGrown = 0;
            map[y][x].overgrown = false;
            map[y][x].emptyDays = 0;
            map[y][x].plotId = -1;
            int hash = (((x + seed * 13) * 73856093) ^ ((y + seed * 17) * 19349663)) & 0x7FFFFFFF;
            int roll = hash % 100;
            int v = 0;
            if (roll < 44) v = 0;       // Основная густая трава
            else if (roll < 69) v = 1;  // Вариант густой травы
            else if (roll < 83) v = 2;  // Сочные стебли
            else if (roll < 90) v = 3;  // Пышные пучки
            else if (roll < 95) v = 4;  // Луговая трава
            else if (roll < 97) v = 5;  // Лёгкие мелкие цветочки
            else if (roll < 99) v = 6;  // Солнечная лужайка
            else v = 7;                 // Мягкий мох
            map[y][x].variant = v;
        }
    }

    // 2. Водоемы природной изогнутой формы (верхний пруд-полумесяц и юго-восточное озеро с бухтой)
    auto paintPondRows = [&](int startY, const std::vector<std::pair<int, int>>& spans) {
        for (size_t i = 0; i < spans.size(); ++i)
        {
            int py = startY + static_cast<int>(i);
            if (py <= 1 || py >= HEIGHT - 2) continue;
            for (int px = spans[i].first; px <= spans[i].second; ++px)
            {
                if (px > 1 && px < WIDTH - 2)
                {
                    map[py][px].type = 2;
                }
            }
        }
    };

    // Верхний изогнутый пруд-полумесяц (x: 20..29, y: 10..17 — больше и естественнее)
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

    // Юго-восточное лесное озеро с бухтой (x: 33..43, y: 30..38)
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

    // 2.5. Извилистые грунтовые тропинки (ведут к будущим соседним локациям)
    auto stampPath2x2 = [&](int cx, int cy) {
        for (int dy = 0; dy <= 1; ++dy)
        {
            for (int dx = 0; dx <= 1; ++dx)
            {
                int nx = cx + dx;
                int ny = cy + dy;
                if (nx < 1 || nx >= WIDTH - 1 || ny < 1 || ny >= HEIGHT - 1) continue;
                // Не затираем дом, двор перед дверью или водоемы
                if (nx >= 2 && nx <= 10 && ny >= 1 && ny <= 9) continue;
                if (map[ny][nx].type == 2) continue;
                map[ny][nx].type = 3; // Тропинка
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

    // Тропа от веранды дома к развилке у доски заказов
    drawWindingPath({ { 6, 10 }, { 9, 11 }, { 12, 12 }, { 15, 11 } });
    // Северная извилистая тропа (будущий выход в Деревню Алхимиков)
    drawWindingPath({ { 15, 11 }, { 17, 9 }, { 20, 7 }, { 24, 5 }, { 26, 3 }, { 26, 1 } });
    // Восточная извилистая тропа (будущий выход в Древний лес)
    drawWindingPath({ { 15, 12 }, { 17, 16 }, { 20, 19 }, { 26, 21 }, { 32, 20 }, { 38, 22 }, { 44, 21 }, { 49, 22 } });
    // Юго-западная тропа вдоль карьера (будущий выход в Руины и Шахту)
    drawWindingPath({ { 9, 12 }, { 8, 17 }, { 10, 21 }, { 9, 26 }, { 12, 31 }, { 15, 36 }, { 18, 40 }, { 19, 43 } });

    // 2.7. Четыре огороженных огородных загона (открыт только центральный участок #1)
    for (const auto& plot : getGardenPlots())
    {
        for (int py = plot.y0; py <= plot.y1; ++py)
        {
            for (int px = plot.x0; px <= plot.x1; ++px)
            {
                bool isBorder = (px == plot.x0 || px == plot.x1 || py == plot.y0 || py == plot.y1);
                if (isBorder)
                {
                    // Открытый вход (2 клетки на левой стороне со стороны центральной тропинки) только для стартового участка #1
                    if (plot.unlocked && px == plot.x0 && (py == 26 || py == 27))
                    {
                        map[py][px].type = 0;
                        map[py][px].plotId = -1;
                    }
                    else
                    {
                        map[py][px].type = 4; // Забор
                        map[py][px].plotId = plot.id;
                    }
                }
                else
                {
                    // Внутренние грядки на День 1 заросшие — требуется мотыга!
                    map[py][px].type = 1;
                    map[py][px].overgrown = true;
                    map[py][px].emptyDays = 5;
                    map[py][px].watered = false;
                    map[py][px].plantStage = 0;
                    map[py][px].daysGrown = 0;
                    map[py][px].plotId = plot.id;
                }
            }
        }
    }

    // 3. Пограничный вековой лес по периметру карты (непроходимая естественная граница с проёмами для будущих троп)
    auto isPathExitGap = [&](int tx, int ty) {
        if (ty == 1 && tx >= 25 && tx <= 28) return true;            // Северная арка (в Деревню)
        if (tx == WIDTH - 2 && ty >= 21 && ty <= 24) return true;    // Восточная арка (в Лес)
        if (ty == HEIGHT - 2 && tx >= 18 && tx <= 21) return true;   // Южная арка (к Шахте)
        return false;
    };

    auto tryAddTree = [&](int tx, int ty, int hp = 4, int stage = 2) {
        if (tx < 0 || tx > WIDTH || ty < 0 || ty > HEIGHT) return;
        if (tx < WIDTH && ty < HEIGHT && map[ty][tx].type != 0) return;
        if (isPathExitGap(tx, ty)) return;
        for (const auto& existing : trees)
        {
            sf::FloatRect tb = existing.getTrunkBounds();
            int ex = static_cast<int>(std::round(tb.position.x / TILE_SIZE));
            int ey = static_cast<int>(std::round(tb.position.y / TILE_SIZE));
            if (ex == tx && ey == ty) return;
        }
        trees.push_back(Tree::createAtTile(tx, ty, hp, stage));
    };

    for (int x = 0; x < WIDTH; x += 2)
    {
        if (x < 2 || x > 11) tryAddTree(x, 0);
        if (x >= 13 && x + 1 <= WIDTH - 2) tryAddTree(x + 1, 1);
        tryAddTree(x, HEIGHT - 1);
        if (x + 1 < WIDTH - 1) tryAddTree(x + 1, HEIGHT - 2);
        // Дополнительный сплошной нижний ряд за кромкой карты: кроны полностью перекрывают нижний край травы
        tryAddTree(x, HEIGHT);
        tryAddTree(x + 1, HEIGHT);
    }
    tryAddTree(WIDTH, HEIGHT);
    for (int y = 0; y < HEIGHT; y += 2)
    {
        tryAddTree(0, y);
        if (y >= 12 && y + 1 <= HEIGHT - 2) tryAddTree(1, y + 1);
        tryAddTree(WIDTH - 1, y);
        if (y >= 2 && y + 1 <= HEIGHT - 2) tryAddTree(WIDTH - 2, y + 1);
    }
    tryAddTree(WIDTH - 1, HEIGHT - 1);

    // 4. Деревья на ферме (52x46)
    // Стартовая роща
    trees.push_back(Tree::createAtTile(3, 18, 4));
    trees.push_back(Tree::createAtTile(15, 5, 4));
    trees.push_back(Tree::createAtTile(31, 7, 4));
    trees.push_back(Tree::createAtTile(28, 25, 4));
    trees.push_back(Tree::createAtTile(15, 23, 4));

    // Восточная и южная дубовая роща
    trees.push_back(Tree::createAtTile(38, 6, 4));
    trees.push_back(Tree::createAtTile(46, 13, 4));
    trees.push_back(Tree::createAtTile(40, 14, 4));
    trees.push_back(Tree::createAtTile(46, 27, 4));
    trees.push_back(Tree::createAtTile(27, 28, 4));
    trees.push_back(Tree::createAtTile(25, 38, 4));
    trees.push_back(Tree::createAtTile(46, 39, 4));
    trees.push_back(Tree::createAtTile(4, 41, 4));

    // Молодые деревца и саженцы в роще
    trees.push_back(Tree::createAtTile(35, 8, 1));
    trees.push_back(Tree::createAtTile(44, 17, 0));
    trees.push_back(Tree::createAtTile(31, 25, 1));
    trees.push_back(Tree::createAtTile(29, 36, 0));

    // 4.5. Зарезервированная зона: Дом + двор, доска заказов, пруды, тропинки, загоны и деревья
    auto inReservedZone = [&](int x, int y) {
        if (x <= 12 && y <= 11) return true; // Чистая зона дома и веранды
        if (x >= 12 && x <= 16 && y == 10) return true; // Зона сундука, котла и доски
        if (x >= 19 && x <= 30 && y >= 9 && y <= 18) return true; // Первый водоем
        if (x >= 32 && x <= 44 && y >= 29 && y <= 40) return true; // Второе озеро
        for (const auto& plot : getGardenPlots())
        {
            if (x >= plot.x0 - 1 && x <= plot.x1 + 1 && y >= plot.y0 - 1 && y <= plot.y1 + 1)
                return true;
        }
        for (const auto& tr : trees)
        {
            sf::FloatRect tb = tr.getTrunkBounds();
            int tx = static_cast<int>(std::round(tb.position.x / TILE_SIZE));
            int ty = static_cast<int>(std::round(tb.position.y / TILE_SIZE));
            if (x == tx && y == ty)
                return true;
        }
        return false;
    };

    // 5. Объекты расчистки (камни, пни, сорняки)
    for (int y = 1; y < HEIGHT - 1; y++)
    {
        for (int x = 1; x < WIDTH - 1; x++)
        {
            if (map[y][x].type != 0) continue; // На воде, тропинках и грядках ничего не спавнится
            if (inReservedZone(x, y)) continue;

            int h = (((x + seed * 7) * 45211) ^ ((y + seed * 19) * 982451)) & 0x7FFFFFFF;
            int r = h % 100;

            // Зона каменистого карьера на юго-западе (x in 4..14, y in 27..39)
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
                    objects.push_back(rock);
                }
                else if (r < 27)
                {
                    WorldObject stump;
                    stump.tileX = x;
                    stump.tileY = y;
                    stump.type = ObjectType::Stump;
                    stump.hp = 1;
                    stump.maxHp = 1;
                    objects.push_back(stump);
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
                    objects.push_back(weed);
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
                    objects.push_back(rock);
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
                    objects.push_back(weed);
                }
            }
        }
    }
}

// ============================================
// АВТОТАЙЛИНГ ГРЯДКИ
// ============================================
sf::IntRect World::getFarmlandRect(int x, int y) const
{
    bool up    = (y > 0 && map[y - 1][x].type == 1);
    bool down  = (y < HEIGHT - 1 && map[y + 1][x].type == 1);
    bool left  = (x > 0 && map[y][x - 1].type == 1);
    bool right = (x < WIDTH - 1 && map[y][x + 1].type == 1);

    int col = 1;
    if (!left && right) col = 0;
    else if (left && !right) col = 2;
    else if (!left && !right) col = 1;

    int row = 1;
    if (!up && down) row = 0;
    else if (up && !down) row = 2;
    else if (!up && !down) row = 1;

    int tilePx = (farmlandTexture.getSize().x > 48) ? 32 : 16;
    return sf::IntRect({ col * tilePx, row * tilePx }, { tilePx, tilePx });
}

// ============================================
// АВТОТАЙЛИНГ БЕРЕГОВ ВОДЫ
// ============================================
sf::IntRect World::getWaterRect(int x, int y) const
{
    bool up    = (y > 0 && map[y - 1][x].type == 2);
    bool down  = (y < HEIGHT - 1 && map[y + 1][x].type == 2);
    bool left  = (x > 0 && map[y][x - 1].type == 2);
    bool right = (x < WIDTH - 1 && map[y][x + 1].type == 2);

    int col = 1;
    if (!left && right) col = 0;
    else if (left && !right) col = 2;
    else if (!left && !right) col = 1;

    int row = 1;
    if (!up && down) row = 0;
    else if (up && !down) row = 2;
    else if (!up && !down) row = 1;

    // Внутренние вогнутые углы берега для изогнутых природных прудов
    if (col == 1 && row == 1 && up && down && left && right)
    {
        bool upLeft    = (x > 0 && y > 0 && map[y - 1][x - 1].type == 2);
        bool upRight   = (x < WIDTH - 1 && y > 0 && map[y - 1][x + 1].type == 2);
        bool downLeft  = (x > 0 && y < HEIGHT - 1 && map[y + 1][x - 1].type == 2);
        bool downRight = (x < WIDTH - 1 && y < HEIGHT - 1 && map[y + 1][x + 1].type == 2);

        if (!downRight) return sf::IntRect({ 0, 48 }, { 16, 16 });
        if (!downLeft)  return sf::IntRect({ 16, 48 }, { 16, 16 });
        if (!upRight)   return sf::IntRect({ 0, 64 }, { 16, 16 });
        if (!upLeft)    return sf::IntRect({ 16, 64 }, { 16, 16 });
    }

    return sf::IntRect({ col * 16, row * 16 }, { 16, 16 });
}

// ============================================
// ОТРИСОВКА
// ============================================
void World::draw(sf::RenderWindow& window)
{
    // Frustum Culling: вычисляем видимую область камеры для оптимизации
    sf::View view = window.getView();
    sf::Vector2f center = view.getCenter();
    sf::Vector2f size = view.getSize();

    float left = center.x - size.x / 2.f;
    float top = center.y - size.y / 2.f;
    float right = center.x + size.x / 2.f;
    float bottom = center.y + size.y / 2.f;

    int startX = std::max(0, static_cast<int>(std::floor(left / TILE_SIZE)) - 1);
    int endX = std::min(WIDTH - 1, static_cast<int>(std::ceil(right / TILE_SIZE)) + 1);
    int startY = std::max(0, static_cast<int>(std::floor(top / TILE_SIZE)) - 1);
    int endY = std::min(HEIGHT - 1, static_cast<int>(std::ceil(bottom / TILE_SIZE)) + 1);

    auto drawGrassTile = [&](float px, float py, int variant) {
        if (!grassSprite) return;
        if (grassTexture.getSize().x > 32)
        {
            int idx = ((variant % 8) + 8) % 8;
            grassSprite->setTextureRect(sf::IntRect({ idx * 32, 0 }, { 32, 32 }));
        }
        grassSprite->setPosition({ px, py });
        window.draw(*grassSprite);
    };

    for (int y = startY; y <= endY; y++)
    {
        for (int x = startX; x <= endX; x++)
        {
            float px = x * TILE_SIZE;
            float py = y * TILE_SIZE;

            Tile& t = map[y][x];

            if (t.type == 0)
            {
                drawGrassTile(px, py, t.variant);

                // Редкие декоративные ростки и цветочки поверх новой травы
                int decHash = ((x * 73 + y * 139) & 0xFF);
                if (decHash < 10)
                {
                    decorSprite->setTextureRect(sf::IntRect({ 48, 16 }, { 16, 16 }));
                    decorSprite->setPosition({ px, py });
                    window.draw(*decorSprite);
                }
                else if (decHash < 18)
                {
                    decorSprite->setTextureRect(sf::IntRect({ 64, 16 }, { 16, 16 }));
                    decorSprite->setPosition({ px, py });
                    window.draw(*decorSprite);
                }
            }
            else if (t.type == 1)
            {
                drawGrassTile(px, py, t.variant);
                farmlandSprite->setTextureRect(getFarmlandRect(x, y));
                farmlandSprite->setPosition({ px, py });
                // При поливе затемняется только очищенная влажная грядка
                farmlandSprite->setColor((!t.overgrown && t.watered) ? sf::Color(152, 130, 124) : sf::Color::White);
                window.draw(*farmlandSprite);
                farmlandSprite->setColor(sf::Color::White);

                if (t.overgrown && overgrownSoilSprite)
                {
                    int ogVar = ((x * 13 + y * 29) & 1);
                    overgrownSoilSprite->setTextureRect(sf::IntRect({ ogVar * 32, 0 }, { 32, 32 }));
                    overgrownSoilSprite->setPosition({ px, py });
                    window.draw(*overgrownSoilSprite);
                }
            }
            else if (t.type == 4)
            {
                // Трава под забором (сам забор рисуется с Y-сортировкой вокруг игрока)
                drawGrassTile(px, py, t.variant);
            }
            else if (t.type == 2)
            {
                // Сначала рисуем траву, чтобы берега бесшовно ложились на окружающий газон
                drawGrassTile(px, py, t.variant);

                // Водоем с автоматическими берегами
                sf::IntRect wRect = getWaterRect(x, y);
                waterSprite->setTextureRect(wRect);
                waterSprite->setPosition({ px, py });
                window.draw(*waterSprite);

                // Лёгкая природная рябь из спрайта воды только на редких центральных тайлах (без квадратной засветки)
                if (wRect.position.x == 16 && wRect.position.y == 16 && ((x * 37 + y * 91) & 0xFF) < 42)
                {
                    int ripIdx = (x + y) % 3;
                    waterSprite->setTextureRect(sf::IntRect({ ripIdx * 16, 80 }, { 16, 16 }));
                    waterSprite->setPosition({ px, py });
                    window.draw(*waterSprite);
                }
            }
            else if (t.type == 3)
            {
                // Сначала трава, затем извилистая грунтовая тропинка и независимые внутренние уголки поворотов
                drawGrassTile(px, py, t.variant);
                if (pathSprite)
                {
                    bool up    = (y > 0 && map[y - 1][x].type == 3);
                    bool down  = (y < HEIGHT - 1 && map[y + 1][x].type == 3);
                    bool left  = (x > 0 && map[y][x - 1].type == 3);
                    bool right = (x < WIDTH - 1 && map[y][x + 1].type == 3);

                    int col = (!left && right) ? 0 : ((left && !right) ? 2 : 1);
                    int row = (!up && down) ? 0 : ((up && !down) ? 2 : 1);

                    pathSprite->setTextureRect(sf::IntRect({ col * 32, row * 32 }, { 32, 32 }));
                    pathSprite->setPosition({ px, py });
                    window.draw(*pathSprite);

                    if (col == 1 && row == 1 && up && down && left && right)
                    {
                        bool upLeft    = (x > 0 && y > 0 && map[y - 1][x - 1].type == 3);
                        bool upRight   = (x < WIDTH - 1 && y > 0 && map[y - 1][x + 1].type == 3);
                        bool downLeft  = (x > 0 && y < HEIGHT - 1 && map[y + 1][x - 1].type == 3);
                        bool downRight = (x < WIDTH - 1 && y < HEIGHT - 1 && map[y + 1][x + 1].type == 3);

                        auto drawInnerCorner = [&](int sx, int sy) {
                            pathSprite->setTextureRect(sf::IntRect({ sx, sy }, { 32, 32 }));
                            pathSprite->setPosition({ px, py });
                            window.draw(*pathSprite);
                        };
                        if (!downRight) drawInnerCorner(96, 0);
                        if (!downLeft)  drawInnerCorner(160, 0);
                        if (!upRight)   drawInnerCorner(96, 64);
                        if (!upLeft)    drawInnerCorner(160, 64);
                    }
                }
            }

            // Отрисовка растения (только на очищенной грядке)
            if (t.type == 1 && !t.overgrown && t.plantStage > 0)
            {
                if (furrowFillSprite)
                {
                    // Бесшовная присыпанная борозда (учитывает соседние посадки слева/справа)
                    bool hasLeftPlant  = (x > 0) && (map[y][x - 1].type == 1 && map[y][x - 1].plantStage > 0);
                    bool hasRightPlant = (x + 1 < WIDTH) && (map[y][x + 1].type == 1 && map[y][x + 1].plantStage > 0);
                    int fillIdx = (hasLeftPlant ? 2 : 0) + (hasRightPlant ? 1 : 0);
                    furrowFillSprite->setTextureRect(sf::IntRect({ fillIdx * 32, 0 }, { 32, 32 }));
                    furrowFillSprite->setColor(t.watered ? sf::Color(152, 130, 124) : sf::Color::White);
                    furrowFillSprite->setPosition({ px, py });
                    window.draw(*furrowFillSprite);
                    furrowFillSprite->setColor(sf::Color::White);
                }

                if (t.cropType == 1 && chamomileSprite)
                {
                    if (t.plantStage == 1 && seedMoundSprite)
                    {
                        seedMoundSprite->setColor(t.watered ? sf::Color(152, 130, 124) : sf::Color::White);
                        seedMoundSprite->setPosition({ px, py });
                        window.draw(*seedMoundSprite);
                        seedMoundSprite->setColor(sf::Color::White);
                    }
                    else
                    {
                        // Ромашка (стадии 2..4 в полоске 128x32, отцентрирована в тайле)
                        int frame = std::clamp(t.plantStage - 1, 0, 3);
                        chamomileSprite->setTextureRect(sf::IntRect({ frame * 32, 0 }, { 32, 32 }));
                        chamomileSprite->setPosition({ px, py - 10.f });
                        window.draw(*chamomileSprite);
                    }
                }
                else if (t.plantStage == 1 && seedMoundSprite)
                {
                    // Посаженные семена выглядят как присыпанная земля в бороздке без отдельного комка
                    seedMoundSprite->setColor(t.watered ? sf::Color(152, 130, 124) : sf::Color::White);
                    seedMoundSprite->setPosition({ px, py });
                    window.draw(*seedMoundSprite);
                    seedMoundSprite->setColor(sf::Color::White);
                }
                else if (cropsSprite)
                {
                    // Ягоды: 4 стадии роста, отцентрированы ровно по центру бороздки
                    int col = 0;
                    if (t.plantStage == 1) col = 0;      // 1: Семена
                    else if (t.plantStage == 2) col = 1; // 2: Маленький росток
                    else if (t.plantStage == 3) col = 3; // 3: Куст с бутонами
                    else if (t.plantStage == 4) col = 5; // 4: Спелые ягоды

                    cropsSprite->setTextureRect(sf::IntRect({ col * 16, 0 }, { 16, 32 }));
                    cropsSprite->setPosition({ px, py - 42.f });
                    window.draw(*cropsSprite);
                }
            }
        }
    }

    // Камни, пни и сорняки (с отсечением невидимых за пределами экрана)
    for (const auto& obj : objects)
    {
        if (obj.tileX < startX || obj.tileX > endX || obj.tileY < startY || obj.tileY > endY)
            continue;

        sf::IntRect texRect;

        if (obj.type == ObjectType::Rock)
        {
            if (obj.variant == 0)
                texRect = sf::IntRect({ 16, 32 }, { 16, 16 });
            else
                texRect = sf::IntRect({ 32, 32 }, { 16, 16 });
        }
        else if (obj.type == ObjectType::Stump)
        {
            texRect = sf::IntRect({ 0, 112 }, { 16, 16 });
        }
        else
        {
            if (obj.variant == 0) texRect = sf::IntRect({ 0, 16 }, { 16, 16 });
            else if (obj.variant == 1) texRect = sf::IntRect({ 16, 16 }, { 16, 16 });
            else texRect = sf::IntRect({ 32, 16 }, { 16, 16 });
        }

        decorSprite->setTextureRect(texRect);
        decorSprite->setPosition({ obj.tileX * TILE_SIZE, obj.tileY * TILE_SIZE });
        window.draw(*decorSprite);
    }
}

// ============================================
// ДЕРЕВЬЯ
// ============================================
void World::drawSingleTree(sf::RenderWindow& window, const Tree& tr, const Player& player)
{
    if (!treeSprite) return;

    sf::Vector2f playerPos = player.shape.getPosition();
    float pcx = playerPos.x + Player::SIZE / 2.f;
    float pcy = playerPos.y + Player::SIZE / 2.f;

    if (tr.stage == 2)
    {
        treeSprite->setScale({ 2.f, 2.f });
        treeSprite->setPosition(tr.position);

        if (tr.isBehindCrown(pcx, pcy))
        {
            treeSprite->setColor(sf::Color(255, 255, 255, 125)); // 50% прозрачность
        }
        else
        {
            treeSprite->setColor(sf::Color(255, 255, 255, 255));
        }

        window.draw(*treeSprite);
    }
    else if (tr.stage == 1)
    {
        // Молодое дерево (средняя стадия): пропорционально меньше взрослого дуба
        treeSprite->setScale({ 1.25f, 1.25f });
        float trunkBaseX = tr.position.x + 48.f + 16.f;
        float trunkBaseY = tr.position.y + 110.f + 32.f;
        treeSprite->setPosition({ trunkBaseX - 40.f, trunkBaseY - 100.f });
        treeSprite->setColor(sf::Color(255, 255, 255, 255));
        window.draw(*treeSprite);
    }
    else // stage == 0: саженец
    {
        if (saplingSprite)
        {
            saplingSprite->setScale({ 1.f, 1.f });
            saplingSprite->setPosition({ tr.position.x + 48.f, tr.position.y + 110.f });
            window.draw(*saplingSprite);
        }
    }
}

void World::drawTrees(sf::RenderWindow& window, const Player& player)
{
    for (const auto& tr : trees)
    {
        drawSingleTree(window, tr, player);
    }
}

void World::drawTreesBehind(sf::RenderWindow& window, const Player& player)
{
    sf::View view = window.getView();
    sf::Vector2f center = view.getCenter();
    sf::Vector2f size = view.getSize();
    float left = center.x - size.x / 2.f - Tree::WIDTH;
    float right = center.x + size.x / 2.f + Tree::WIDTH;
    float top = center.y - size.y / 2.f - Tree::HEIGHT;
    float bottom = center.y + size.y / 2.f + Tree::HEIGHT;

    float pGroundY = player.getGroundPosition().y;
    for (const auto& tr : trees)
    {
        if (tr.position.x < left || tr.position.x > right ||
            tr.position.y < top || tr.position.y > bottom)
        {
            continue;
        }

        float trunkBaseY = tr.position.y + 110.f + 32.f;
        if (trunkBaseY <= pGroundY)
        {
            drawSingleTree(window, tr, player);
        }
    }
}

void World::drawTreesInFront(sf::RenderWindow& window, const Player& player)
{
    sf::View view = window.getView();
    sf::Vector2f center = view.getCenter();
    sf::Vector2f size = view.getSize();
    float left = center.x - size.x / 2.f - Tree::WIDTH;
    float right = center.x + size.x / 2.f + Tree::WIDTH;
    float top = center.y - size.y / 2.f - Tree::HEIGHT;
    float bottom = center.y + size.y / 2.f + Tree::HEIGHT;

    float pGroundY = player.getGroundPosition().y;
    for (const auto& tr : trees)
    {
        if (tr.position.x < left || tr.position.x > right ||
            tr.position.y < top || tr.position.y > bottom)
        {
            continue;
        }

        float trunkBaseY = tr.position.y + 110.f + 32.f;
        if (trunkBaseY > pGroundY)
        {
            drawSingleTree(window, tr, player);
        }
    }
}

void World::drawSingleFence(sf::RenderWindow& window, int tx, int ty)
{
    if (!fenceSprite) return;
    int mask = 0;
    if (ty > 0 && map[ty - 1][tx].type == 4)         mask |= 1; // Up
    if (tx + 1 < WIDTH && map[ty][tx + 1].type == 4) mask |= 2; // Right
    if (ty + 1 < HEIGHT && map[ty + 1][tx].type == 4) mask |= 4; // Down
    if (tx > 0 && map[ty][tx - 1].type == 4)         mask |= 8; // Left

    int col = mask % 4;
    int row = mask / 4;
    fenceSprite->setTextureRect(sf::IntRect({ col * 32, row * 32 }, { 32, 32 }));
    fenceSprite->setPosition({ tx * TILE_SIZE, ty * TILE_SIZE });
    window.draw(*fenceSprite);
}

void World::drawFencesBehind(sf::RenderWindow& window, const Player& player)
{
    if (!fenceSprite) return;
    sf::View view = window.getView();
    sf::Vector2f center = view.getCenter();
    sf::Vector2f size = view.getSize();
    int startX = std::max(0, static_cast<int>(std::floor((center.x - size.x / 2.f) / TILE_SIZE)) - 1);
    int endX = std::min(WIDTH - 1, static_cast<int>(std::ceil((center.x + size.x / 2.f) / TILE_SIZE)) + 1);
    int startY = std::max(0, static_cast<int>(std::floor((center.y - size.y / 2.f) / TILE_SIZE)) - 1);
    int endY = std::min(HEIGHT - 1, static_cast<int>(std::ceil((center.y + size.y / 2.f) / TILE_SIZE)) + 1);

    float pGroundY = player.getGroundPosition().y;
    for (int y = startY; y <= endY; y++)
    {
        if (y * TILE_SIZE + 22.f > pGroundY) continue;
        for (int x = startX; x <= endX; x++)
        {
            if (map[y][x].type == 4)
            {
                drawSingleFence(window, x, y);
            }
        }
    }
}

void World::drawFencesInFront(sf::RenderWindow& window, const Player& player)
{
    if (!fenceSprite) return;
    sf::View view = window.getView();
    sf::Vector2f center = view.getCenter();
    sf::Vector2f size = view.getSize();
    int startX = std::max(0, static_cast<int>(std::floor((center.x - size.x / 2.f) / TILE_SIZE)) - 1);
    int endX = std::min(WIDTH - 1, static_cast<int>(std::ceil((center.x + size.x / 2.f) / TILE_SIZE)) + 1);
    int startY = std::max(0, static_cast<int>(std::floor((center.y - size.y / 2.f) / TILE_SIZE)) - 1);
    int endY = std::min(HEIGHT - 1, static_cast<int>(std::ceil((center.y + size.y / 2.f) / TILE_SIZE)) + 1);

    float pGroundY = player.getGroundPosition().y;
    for (int y = startY; y <= endY; y++)
    {
        if (y * TILE_SIZE + 22.f <= pGroundY) continue;
        for (int x = startX; x <= endX; x++)
        {
            if (map[y][x].type == 4)
            {
                drawSingleFence(window, x, y);
            }
        }
    }
}

// ============================================
// РОСТ ПРИ НОВОМ ДНЕ
// ============================================
void World::updateGrowth()
{
    // 1. Посевы культур и зарастание пустых грядок через 5 дней без посадки
    for (int y = 0; y < HEIGHT; y++)
    {
        for (int x = 0; x < WIDTH; x++)
        {
            Tile& t = map[y][x];
            if (t.type == 1)
            {
                if (t.plantStage > 0)
                {
                    t.emptyDays = 0;
                    t.overgrown = false;
                    // Политые растения растут
                    if (t.watered && t.plantStage < 4)
                    {
                        if (t.cropType == 1)
                        {
                            // Ромашка: 1 день семена -> 2 день росток -> 3 и 4 день подросший -> 5 день финальный
                            t.daysGrown++;
                            if (t.daysGrown == 1)
                            {
                                t.plantStage = 2;
                            }
                            else if (t.daysGrown == 2 || t.daysGrown == 3)
                            {
                                t.plantStage = 3;
                            }
                            else if (t.daysGrown >= 4)
                            {
                                t.plantStage = 4;
                            }
                        }
                        else
                        {
                            t.daysGrown++;
                            t.plantStage++;
                        }
                    }
                }
                else
                {
                    // Если разрыхлённая грядка пустует 5 дней без посадки — она снова зарастает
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

    // 2. Деревья (растут долго: саженец 3 дня -> молодой дуб 4 дня -> взрослый дуб на 7 день)
    for (auto& tr : trees)
    {
        if (tr.stage < 2)
        {
            tr.daysGrown++;
            if (tr.daysGrown >= 3 && tr.stage == 0)
            {
                tr.stage = 1; // переход в молодое дерево
                tr.hp = 2;
            }
            else if (tr.daysGrown >= 7 && tr.stage == 1)
            {
                tr.stage = 2; // полноценный взрослый дуб
                tr.hp = 4;
            }
        }
    }
}

// ============================================
// ПОИСК И УДАЛЕНИЕ ОБЪЕКТОВ
// ============================================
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
        sf::FloatRect tb = tr.getTrunkBounds();
        int ox = static_cast<int>(std::round(tb.position.x / TILE_SIZE));
        int oy = static_cast<int>(std::round(tb.position.y / TILE_SIZE));
        if (std::abs(ox - tx) <= radius && std::abs(oy - ty) <= radius)
            return true;
    }
    return false;
}

// ============================================
// ПРЕПЯТСТВИЯ
// ============================================
std::vector<sf::FloatRect> World::getObstacles() const
{
    std::vector<sf::FloatRect> obs;

    for (int y = 0; y < HEIGHT; y++)
    {
        for (int x = 0; x < WIDTH; x++)
        {
            if (map[y][x].type == 2 || x == 0 || x == WIDTH - 1 || y == 0 || y == HEIGHT - 1)
            {
                obs.push_back(sf::FloatRect({ x * TILE_SIZE, y * TILE_SIZE }, { TILE_SIZE, TILE_SIZE }));
            }
            else if (map[y][x].type == 4)
            {
                // Деревянный забор: сплошной коллайдер без щелей вдоль связанных секций
                bool connU = (y > 0 && map[y - 1][x].type == 4);
                bool connD = (y + 1 < HEIGHT && map[y + 1][x].type == 4);
                bool connL = (x > 0 && map[y][x - 1].type == 4);
                bool connR = (x + 1 < WIDTH && map[y][x + 1].type == 4);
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

// ============================================
// ВЗАИМОДЕЙСТВИЕ
// ============================================
void World::interact(Player& player, const std::string& itemId, Inventory& inv, std::vector<DroppedItem>& droppedItems, bool isRaining, SoundManager* sound, SkillSystem* skills, std::vector<FloatingText>* floatingTexts)
{
    auto grantXp = [&](SkillType type, int amount) {
        if (!skills) return;
        int newLevel = 0;
        if (skills->addXp(type, amount, newLevel))
        {
            if (sound) sound->playLevelUp();
            if (floatingTexts)
            {
                FloatingText ft;
                ft.text = "Новый уровень: " + SkillSystem::getSkillName(type) + " " + std::to_string(newLevel) + "!";
                sf::Vector2f ppos = player.shape.getPosition();
                ft.position = { ppos.x - 45.f, ppos.y - 36.f };
                ft.color = sf::Color(255, 225, 85);
                ft.timer = 2.6f;
                floatingTexts->push_back(ft);
            }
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

            if (tile.cropType == 1)
            {
                droppedItems.push_back(DroppedItem{ Item{ "chamomile", 2, q }, { dropX, dropY }, 0.f });
                if (rand() % 100 < 40)
                {
                    droppedItems.push_back(DroppedItem{ Item{ "chamomile_seeds", 1 }, { dropX + 8.f, dropY - 8.f }, 0.f });
                }
                if (skills)
                {
                    skills->stats.cropsHarvested += 2;
                    skills->stats.chamomileHarvested += 2;
                    if (q == ItemQuality::Silver) skills->stats.silverItemsFound += 2;
                    else if (q == ItemQuality::Gold) skills->stats.goldItemsFound += 2;
                }
                grantXp(SkillType::Herbalism, 7);
            }
            else
            {
                droppedItems.push_back(DroppedItem{ Item{ "berry", 2, q }, { dropX, dropY }, 0.f });
                if (rand() % 100 < 30)
                {
                    droppedItems.push_back(DroppedItem{ Item{ "seeds", 1 }, { dropX + 8.f, dropY - 8.f }, 0.f });
                }
                if (skills)
                {
                    skills->stats.cropsHarvested += 2;
                    skills->stats.berriesHarvested += 2;
                    if (q == ItemQuality::Silver) skills->stats.silverItemsFound += 2;
                    else if (q == ItemQuality::Gold) skills->stats.goldItemsFound += 2;
                }
                grantXp(SkillType::Herbalism, 5);
            }
        }
        tile.plantStage = 0;
        tile.cropType = 0;
        tile.watered = false;
        tile.daysGrown = 0;
        tile.emptyDays = 0;
        tile.overgrown = false;
        if (sound) sound->playRustle();
    };

    sf::Vector2i tc = player.getTileCoords();
    int tileX = tc.x;
    int tileY = tc.y;

    int targetX = tileX + player.dirX;
    int targetY = tileY + player.dirY;

    if (targetX < 0 || targetX >= WIDTH || targetY < 0 || targetY >= HEIGHT)
    {
        return;
    }

    float targetCenterX = targetX * TILE_SIZE + TILE_SIZE / 2.f;
    float targetCenterY = targetY * TILE_SIZE + TILE_SIZE / 2.f;

    // 1. Рубка дерева (строго по тайлу основания ствола)
    for (auto it = trees.begin(); it != trees.end(); ++it)
    {
        sf::FloatRect trunk = it->getTrunkBounds();
        int trunkTx = static_cast<int>(std::round(trunk.position.x / TILE_SIZE));
        int trunkTy = static_cast<int>(std::round(trunk.position.y / TILE_SIZE));

        if (targetX == trunkTx && targetY == trunkTy)
        {
            if (isBorderForestTile(trunkTx, trunkTy))
            {
                if (itemId == "axe" && floatingTexts)
                {
                    FloatingText ft;
                    ft.text = "Густой лес: дальше не пройти";
                    ft.position = { targetCenterX - 75.f, targetY * TILE_SIZE - 14.f };
                    ft.color = sf::Color(220, 220, 180);
                    ft.timer = 1.6f;
                    floatingTexts->push_back(ft);
                }
                return;
            }
            if (itemId == "axe")
            {
                it->hp--;
                sf::Vector2f dropPos = { trunk.position.x, trunk.position.y };

                if (it->hp <= 0)
                {
                    float bonusChance = skills ? skills->getForagingBonusDropChance() : 0.f;
                    if (it->stage == 2)
                    {
                        // Взрослый дуб: 4 древесины (+1 бонус от навыка) + желуди (1-2 шт)
                        int woodCount = 4 + (rollBonus(bonusChance) ? 1 : 0);
                        droppedItems.push_back(DroppedItem{ Item{ "wood", woodCount }, dropPos, 0.f });
                        int acornCount = (std::rand() % 100 < 50) ? 2 : 1;
                        droppedItems.push_back(DroppedItem{ Item{ "acorn", acornCount }, { dropPos.x + 8.f, dropPos.y - 6.f }, 0.f });
                        if (skills) skills->stats.treesChopped++;
                        grantXp(SkillType::Foraging, 10);
                    }
                    else if (it->stage == 1)
                    {
                        // Молодое дерево: 2 древесины + 1 желудь
                        int woodCount = 2 + (rollBonus(bonusChance) ? 1 : 0);
                        droppedItems.push_back(DroppedItem{ Item{ "wood", woodCount }, dropPos, 0.f });
                        droppedItems.push_back(DroppedItem{ Item{ "acorn", 1 }, dropPos, 0.f });
                        grantXp(SkillType::Foraging, 5);
                    }
                    else
                    {
                        // Саженец: 1 желудь
                        droppedItems.push_back(DroppedItem{ Item{ "acorn", 1 }, dropPos, 0.f });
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
            if (itemId == "pickaxe")
            {
                obj->hp--;
                if (obj->hp <= 0)
                {
                    float bonusChance = skills ? skills->getForagingBonusDropChance() : 0.f;
                    int dropCount = ((obj->variant == 3) ? 2 : 1) + (rollBonus(bonusChance) ? 1 : 0);
                    removeObjectAt(targetX, targetY);
                    droppedItems.push_back(DroppedItem{ Item{ "stone", dropCount }, dropPos, 0.f });
                    if (skills) skills->stats.rocksBroken++;
                    grantXp(SkillType::Foraging, 4);
                }
            }
            return;
        }
        else if (obj->type == ObjectType::Stump)
        {
            if (itemId == "axe")
            {
                obj->hp--;
                if (obj->hp <= 0)
                {
                    float bonusChance = skills ? skills->getForagingBonusDropChance() : 0.f;
                    int woodCount = 2 + (rollBonus(bonusChance) ? 1 : 0);
                    removeObjectAt(targetX, targetY);
                    droppedItems.push_back(DroppedItem{ Item{ "wood", woodCount }, dropPos, 0.f });
                    grantXp(SkillType::Foraging, 5);
                }
            }
            return;
        }
        else if (obj->type == ObjectType::Weed)
        {
            if (itemId == "hoe" || itemId == "axe" || itemId.empty())
            {
                obj->hp--;
                if (obj->hp <= 0)
                {
                    removeObjectAt(targetX, targetY);
                    droppedItems.push_back(DroppedItem{ Item{ "fiber", 1 }, dropPos, 0.f });
                    if (sound) sound->playRustle();
                    if (skills) skills->stats.weedsCleared++;
                    grantXp(SkillType::Foraging, 2);
                }
            }
            return;
        }
    }

    // 3. Действие с грядкой / землей
    Tile& t = map[targetY][targetX];

    if (t.type == 2)
    {
        return; // вода
    }

    auto showNotice = [&](const std::string& msg, sf::Color col = sf::Color(255, 195, 130)) {
        if (!floatingTexts) return;
        FloatingText ft;
        ft.text = msg;
        ft.position = { targetCenterX - 80.f, targetY * TILE_SIZE - 14.f };
        ft.color = col;
        ft.timer = 1.6f;
        floatingTexts->push_back(ft);
    };

    if (itemId == "hoe")
    {
        if (t.type == 4)
        {
            showNotice(isPlotUnlocked(t.plotId) ? "Забор нельзя сломать" : "Участок закрыт (нужен крафт)");
        }
        else if (t.type == 0)
        {
            showNotice("Грядки можно делать только в огородном загоне");
        }
        else if (t.type == 1)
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
                if (sound) sound->playRustle();
                grantXp(SkillType::Herbalism, 1);
            }
            else if (t.plantStage > 0)
            {
                harvestCropTile(t, targetX, targetY);
            }
        }
        else if (t.type == 3)
        {
            showNotice("Тропинку нельзя разрушить!");
        }
    }
    else if (itemId == "seeds" || itemId == "chamomile_seeds")
    {
        if (t.type == 1 && !isPlotUnlocked(t.plotId))
        {
            showNotice("Этот огородный участок пока закрыт");
            return;
        }
        if (t.type == 1 && t.overgrown)
        {
            showNotice("Грядка заросла — сначала взрыхлите мотыгой!");
            return;
        }
        if (t.type == 1 && t.plantStage == 0 && inv.countItem(itemId) > 0)
        {
            if (hasTreeNear(targetX, targetY, 1))
            {
                showNotice("Рядом с саженцем сажать нельзя");
                return;
            }
            t.plantStage = 1; // Посадка (Стадия 1: семена ягод или ромашки)
            t.cropType = (itemId == "chamomile_seeds") ? 1 : 0;
            t.daysGrown = 0;
            t.emptyDays = 0;
            inv.removeItem(itemId, 1);
            if (!skills || !rollBonus(skills->getHerbalismEnergySaveChance()))
                player.useEnergy(1.f);
            if (sound) sound->playRustle();
            if (skills) skills->stats.cropsPlanted++;
            grantXp(SkillType::Herbalism, 2);
        }
    }
    else if (itemId == "acorn")
    {
        // Посадка дубового желудя (строго на свободную траву, не на грядку/забор и с отступом 3x3)
        if (inv.countItem("acorn") > 0)
        {
            if (t.type == 1 || t.type == 4)
            {
                showNotice("Саженцы нельзя сажать на грядки и заборы");
                return;
            }
            if (t.type != 0 || isBorderForestTile(targetX, targetY))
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
                        (map[ny][nx].type == 1 || map[ny][nx].type == 4 || map[ny][nx].plantStage > 0))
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

            Tree sapling = Tree::createAtTile(targetX, targetY, 1, 0); // stage 0, hp 1
            trees.push_back(sapling);
            inv.removeItem("acorn", 1);
            if (!skills || !rollBonus(skills->getForagingEnergySaveChance()))
                player.useEnergy(1.f);
            if (sound) sound->playRustle();
            grantXp(SkillType::Foraging, 2);
        }
    }
    else if (itemId == "watering_can")
    {
        if (t.type == 1 && !t.overgrown && isPlotUnlocked(t.plotId) && !t.watered && player.waterLevel > 0)
        {
            t.watered = true; // Полив (тратит 1 ед. воды из лейки)
            player.waterLevel--;
            grantXp(SkillType::Herbalism, 1);
            if (player.waterLevel == 0 && floatingTexts)
            {
                FloatingText ft;
                ft.text = "Вода в лейке закончилась!";
                sf::Vector2f ppos = player.shape.getPosition();
                ft.position = { ppos.x - 50.f, ppos.y - 22.f };
                ft.color = sf::Color(145, 215, 255);
                ft.timer = 1.8f;
                floatingTexts->push_back(ft);
            }
        }
        else if (t.type == 1 && t.overgrown)
        {
            showNotice("Сначала взрыхлите заросшую грядку мотыгой");
        }
    }
    else if (itemId.empty())
    {
        // Рука: сбор спелого урожая
        if (t.type == 1 && !t.overgrown && t.plantStage == 4)
        {
            harvestCropTile(t, targetX, targetY);
        }
        else if (t.type == 4 && !isPlotUnlocked(t.plotId))
        {
            showNotice("Закрытый участок (откроется позже)");
        }
    }
}
