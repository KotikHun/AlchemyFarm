#include "ui/MapUI.hpp"
#include "core/GameConstants.hpp"
#include "items/ItemIds.hpp"
#include "world/World.hpp"
#include "player/Player.hpp"
#include "world/House.hpp"
#include "items/Chest.hpp"
#include "world/Furniture.hpp"
#include "ui/UIUtils.hpp"
#include <algorithm>
#include <cmath>

namespace {
    constexpr float MINIMAP_X = 16.f;
    constexpr float MINIMAP_Y = 16.f;
    constexpr float MINIMAP_MAP_SIZE = 142.f;
    constexpr float MINIMAP_PAD = 6.f;
    constexpr float MINIMAP_BOX_W = MINIMAP_MAP_SIZE + MINIMAP_PAD * 2.f; // 154
    constexpr float MINIMAP_BOX_H = MINIMAP_MAP_SIZE + MINIMAP_PAD * 2.f + 24.f; // 178
    constexpr int   MINIMAP_VIEW_TILES = 28; // 28x28 тайлов

    constexpr float FULL_WIN_W = 860.f;
    constexpr float FULL_WIN_H = 640.f;
    constexpr float FULL_WIN_X = (GameConst::VIRTUAL_WIDTH - FULL_WIN_W) / 2.f; // 50
    constexpr float FULL_WIN_Y = (GameConst::VIRTUAL_HEIGHT - FULL_WIN_H) / 2.f; // 80
    constexpr float FULL_CANVAS_X = FULL_WIN_X + 24.f;       // 74
    constexpr float FULL_CANVAS_Y = FULL_WIN_Y + 56.f;       // 136
    constexpr float FULL_CANVAS_SIZE = 540.f;                // Область под карту
    constexpr float FULL_TILE_SCALE = 10.f;                  // 52*10=520, 46*10=460
    constexpr float FULL_MAP_W = 52.f * FULL_TILE_SCALE;     // 520
    constexpr float FULL_MAP_H = 46.f * FULL_TILE_SCALE;     // 460
    constexpr float FULL_MAP_X = FULL_CANVAS_X + (FULL_CANVAS_SIZE - FULL_MAP_W) / 2.f;
    constexpr float FULL_MAP_Y = FULL_CANVAS_Y + (FULL_CANVAS_SIZE - FULL_MAP_H) / 2.f;
}

MapUI::MapUI()
{
    mapImage.resize({ static_cast<unsigned int>(World::WIDTH), static_cast<unsigned int>(World::HEIGHT) }, sf::Color(46, 108, 48));
}

sf::FloatRect MapUI::getMinimapCollapseRect(bool expanded)
{
    if (expanded)
    {
        return sf::FloatRect({ MINIMAP_X + MINIMAP_BOX_W - 22.f, MINIMAP_Y + 4.f }, { 18.f, 18.f });
    }
    return sf::FloatRect({ MINIMAP_X, MINIMAP_Y }, { 156.f, 26.f });
}

sf::FloatRect MapUI::getMinimapOpenFullRect()
{
    return sf::FloatRect({ MINIMAP_X + MINIMAP_PAD, MINIMAP_Y + MINIMAP_PAD }, { MINIMAP_MAP_SIZE, MINIMAP_MAP_SIZE });
}

sf::FloatRect MapUI::getFullMapCloseButtonRect()
{
    return sf::FloatRect({ FULL_WIN_X + FULL_WIN_W - 42.f, FULL_WIN_Y + 10.f }, { 30.f, 30.f });
}

sf::FloatRect MapUI::getFullMapCanvasRect()
{
    return sf::FloatRect({ FULL_MAP_X, FULL_MAP_Y }, { FULL_MAP_W, FULL_MAP_H });
}

std::string MapUI::getZoneName(int tx, int ty, bool isInside)
{
    if (isInside) return "Внутри дома";
    if (tx <= 13 && ty <= 12) return "Двор у дома";
    if (tx >= 19 && tx <= 30 && ty >= 9 && ty <= 18) return "Верхний пруд";
    if (tx >= 32 && tx <= 44 && ty >= 29 && ty <= 40) return "Лесное озеро";
    if (tx >= 3 && tx <= 15 && ty >= 26 && ty <= 40) return "Каменный карьер";
    if (tx >= 32 && ty <= 26) return "Дубовая роща";
    if (ty >= 39) return "Южная опушка";
    return "Ферма Алхимика";
}

void MapUI::update(float dt,
                   const World& world,
                   const House& house,
                   const std::vector<Chest>& chests,
                   const std::vector<Furniture>& furniture)
{
    pulseTimer += dt;
    refreshTimer -= dt;
    if (refreshTimer <= 0.f || !textureInitialized)
    {
        forceRefresh(world, house, chests, furniture);
        refreshTimer = 0.25f;
    }
}

void MapUI::forceRefresh(const World& world,
                         const House& house,
                         const std::vector<Chest>& chests,
                         const std::vector<Furniture>& furniture)
{
    auto setSafePixel = [&](int x, int y, sf::Color col) {
        if (x >= 0 && x < World::WIDTH && y >= 0 && y < World::HEIGHT)
        {
            mapImage.setPixel({ static_cast<unsigned int>(x), static_cast<unsigned int>(y) }, col);
        }
    };

    // 1. Базовые тайлы (трава, грядки, посевы, водоемы)
    for (int y = 0; y < World::HEIGHT; ++y)
    {
        for (int x = 0; x < World::WIDTH; ++x)
        {
            const Tile& t = world.map[y][x];
            sf::Color col(48, 114, 52);

            if (t.type == TileType::Grass)
            {
                // Насыщенный сочный оттенок новой луговой травы
                int shade = ((x + y) % 2 == 0) ? 0 : -5;
                if (t.variant >= 5) shade += 8;
                col = sf::Color(
                    static_cast<std::uint8_t>(std::clamp(58 + shade, 0, 255)),
                    static_cast<std::uint8_t>(std::clamp(132 + shade, 0, 255)),
                    static_cast<std::uint8_t>(std::clamp(44 + shade, 0, 255))
                );
            }
            else if (t.type == TileType::Farmland)
            {
                // Грядка (заросшая / очищенная / политая, и стадии посевов)
                if (t.overgrown)
                {
                    col = sf::Color(102, 108, 60);
                }
                else
                {
                    col = t.watered ? sf::Color(76, 52, 42) : sf::Color(134, 88, 52);

                    if (t.plantStage == 1 || t.plantStage == 2)
                    {
                        col = sf::Color(110, 175, 72); // Росток
                    }
                    else if (t.plantStage == 3)
                    {
                        col = sf::Color(68, 152, 62); // Куст
                    }
                    else if (t.plantStage == 4)
                    {
                        // Спелый урожай: ромашка ярко-кремовая, ягоды рубиновые
                        col = (t.cropType == CropType::Chamomile) ? sf::Color(255, 245, 165) : sf::Color(235, 65, 85);
                    }
                }
            }
            else if (t.type == TileType::Water)
            {
                // Вода (светлый берег по краю, глубокая синева в центре)
                bool shore = (y == 0 || world.map[y - 1][x].type != TileType::Water ||
                              y == World::HEIGHT - 1 || world.map[y + 1][x].type != TileType::Water ||
                              x == 0 || world.map[y][x - 1].type != TileType::Water ||
                              x == World::WIDTH - 1 || world.map[y][x + 1].type != TileType::Water);
                col = shore ? sf::Color(68, 160, 230) : sf::Color(34, 118, 206);
            }
            else if (t.type == TileType::Path)
            {
                // Грунтовая тропинка
                col = sf::Color(178, 134, 84);
            }
            else if (t.type == TileType::Fence)
            {
                // Деревянный забор загона
                col = sf::Color(156, 98, 52);
            }

            setSafePixel(x, y, col);
        }
    }

    // 2. Объекты расчистки (сорняки, камни, пни)
    for (const auto& obj : world.objects)
    {
        if (obj.type == ObjectType::Rock)
        {
            setSafePixel(obj.tileX, obj.tileY, sf::Color(145, 155, 168));
        }
        else if (obj.type == ObjectType::Stump)
        {
            setSafePixel(obj.tileX, obj.tileY, sf::Color(118, 76, 44));
        }
        else
        {
            setSafePixel(obj.tileX, obj.tileY, sf::Color(74, 140, 62));
        }
    }

    // 3. Деревья (взрослые кроны, молодые, саженцы)
    for (const auto& tr : world.trees)
    {
        sf::Vector2i tt = tr.getTileCoords(World::TILE_SIZE);
        int tx = tt.x;
        int ty = tt.y;

        if (tr.stage == 2)
        {
            // Пышная крона взрослого дуба (крест 3x3)
            const int dx[] = { -1, 1, 0, 0 };
            const int dy[] = { 0, 0, -1, 1 };
            for (int k = 0; k < 4; ++k)
            {
                int nx = tx + dx[k];
                int ny = ty + dy[k];
                if (nx >= 0 && nx < World::WIDTH && ny >= 0 && ny < World::HEIGHT && world.map[ny][nx].type != TileType::Water)
                {
                    setSafePixel(nx, ny, sf::Color(30, 96, 40));
                }
            }
            setSafePixel(tx, ty, sf::Color(20, 68, 28));
        }
        else if (tr.stage == 1)
        {
            setSafePixel(tx, ty, sf::Color(48, 134, 54));
        }
        else
        {
            setSafePixel(tx, ty, sf::Color(115, 198, 82));
        }
    }

    // 4. Экстерьер дома (примерно 9x9 тайлов вокруг house.exteriorPos)
    int houseMinX = static_cast<int>(std::floor((house.exteriorPos.x - 144.f) / World::TILE_SIZE));
    int houseMaxX = static_cast<int>(std::floor((house.exteriorPos.x + 144.f - 1.f) / World::TILE_SIZE));
    int houseMinY = static_cast<int>(std::floor((house.exteriorPos.y - 288.f) / World::TILE_SIZE));
    int houseMaxY = static_cast<int>(std::floor((house.exteriorPos.y - 1.f) / World::TILE_SIZE));

    for (int hy = houseMinY; hy <= houseMaxY; ++hy)
    {
        for (int hx = houseMinX; hx <= houseMaxX; ++hx)
        {
            if (hy <= houseMinY + 4)
            {
                // Черепичная крыша
                sf::Color roofCol = ((hy + hx) % 2 == 0) ? sf::Color(168, 76, 52) : sf::Color(152, 66, 44);
                setSafePixel(hx, hy, roofCol);
            }
            else if (hy <= houseMaxY - 1)
            {
                // Стены дома
                setSafePixel(hx, hy, sf::Color(214, 186, 146));
            }
            else
            {
                // Веранда
                setSafePixel(hx, hy, sf::Color(140, 102, 66));
            }
        }
    }
    // Входная дверь дома
    int doorTx = static_cast<int>(std::floor((house.exteriorPos.x + 32.f) / World::TILE_SIZE));
    int doorTy = static_cast<int>(std::floor((house.exteriorPos.y - 44.f) / World::TILE_SIZE));
    setSafePixel(doorTx, doorTy, sf::Color(255, 210, 95));

    // 5. Доска объявлений (15, 10)
    setSafePixel(15, 10, sf::Color(235, 212, 142));

    // 6. Мебель и сундуки на улице
    for (const auto& f : furniture)
    {
        if (f.isInside) continue;
        int fx = static_cast<int>(std::floor(f.position.x / World::TILE_SIZE));
        int fy = static_cast<int>(std::floor(f.position.y / World::TILE_SIZE));
        if (f.id == "cauldron")
            setSafePixel(fx, fy, sf::Color(105, 225, 125));
        else if (f.id == "alchemist_table")
            setSafePixel(fx, fy, sf::Color(185, 125, 225));
        else
            setSafePixel(fx, fy, sf::Color(200, 145, 95));
    }

    for (const auto& c : chests)
    {
        if (c.isInside) continue;
        int cx = static_cast<int>(std::round(c.position.x / World::TILE_SIZE));
        int cy = static_cast<int>(std::round(c.position.y / World::TILE_SIZE));
        if (c.type == ChestType::ShippingBin)
            setSafePixel(cx, cy, sf::Color(255, 212, 42));
        else
            setSafePixel(cx, cy, sf::Color(222, 148, 56));
    }

    if (!textureInitialized)
    {
        if (mapTexture.loadFromImage(mapImage))
        {
            mapTexture.setSmooth(false);
            textureInitialized = true;
        }
    }
    else
    {
        mapTexture.update(mapImage);
    }
}

void MapUI::drawPlayerDot(sf::RenderWindow& window,
                          sf::Vector2f pos,
                          float radius,
                          sf::Color fillColor) const
{
    float pulse = 1.0f + 0.14f * std::sin(pulseTimer * 5.f);
    float r = radius * pulse;

    // Внешнее кольцо подсветки
    sf::CircleShape halo(r * 1.65f);
    halo.setOrigin({ r * 1.65f, r * 1.65f });
    halo.setPosition(pos);
    halo.setFillColor(sf::Color(255, 255, 180, 85));
    window.draw(halo);

    // Четкая круглая точка игрока
    sf::CircleShape dot(r);
    dot.setOrigin({ r, r });
    dot.setPosition(pos);
    dot.setFillColor(fillColor);
    dot.setOutlineColor(sf::Color(25, 20, 15));
    dot.setOutlineThickness(1.6f);
    window.draw(dot);
}

void MapUI::drawMinimap(sf::RenderWindow& window,
                        const sf::Font& font,
                        const Player& player,
                        const House& house,
                        sf::Vector2f mousePos) const
{
    if (!showMinimap)
    {
        sf::FloatRect btn = getMinimapCollapseRect(false);
        bool hovered = btn.contains(mousePos);

        sf::RectangleShape bar(btn.size);
        bar.setPosition(btn.position);
        bar.setFillColor(hovered ? sf::Color(86, 61, 42, 242) : sf::Color(64, 45, 31, 236));
        bar.setOutlineColor(sf::Color(225, 180, 90));
        bar.setOutlineThickness(2.f);
        window.draw(bar);

        sf::Text txt(font);
        txt.setString(toUtf8("[M] Карта  [N] Радар"));
        txt.setCharacterSize(13);
        txt.setStyle(sf::Text::Bold);
        txt.setFillColor(sf::Color(255, 228, 145));
        txt.setPosition({ btn.position.x + 10.f, btn.position.y + 4.f });
        window.draw(txt);
        return;
    }

    // 1. Тёплая деревянная рамка мини-карты с золотым контуром
    sf::RectangleShape frame({ MINIMAP_BOX_W, MINIMAP_BOX_H });
    frame.setPosition({ MINIMAP_X, MINIMAP_Y });
    frame.setFillColor(sf::Color(64, 45, 31, 242));
    frame.setOutlineColor(sf::Color(225, 180, 90));
    frame.setOutlineThickness(2.2f);
    window.draw(frame);

    // 2. Определение координат игрока (снаружи или у двери дома)
    float playerTileX = 7.f;
    float playerTileY = 9.f;
    if (!house.isInside)
    {
        sf::Vector2f gp = player.getGroundPosition();
        playerTileX = gp.x / World::TILE_SIZE;
        playerTileY = gp.y / World::TILE_SIZE;
    }

    int pTx = std::clamp(static_cast<int>(std::floor(playerTileX)), 0, World::WIDTH - 1);
    int pTy = std::clamp(static_cast<int>(std::floor(playerTileY)), 0, World::HEIGHT - 1);

    // Окно радара 28x28 вокруг игрока
    float halfWin = MINIMAP_VIEW_TILES / 2.f;
    float viewLeft = std::clamp(playerTileX - halfWin, 0.f, static_cast<float>(World::WIDTH - MINIMAP_VIEW_TILES));
    float viewTop = std::clamp(playerTileY - halfWin, 0.f, static_cast<float>(World::HEIGHT - MINIMAP_VIEW_TILES));

    int texLeft = static_cast<int>(std::floor(viewLeft));
    int texTop = static_cast<int>(std::floor(viewTop));
    texLeft = std::clamp(texLeft, 0, World::WIDTH - MINIMAP_VIEW_TILES);
    texTop = std::clamp(texTop, 0, World::HEIGHT - MINIMAP_VIEW_TILES);

    if (textureInitialized)
    {
        sf::Sprite miniSprite(mapTexture);
        miniSprite.setTextureRect(sf::IntRect({ texLeft, texTop }, { MINIMAP_VIEW_TILES, MINIMAP_VIEW_TILES }));
        float scale = MINIMAP_MAP_SIZE / static_cast<float>(MINIMAP_VIEW_TILES);
        miniSprite.setScale({ scale, scale });
        miniSprite.setPosition({ MINIMAP_X + MINIMAP_PAD, MINIMAP_Y + MINIMAP_PAD });
        window.draw(miniSprite);
    }

    // 3. Маркер игрока поверх мини-карты
    float scale = MINIMAP_MAP_SIZE / static_cast<float>(MINIMAP_VIEW_TILES);
    sf::Vector2f markerPos = {
        MINIMAP_X + MINIMAP_PAD + (playerTileX - static_cast<float>(texLeft)) * scale,
        MINIMAP_Y + MINIMAP_PAD + (playerTileY - static_cast<float>(texTop)) * scale
    };

    drawPlayerDot(window, markerPos, house.isInside ? 4.5f : 4.8f, sf::Color(255, 240, 95));

    // 4. Кнопка сворачивания [—] в правом верхнем углу радара
    sf::FloatRect colBtn = getMinimapCollapseRect(true);
    bool colHover = colBtn.contains(mousePos);
    sf::RectangleShape colBg(colBtn.size);
    colBg.setPosition(colBtn.position);
    colBg.setFillColor(colHover ? sf::Color(112, 82, 56, 245) : sf::Color(72, 50, 35, 230));
    colBg.setOutlineColor(sf::Color(225, 180, 90));
    colBg.setOutlineThickness(1.2f);
    window.draw(colBg);

    sf::Text colTxt(font);
    colTxt.setString("-");
    colTxt.setCharacterSize(14);
    colTxt.setFillColor(sf::Color(255, 230, 145));
    colTxt.setPosition({ colBtn.position.x + 6.f, colBtn.position.y - 1.f });
    window.draw(colTxt);

    // Небольшая плашка-подсказка [M]
    sf::RectangleShape mBadge({ 24.f, 17.f });
    mBadge.setPosition({ MINIMAP_X + 8.f, MINIMAP_Y + 8.f });
    mBadge.setFillColor(sf::Color(64, 45, 31, 225));
    mBadge.setOutlineColor(sf::Color(225, 180, 90));
    mBadge.setOutlineThickness(1.2f);
    window.draw(mBadge);

    sf::Text mTxt(font);
    mTxt.setString("M");
    mTxt.setCharacterSize(12);
    mTxt.setStyle(sf::Text::Bold);
    mTxt.setFillColor(sf::Color(255, 230, 140));
    mTxt.setPosition({ MINIMAP_X + 14.f, MINIMAP_Y + 9.f });
    window.draw(mTxt);

    // 5. Название текущей зоны внизу радара
    std::string zone = getZoneName(pTx, pTy, house.isInside);
    sf::Text zoneTxt(font);
    zoneTxt.setString(toUtf8(zone));
    zoneTxt.setCharacterSize(12);
    zoneTxt.setStyle(sf::Text::Bold);
    zoneTxt.setFillColor(sf::Color(250, 235, 195));
    sf::FloatRect zb = zoneTxt.getLocalBounds();
    zoneTxt.setPosition({
        MINIMAP_X + (MINIMAP_BOX_W - zb.size.x) / 2.f - zb.position.x,
        MINIMAP_Y + MINIMAP_PAD + MINIMAP_MAP_SIZE + 5.f
    });
    window.draw(zoneTxt);
}

void MapUI::drawFullMap(sf::RenderWindow& window,
                        const sf::Font& font,
                        const World& world,
                        const Player& player,
                        const House& house,
                        const std::vector<Chest>& chests,
                        const std::vector<Furniture>& furniture,
                        sf::Vector2f mousePos) const
{
    if (!isFullMapOpen) return;

    // 1. Полупрозрачный фон на весь виртуальный экран
    sf::RectangleShape backdrop({ GameConst::VIRTUAL_WIDTH, GameConst::VIRTUAL_HEIGHT });
    backdrop.setFillColor(sf::Color(12, 9, 7, 185));
    window.draw(backdrop);

    // 2. Главное тёплое деревянное окно карты с золотой рамкой
    sf::RectangleShape panel({ FULL_WIN_W, FULL_WIN_H });
    panel.setPosition({ FULL_WIN_X, FULL_WIN_Y });
    panel.setFillColor(sf::Color(68, 48, 34, 250));
    panel.setOutlineColor(sf::Color(225, 180, 90));
    panel.setOutlineThickness(2.5f);
    window.draw(panel);

    sf::RectangleShape panelInner({ FULL_WIN_W - 10.f, FULL_WIN_H - 10.f });
    panelInner.setPosition({ FULL_WIN_X + 5.f, FULL_WIN_Y + 5.f });
    panelInner.setFillColor(sf::Color::Transparent);
    panelInner.setOutlineColor(sf::Color(155, 118, 72, 160));
    panelInner.setOutlineThickness(1.2f);
    window.draw(panelInner);

    // Заголовок
    sf::Text title(font);
    title.setString(toUtf8("КАРТА ФЕРМЫ АЛХИМИКА (52x46)"));
    title.setCharacterSize(21);
    title.setStyle(sf::Text::Bold);
    title.setFillColor(sf::Color(255, 228, 135));
    title.setPosition({ FULL_WIN_X + 24.f, FULL_WIN_Y + 14.f });
    window.draw(title);

    // Кнопка закрытия [X]
    sf::FloatRect closeRect = getFullMapCloseButtonRect();
    bool closeHovered = closeRect.contains(mousePos);
    sf::RectangleShape closeBtn(closeRect.size);
    closeBtn.setPosition(closeRect.position);
    closeBtn.setFillColor(closeHovered ? sf::Color(155, 45, 48) : sf::Color(94, 38, 38));
    closeBtn.setOutlineColor(sf::Color(225, 125, 120));
    closeBtn.setOutlineThickness(1.5f);
    window.draw(closeBtn);

    sf::Text xTxt(font);
    xTxt.setString("X");
    xTxt.setCharacterSize(16);
    xTxt.setStyle(sf::Text::Bold);
    xTxt.setFillColor(sf::Color::White);
    xTxt.setPosition({ closeRect.position.x + 9.f, closeRect.position.y + 4.f });
    window.draw(xTxt);

    // 3. Область карты 52x46 (пропорционально по центру левого поля)
    sf::RectangleShape canvasFrame({ FULL_MAP_W + 6.f, FULL_MAP_H + 6.f });
    canvasFrame.setPosition({ FULL_MAP_X - 3.f, FULL_MAP_Y - 3.f });
    canvasFrame.setFillColor(sf::Color(36, 26, 18));
    canvasFrame.setOutlineColor(sf::Color(215, 175, 88));
    canvasFrame.setOutlineThickness(2.f);
    window.draw(canvasFrame);

    constexpr float tileScale = FULL_TILE_SCALE; // 10.f
    if (textureInitialized)
    {
        sf::Sprite fullSprite(mapTexture);
        fullSprite.setScale({ tileScale, tileScale });
        fullSprite.setPosition({ FULL_MAP_X, FULL_MAP_Y });
        window.draw(fullSprite);
    }

    // Координатная сетка каждые 10 тайлов
    for (int gx = 10; gx < World::WIDTH; gx += 10)
    {
        sf::RectangleShape vLine({ 1.f, FULL_MAP_H });
        vLine.setPosition({ FULL_MAP_X + gx * tileScale, FULL_MAP_Y });
        vLine.setFillColor(sf::Color(255, 240, 200, 32));
        window.draw(vLine);
    }
    for (int gy = 10; gy < World::HEIGHT; gy += 10)
    {
        sf::RectangleShape hLine({ FULL_MAP_W, 1.f });
        hLine.setPosition({ FULL_MAP_X, FULL_MAP_Y + gy * tileScale });
        hLine.setFillColor(sf::Color(255, 240, 200, 32));
        window.draw(hLine);
    }

    // 4. Подписи ключевых ориентиров на карте (красивые таблички с золотой рамкой)
    auto drawMapLabel = [&](float tx, float ty, const std::string& label, sf::Color color) {
        sf::Text lbl(font);
        lbl.setString(toUtf8(label));
        lbl.setCharacterSize(13);
        lbl.setStyle(sf::Text::Bold);
        lbl.setFillColor(color);
        sf::FloatRect b = lbl.getLocalBounds();

        float lx = FULL_MAP_X + tx * tileScale - b.size.x / 2.f;
        float ly = FULL_MAP_Y + ty * tileScale - 9.f;

        sf::RectangleShape pill({ b.size.x + 12.f, 20.f });
        pill.setPosition({ lx - 6.f, ly - 2.f });
        pill.setFillColor(sf::Color(52, 36, 24, 215));
        pill.setOutlineColor(sf::Color(200, 158, 82, 200));
        pill.setOutlineThickness(1.f);
        window.draw(pill);

        lbl.setPosition({ lx - b.position.x, ly });
        window.draw(lbl);
    };

    drawMapLabel(6.5f, 9.6f, "Дом", sf::Color(255, 232, 175));
    drawMapLabel(24.5f, 13.5f, "Пруд", sf::Color(180, 235, 255));
    drawMapLabel(38.f, 34.f, "Лесное озеро", sf::Color(180, 235, 255));
    drawMapLabel(9.f, 33.f, "Карьер", sf::Color(230, 230, 238));
    drawMapLabel(40.f, 13.f, "Дубовая роща", sf::Color(180, 245, 175));

    // 5. Маркер игрока
    float playerTileX = 7.f;
    float playerTileY = 9.f;
    if (!house.isInside)
    {
        sf::Vector2f gp = player.getGroundPosition();
        playerTileX = gp.x / World::TILE_SIZE;
        playerTileY = gp.y / World::TILE_SIZE;
    }

    int pTx = std::clamp(static_cast<int>(std::floor(playerTileX)), 0, World::WIDTH - 1);
    int pTy = std::clamp(static_cast<int>(std::floor(playerTileY)), 0, World::HEIGHT - 1);

    sf::Vector2f playerMapPos = {
        FULL_MAP_X + playerTileX * tileScale,
        FULL_MAP_Y + playerTileY * tileScale
    };
    drawPlayerDot(window, playerMapPos, 6.f, sf::Color(255, 240, 80));

    // 6. Подсветка наведённого курсором тайла
    int hoverTx = -1;
    int hoverTy = -1;
    std::string hoverInfo;
    sf::FloatRect canvasRect = getFullMapCanvasRect();
    if (canvasRect.contains(mousePos))
    {
        hoverTx = std::clamp(static_cast<int>((mousePos.x - FULL_MAP_X) / tileScale), 0, World::WIDTH - 1);
        hoverTy = std::clamp(static_cast<int>((mousePos.y - FULL_MAP_Y) / tileScale), 0, World::HEIGHT - 1);

        sf::RectangleShape hl({ tileScale, tileScale });
        hl.setPosition({ FULL_MAP_X + hoverTx * tileScale, FULL_MAP_Y + hoverTy * tileScale });
        hl.setFillColor(sf::Color(255, 255, 160, 70));
        hl.setOutlineColor(sf::Color(255, 235, 110));
        hl.setOutlineThickness(1.5f);
        window.draw(hl);

        hoverInfo = getZoneName(hoverTx, hoverTy, false);
        const Tile& ht = world.map[hoverTy][hoverTx];
        if (ht.type == TileType::Farmland)
        {
            if (ht.overgrown)
                hoverInfo = World::isPlotUnlocked(ht.plotId) ? "Заросшая грядка (нужна мотыга)" : "Закрытый огородный участок";
            else if (ht.plantStage == 4)
                hoverInfo = (ht.cropType == CropType::Chamomile) ? "Спелая ромашка!" : "Спелые ягоды!";
            else if (ht.plantStage > 0)
                hoverInfo = (ht.cropType == CropType::Chamomile) ? "Посевы ромашки" : "Посевы ягод";
            else
                hoverInfo = ht.watered ? "Политая грядка" : "Вспаханная грядка";
        }
        else if (ht.type == TileType::Water)
        {
            hoverInfo = "Водоем (источник воды)";
        }
        else if (ht.type == TileType::Path)
        {
            hoverInfo = "Тропинка к локации";
        }
        else if (ht.type == TileType::Fence)
        {
            hoverInfo = World::isPlotUnlocked(ht.plotId) ? "Забор огорода" : "Закрытый огородный участок";
        }

        if (hoverTx == 15 && hoverTy == 10) hoverInfo = "Доска заказов и лавка";
        for (const auto& c : chests)
        {
            if (c.isInside) continue;
            int cx = static_cast<int>(std::round(c.position.x / World::TILE_SIZE));
            int cy = static_cast<int>(std::round(c.position.y / World::TILE_SIZE));
            if (cx == hoverTx && cy == hoverTy)
                hoverInfo = (c.type == "shipping_bin") ? "Ящик сбыта товаров" : "Сундук";
        }
        for (const auto& f : furniture)
        {
            if (f.isInside) continue;
            int fx = static_cast<int>(std::floor(f.position.x / World::TILE_SIZE));
            int fy = static_cast<int>(std::floor(f.position.y / World::TILE_SIZE));
            if (fx == hoverTx && fy == hoverTy && f.id == "cauldron")
                hoverInfo = "Алхимический котел";
        }
    }

    // 7. Правая панель (крупный текст + тёплые карточки)
    float sideX = FULL_CANVAS_X + FULL_CANVAS_SIZE + 18.f;
    float sideY = FULL_CANVAS_Y;
    float sideW = FULL_WIN_X + FULL_WIN_W - sideX - 20.f;

    sf::RectangleShape sideBg({ sideW, FULL_CANVAS_SIZE });
    sideBg.setPosition({ sideX, sideY });
    sideBg.setFillColor(sf::Color(54, 39, 28, 240));
    sideBg.setOutlineColor(sf::Color(175, 136, 80));
    sideBg.setOutlineThickness(1.6f);
    window.draw(sideBg);

    float cy = sideY + 14.f;

    // Позиция игрока
    sf::Text posHeader(font);
    posHeader.setString(toUtf8("ВАШЕ ПОЛОЖЕНИЕ"));
    posHeader.setCharacterSize(15);
    posHeader.setStyle(sf::Text::Bold);
    posHeader.setFillColor(sf::Color(255, 224, 120));
    posHeader.setPosition({ sideX + 14.f, cy });
    window.draw(posHeader);
    cy += 24.f;

    sf::Text posDetails(font);
    posDetails.setString(toUtf8(getZoneName(pTx, pTy, house.isInside) +
        "\nКоординаты: " + std::to_string(pTx) + ", " + std::to_string(pTy)));
    posDetails.setCharacterSize(14);
    posDetails.setFillColor(sf::Color(245, 235, 215));
    posDetails.setPosition({ sideX + 14.f, cy });
    window.draw(posDetails);
    cy += 48.f;

    sf::RectangleShape div1({ sideW - 28.f, 1.5f });
    div1.setPosition({ sideX + 14.f, cy });
    div1.setFillColor(sf::Color(150, 114, 70));
    window.draw(div1);
    cy += 12.f;

    // Легенда
    sf::Text legHeader(font);
    legHeader.setString(toUtf8("ЛЕГЕНДА"));
    legHeader.setCharacterSize(15);
    legHeader.setStyle(sf::Text::Bold);
    legHeader.setFillColor(sf::Color(255, 224, 120));
    legHeader.setPosition({ sideX + 14.f, cy });
    window.draw(legHeader);
    cy += 24.f;

    struct LegendEntry { sf::Color col; std::string label; };
    const LegendEntry entries[] = {
        { sf::Color(255, 240, 80), "Вы (персонаж)" },
        { sf::Color(168, 76, 52),  "Дом алхимика" },
        { sf::Color(178, 134, 84), "Тропинки к локациям" },
        { sf::Color(134, 88, 52),  "Грядки (сух. / политые)" },
        { sf::Color(235, 65, 85),  "Спелые ягоды / ромашка" },
        { sf::Color(34, 118, 206), "Водоемы (пруд, озеро)" },
        { sf::Color(30, 96, 40),   "Дубы / саженцы" },
        { sf::Color(145, 155, 168),"Камни / пни (карьер)" },
        { sf::Color(255, 212, 42), "Ящик сбыта / сундук" },
        { sf::Color(105, 225, 125),"Алхимический котел" }
    };

    for (const auto& entry : entries)
    {
        sf::RectangleShape swatch({ 12.f, 12.f });
        swatch.setPosition({ sideX + 14.f, cy + 3.f });
        swatch.setFillColor(entry.col);
        swatch.setOutlineColor(sf::Color(30, 20, 12));
        swatch.setOutlineThickness(1.2f);
        window.draw(swatch);

        sf::Text lTxt(font);
        lTxt.setString(toUtf8(entry.label));
        lTxt.setCharacterSize(13);
        lTxt.setFillColor(sf::Color(236, 224, 204));
        lTxt.setPosition({ sideX + 34.f, cy });
        window.draw(lTxt);
        cy += 20.f;
    }

    cy += 8.f;
    sf::RectangleShape div2({ sideW - 28.f, 1.5f });
    div2.setPosition({ sideX + 14.f, cy });
    div2.setFillColor(sf::Color(150, 114, 70));
    window.draw(div2);
    cy += 12.f;

    // Живая статистика фермы
    int totalFarmland = 0;
    int ripeCrops = 0;
    for (int y = 0; y < World::HEIGHT; ++y)
    {
        for (int x = 0; x < World::WIDTH; ++x)
        {
            if (world.map[y][x].type == TileType::Farmland)
            {
                totalFarmland++;
                if (world.map[y][x].plantStage == 4) ripeCrops++;
            }
        }
    }
    int matureTrees = 0;
    int saplings = 0;
    for (const auto& tr : world.trees)
    {
        if (tr.stage == 2) matureTrees++;
        else saplings++;
    }
    int rocksAndStumps = 0;
    for (const auto& obj : world.objects)
    {
        if (obj.type != ObjectType::Weed) rocksAndStumps++;
    }

    sf::Text statHeader(font);
    statHeader.setString(toUtf8("СВОДКА ФЕРМЫ"));
    statHeader.setCharacterSize(15);
    statHeader.setStyle(sf::Text::Bold);
    statHeader.setFillColor(sf::Color(255, 224, 120));
    statHeader.setPosition({ sideX + 14.f, cy });
    window.draw(statHeader);
    cy += 24.f;

    sf::Text statTxt(font);
    statTxt.setString(toUtf8(
        "Грядок: " + std::to_string(totalFarmland) + " (созрело: " + std::to_string(ripeCrops) + ")\n" +
        "Дубов: " + std::to_string(matureTrees) + "  |  Саженцев: " + std::to_string(saplings) + "\n" +
        "Камней и пней: " + std::to_string(rocksAndStumps)
    ));
    statTxt.setCharacterSize(13);
    statTxt.setFillColor(sf::Color(215, 232, 205));
    statTxt.setPosition({ sideX + 14.f, cy });
    window.draw(statTxt);
    cy += 62.f;

    // Информация под курсором мыши
    if (hoverTx != -1)
    {
        sf::RectangleShape hovBox({ sideW - 28.f, 48.f });
        hovBox.setPosition({ sideX + 14.f, cy });
        hovBox.setFillColor(sf::Color(76, 56, 40));
        hovBox.setOutlineColor(sf::Color(225, 180, 90));
        hovBox.setOutlineThickness(1.3f);
        window.draw(hovBox);

        sf::Text hovTxt(font);
        hovTxt.setString(toUtf8("Тайл [" + std::to_string(hoverTx) + ", " + std::to_string(hoverTy) + "]\n" + hoverInfo));
        hovTxt.setCharacterSize(13);
        hovTxt.setFillColor(sf::Color(255, 235, 155));
        hovTxt.setPosition({ sideX + 22.f, cy + 6.f });
        window.draw(hovTxt);
    }

    // Подсказка в самом низу панели
    sf::Text hintTxt(font);
    hintTxt.setString(toUtf8("[M] или [Esc] — закрыть карту"));
    hintTxt.setCharacterSize(13);
    hintTxt.setFillColor(sf::Color(215, 198, 172));
    hintTxt.setPosition({ sideX + 16.f, sideY + FULL_CANVAS_SIZE - 26.f });
    window.draw(hintTxt);
}
