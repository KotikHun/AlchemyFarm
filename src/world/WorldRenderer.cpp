#include "world/WorldRenderer.hpp"
#include "core/GameConstants.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>

WorldRenderer::WorldRenderer()
{
    if (!grassTexture.loadFromFile("assets/sprites/grass_atlas.png"))
    {
        if (!grassTexture.loadFromFile("assets/sprites/grass.png"))
        {
            std::cerr << "WorldRenderer: cannot load grass texture" << std::endl;
        }
    }
    grassSprite = std::make_unique<sf::Sprite>(grassTexture);
    grassSprite->setScale((grassTexture.getSize().x <= 32 && grassTexture.getSize().y <= 32)
                              ? sf::Vector2f{ 2.f, 2.f }
                              : sf::Vector2f{ 1.f, 1.f });

    if (!pathTexture.loadFromFile("assets/sprites/path_atlas.png"))
    {
        std::cerr << "WorldRenderer: cannot load path_atlas.png" << std::endl;
    }
    pathSprite = std::make_unique<sf::Sprite>(pathTexture);
    pathSprite->setScale({ 1.f, 1.f });

    if (!farmlandTexture.loadFromFile("assets/sprites/farmland_furrowed.png"))
    {
        if (!farmlandTexture.loadFromFile("assets/sprites/farmland_tile.png"))
        {
            if (!farmlandTexture.loadFromFile("assets/sprites/farmland.png"))
            {
                std::cerr << "WorldRenderer: cannot load farmland texture" << std::endl;
            }
        }
    }
    farmlandSprite = std::make_unique<sf::Sprite>(farmlandTexture);
    farmlandSprite->setScale((farmlandTexture.getSize().x > 48)
                                 ? sf::Vector2f{ 1.f, 1.f }
                                 : sf::Vector2f{ 2.f, 2.f });

    if (!waterTexture.loadFromFile("assets/sprites/water_tile_alpha.png"))
    {
        if (!waterTexture.loadFromFile("assets/sprites/water_tile.png"))
        {
            std::cerr << "WorldRenderer: cannot load water_tile texture" << std::endl;
        }
    }
    waterSprite = std::make_unique<sf::Sprite>(waterTexture);
    waterSprite->setScale({ 2.f, 2.f });

    if (!decorTexture.loadFromFile("assets/sprites/outdoor_decor.png"))
    {
        std::cerr << "WorldRenderer: cannot load outdoor_decor.png" << std::endl;
    }
    decorSprite = std::make_unique<sf::Sprite>(decorTexture);
    decorSprite->setScale({ 2.f, 2.f });

    if (!treeTexture.loadFromFile("assets/sprites/tree.png"))
    {
        std::cerr << "WorldRenderer: cannot load tree.png" << std::endl;
    }
    treeSprite = std::make_unique<sf::Sprite>(treeTexture);
    treeSprite->setScale({ 2.f, 2.f });

    if (!saplingTexture.loadFromFile("assets/sprites/sapling.png"))
    {
        std::cerr << "WorldRenderer: cannot load sapling.png" << std::endl;
    }
    saplingSprite = std::make_unique<sf::Sprite>(saplingTexture);

    if (!cropsTexture.loadFromFile("assets/sprites/crops.png"))
    {
        std::cerr << "WorldRenderer: cannot load crops.png" << std::endl;
    }
    cropsSprite = std::make_unique<sf::Sprite>(cropsTexture);
    cropsSprite->setScale({ 2.f, 2.f });

    if (!chamomileTexture.loadFromFile("assets/sprites/crops/chamomile/chamomile_strip.png"))
    {
        std::cerr << "WorldRenderer: cannot load chamomile_strip.png" << std::endl;
    }
    chamomileSprite = std::make_unique<sf::Sprite>(chamomileTexture);
    chamomileSprite->setScale({ 1.f, 1.f });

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
}

WorldRenderer::TileBounds WorldRenderer::getViewTileBounds(const sf::View& view) const
{
    sf::Vector2f center = view.getCenter();
    sf::Vector2f size = view.getSize();
    constexpr float ts = GameConst::TILE_SIZE;

    TileBounds b;
    b.startX = std::max(0, static_cast<int>(std::floor((center.x - size.x / 2.f) / ts)) - 1);
    b.endX   = std::min(World::WIDTH - 1, static_cast<int>(std::ceil((center.x + size.x / 2.f) / ts)) + 1);
    b.startY = std::max(0, static_cast<int>(std::floor((center.y - size.y / 2.f) / ts)) - 1);
    b.endY   = std::min(World::HEIGHT - 1, static_cast<int>(std::ceil((center.y + size.y / 2.f) / ts)) + 1);
    return b;
}

WorldRenderer::AutotileCoord WorldRenderer::computeAutotile3x3(const World& world, int x, int y, TileType target) const
{
    AutotileCoord a;
    a.up    = (y > 0 && world.map[y - 1][x].type == target);
    a.down  = (y < World::HEIGHT - 1 && world.map[y + 1][x].type == target);
    a.left  = (x > 0 && world.map[y][x - 1].type == target);
    a.right = (x < World::WIDTH - 1 && world.map[y][x + 1].type == target);

    a.col = (!a.left && a.right) ? 0 : ((a.left && !a.right) ? 2 : 1);
    a.row = (!a.up && a.down) ? 0 : ((a.up && !a.down) ? 2 : 1);
    return a;
}

sf::IntRect WorldRenderer::getFarmlandRect(const World& world, int x, int y) const
{
    AutotileCoord a = computeAutotile3x3(world, x, y, TileType::Farmland);
    int tilePx = (farmlandTexture.getSize().x > 48) ? 32 : 16;
    return sf::IntRect({ a.col * tilePx, a.row * tilePx }, { tilePx, tilePx });
}

sf::IntRect WorldRenderer::getWaterRect(const World& world, int x, int y) const
{
    AutotileCoord a = computeAutotile3x3(world, x, y, TileType::Water);

    if (a.col == 1 && a.row == 1 && a.up && a.down && a.left && a.right)
    {
        bool upLeft    = (x > 0 && y > 0 && world.map[y - 1][x - 1].type == TileType::Water);
        bool upRight   = (x < World::WIDTH - 1 && y > 0 && world.map[y - 1][x + 1].type == TileType::Water);
        bool downLeft  = (x > 0 && y < World::HEIGHT - 1 && world.map[y + 1][x - 1].type == TileType::Water);
        bool downRight = (x < World::WIDTH - 1 && y < World::HEIGHT - 1 && world.map[y + 1][x + 1].type == TileType::Water);

        if (!downRight) return sf::IntRect({ 0, 48 }, { 16, 16 });
        if (!downLeft)  return sf::IntRect({ 16, 48 }, { 16, 16 });
        if (!upRight)   return sf::IntRect({ 0, 64 }, { 16, 16 });
        if (!upLeft)    return sf::IntRect({ 16, 64 }, { 16, 16 });
    }

    return sf::IntRect({ a.col * 16, a.row * 16 }, { 16, 16 });
}

void WorldRenderer::drawWorld(sf::RenderWindow& window, const World& world)
{
    TileBounds b = getViewTileBounds(window.getView());
    constexpr float ts = GameConst::TILE_SIZE;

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

    for (int y = b.startY; y <= b.endY; y++)
    {
        for (int x = b.startX; x <= b.endX; x++)
        {
            float px = x * ts;
            float py = y * ts;
            const Tile& t = world.map[y][x];

            drawGrassTile(px, py, t.variant);

            if (t.type == TileType::Grass)
            {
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
            else if (t.type == TileType::Farmland)
            {
                farmlandSprite->setTextureRect(getFarmlandRect(world, x, y));
                farmlandSprite->setPosition({ px, py });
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
            else if (t.type == TileType::Water)
            {
                sf::IntRect wRect = getWaterRect(world, x, y);
                waterSprite->setTextureRect(wRect);
                waterSprite->setPosition({ px, py });
                window.draw(*waterSprite);

                if (wRect.position.x == 16 && wRect.position.y == 16 && ((x * 37 + y * 91) & 0xFF) < 42)
                {
                    int ripIdx = (x + y) % 3;
                    waterSprite->setTextureRect(sf::IntRect({ ripIdx * 16, 80 }, { 16, 16 }));
                    waterSprite->setPosition({ px, py });
                    window.draw(*waterSprite);
                }
            }
            else if (t.type == TileType::Path && pathSprite)
            {
                AutotileCoord a = computeAutotile3x3(world, x, y, TileType::Path);
                pathSprite->setTextureRect(sf::IntRect({ a.col * 32, a.row * 32 }, { 32, 32 }));
                pathSprite->setPosition({ px, py });
                window.draw(*pathSprite);

                if (a.col == 1 && a.row == 1 && a.up && a.down && a.left && a.right)
                {
                    bool upLeft    = (x > 0 && y > 0 && world.map[y - 1][x - 1].type == TileType::Path);
                    bool upRight   = (x < World::WIDTH - 1 && y > 0 && world.map[y - 1][x + 1].type == TileType::Path);
                    bool downLeft  = (x > 0 && y < World::HEIGHT - 1 && world.map[y + 1][x - 1].type == TileType::Path);
                    bool downRight = (x < World::WIDTH - 1 && y < World::HEIGHT - 1 && world.map[y + 1][x + 1].type == TileType::Path);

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

            if (t.type == TileType::Farmland && !t.overgrown && t.plantStage > 0)
            {
                if (furrowFillSprite)
                {
                    bool hasLeftPlant  = (x > 0) && (world.map[y][x - 1].type == TileType::Farmland && world.map[y][x - 1].plantStage > 0);
                    bool hasRightPlant = (x + 1 < World::WIDTH) && (world.map[y][x + 1].type == TileType::Farmland && world.map[y][x + 1].plantStage > 0);
                    int fillIdx = (hasLeftPlant ? 2 : 0) + (hasRightPlant ? 1 : 0);
                    furrowFillSprite->setTextureRect(sf::IntRect({ fillIdx * 32, 0 }, { 32, 32 }));
                    furrowFillSprite->setColor(t.watered ? sf::Color(152, 130, 124) : sf::Color::White);
                    furrowFillSprite->setPosition({ px, py });
                    window.draw(*furrowFillSprite);
                    furrowFillSprite->setColor(sf::Color::White);
                }

                if (t.plantStage == 1 && seedMoundSprite)
                {
                    seedMoundSprite->setColor(t.watered ? sf::Color(152, 130, 124) : sf::Color::White);
                    seedMoundSprite->setPosition({ px, py });
                    window.draw(*seedMoundSprite);
                    seedMoundSprite->setColor(sf::Color::White);
                }
                else if (t.cropType == CropType::Chamomile && chamomileSprite)
                {
                    int frame = std::clamp(t.plantStage - 1, 0, 3);
                    chamomileSprite->setTextureRect(sf::IntRect({ frame * 32, 0 }, { 32, 32 }));
                    chamomileSprite->setPosition({ px, py - 10.f });
                    window.draw(*chamomileSprite);
                }
                else if (cropsSprite)
                {
                    int col = 0;
                    if (t.plantStage == 1) col = 0;
                    else if (t.plantStage == 2) col = 1;
                    else if (t.plantStage == 3) col = 3;
                    else if (t.plantStage == 4) col = 5;

                    cropsSprite->setTextureRect(sf::IntRect({ col * 16, 0 }, { 16, 32 }));
                    cropsSprite->setPosition({ px, py - 42.f });
                    window.draw(*cropsSprite);
                }
            }
        }
    }

    for (const auto& obj : world.objects)
    {
        if (obj.tileX < b.startX || obj.tileX > b.endX || obj.tileY < b.startY || obj.tileY > b.endY)
            continue;

        sf::IntRect texRect;
        if (obj.type == ObjectType::Rock)
        {
            texRect = (obj.variant == 0) ? sf::IntRect({ 16, 32 }, { 16, 16 }) : sf::IntRect({ 32, 32 }, { 16, 16 });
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
        decorSprite->setPosition({ obj.tileX * ts, obj.tileY * ts });
        window.draw(*decorSprite);
    }
}

void WorldRenderer::drawSingleTree(sf::RenderWindow& window, const Tree& tr, const Player& player)
{
    if (!treeSprite) return;

    sf::Vector2f playerPos = player.shape.getPosition();
    float pcx = playerPos.x + Player::SIZE / 2.f;
    float pcy = playerPos.y + Player::SIZE / 2.f;

    if (tr.stage == 2)
    {
        treeSprite->setScale({ 2.f, 2.f });
        treeSprite->setPosition(tr.position);
        treeSprite->setColor(tr.isBehindCrown(pcx, pcy)
                                 ? sf::Color(255, 255, 255, 125)
                                 : sf::Color(255, 255, 255, 255));
        window.draw(*treeSprite);
    }
    else if (tr.stage == 1)
    {
        treeSprite->setScale({ 1.25f, 1.25f });
        float trunkBaseX = tr.position.x + 48.f + 16.f;
        float trunkBaseY = tr.position.y + 110.f + 32.f;
        treeSprite->setPosition({ trunkBaseX - 40.f, trunkBaseY - 100.f });
        treeSprite->setColor(sf::Color(255, 255, 255, 255));
        window.draw(*treeSprite);
    }
    else
    {
        if (saplingSprite)
        {
            saplingSprite->setScale({ 1.f, 1.f });
            saplingSprite->setPosition({ tr.position.x + 48.f, tr.position.y + 110.f });
            window.draw(*saplingSprite);
        }
    }
}

void WorldRenderer::drawTrees(sf::RenderWindow& window, const World& world, const Player& player, bool behind)
{
    sf::View view = window.getView();
    sf::Vector2f center = view.getCenter();
    sf::Vector2f size = view.getSize();
    float left = center.x - size.x / 2.f - Tree::WIDTH;
    float right = center.x + size.x / 2.f + Tree::WIDTH;
    float top = center.y - size.y / 2.f - Tree::HEIGHT;
    float bottom = center.y + size.y / 2.f + Tree::HEIGHT;

    float pGroundY = player.getGroundPosition().y;
    for (const auto& tr : world.trees)
    {
        if (tr.position.x < left || tr.position.x > right ||
            tr.position.y < top || tr.position.y > bottom)
        {
            continue;
        }

        float trunkBaseY = tr.position.y + 110.f + 32.f;
        bool isBehind = (trunkBaseY <= pGroundY);
        if (isBehind == behind)
        {
            drawSingleTree(window, tr, player);
        }
    }
}

void WorldRenderer::drawSingleFence(sf::RenderWindow& window, const World& world, int tx, int ty)
{
    if (!fenceSprite) return;
    int mask = 0;
    if (ty > 0 && world.map[ty - 1][tx].type == TileType::Fence)         mask |= 1;
    if (tx + 1 < World::WIDTH && world.map[ty][tx + 1].type == TileType::Fence) mask |= 2;
    if (ty + 1 < World::HEIGHT && world.map[ty + 1][tx].type == TileType::Fence) mask |= 4;
    if (tx > 0 && world.map[ty][tx - 1].type == TileType::Fence)         mask |= 8;

    int col = mask % 4;
    int row = mask / 4;
    fenceSprite->setTextureRect(sf::IntRect({ col * 32, row * 32 }, { 32, 32 }));
    fenceSprite->setPosition({ tx * GameConst::TILE_SIZE, ty * GameConst::TILE_SIZE });
    window.draw(*fenceSprite);
}

void WorldRenderer::drawFences(sf::RenderWindow& window, const World& world, const Player& player, bool behind)
{
    if (!fenceSprite) return;
    TileBounds b = getViewTileBounds(window.getView());
    float pGroundY = player.getGroundPosition().y;

    for (int y = b.startY; y <= b.endY; y++)
    {
        bool isBehind = (y * GameConst::TILE_SIZE + 22.f <= pGroundY);
        if (isBehind != behind) continue;

        for (int x = b.startX; x <= b.endX; x++)
        {
            if (world.map[y][x].type == TileType::Fence)
            {
                drawSingleFence(window, world, x, y);
            }
        }
    }
}
