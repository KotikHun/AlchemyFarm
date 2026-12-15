#include "core/Game.hpp"
#include <iostream>
#include <cmath>

// ============================================
// КОНСТРУКТОР
// ============================================
Game::Game()
    : window(sf::VideoMode({ 1080, 900 }), toUtf8("Alchemy Farm")),
      player(),
      weather(),
      quests(),
      placement(),
      rainDrops(weather.rainDrops),
      dailyQuests(quests.dailyQuests),
      shopCatalog(quests.shopCatalog),
      isOrdersBoardOpen(quests.isOpen),
      ordersBoardTab(quests.activeTab),
      nearOrdersBoard(quests.nearBoard),
      chestSprite(placement.chestSprite),
      bedSprite(placement.bedSprite),
      tableSprite(placement.tableSprite),
      cauldronAnimSprite(placement.cauldronAnimSprite),
      carpetSprite(placement.carpetSprite),
      windowSprite(placement.windowSprite)
{
    window.setFramerateLimit(60);
    window.setKeyRepeatEnabled(false);

    // Загрузка базы предметов из JSON
    if (!itemDB.loadFromFile("data/items.json"))
    {
        std::cerr << "Game: cannot load data/items.json" << std::endl;
    }



    // Маркер тайла перед игроком
    targetMarker.setSize({ World::TILE_SIZE, World::TILE_SIZE });
    targetMarker.setFillColor(sf::Color(255, 255, 0, 80));
    targetMarker.setOutlineColor(sf::Color(255, 255, 255, 140));
    targetMarker.setOutlineThickness(1.5f);

    // Частицы для фона главного меню
    initParticles();

    // Начальная генерация мира и стартовых объектов
    startNewGame();

    // Иконка окна приложения
    sf::Image windowIcon;
    if (windowIcon.loadFromFile("assets/sprites/icons/grand_nectar.png") ||
        windowIcon.loadFromFile("assets/sprites/icons/energy_potion.png"))
    {
        window.setIcon(windowIcon.getSize(), windowIcon.getPixelsPtr());
    }

    camera.init(VIRTUAL_WIDTH, VIRTUAL_HEIGHT);
    updateLetterboxView(window.getSize().x, window.getSize().y);
    initRain();
    initShopCatalog();
    initDailyQuests(1);

    // Старт с главного меню
    gameState = GameState::MainMenu;
    currentModal = MenuModal::None;
    refreshSaveSlots();
}

// ============================================
// ИНИЦИАЛИЗАЦИЯ И ОБНОВЛЕНИЕ ЧАСТИЦ МЕНЮ
// ============================================
void Game::initParticles()
{
    menuParticles.clear();
    for (int i = 0; i < 40; i++)
    {
        MenuParticle p;
        p.pos = { static_cast<float>(rand() % 960), static_cast<float>(rand() % 800) };
        p.vel = { ((rand() % 20) - 10) * 1.5f, -15.f - (rand() % 25) };
        p.alpha = 140.f + (rand() % 90);
        p.size = 2.f + (rand() % 3);
        p.maxLife = 3.f + (rand() % 4);
        p.life = ((rand() % 100) / 100.f) * p.maxLife;

        int cType = rand() % 3;
        if (cType == 0) p.color = sf::Color(255, 220, 110);      // Золотистый
        else if (cType == 1) p.color = sf::Color(120, 230, 160); // Травяной
        else p.color = sf::Color(160, 215, 255);                 // Магический синий

        menuParticles.push_back(p);
    }
}

void Game::updateParticles(float dt)
{
    for (auto& p : menuParticles)
    {
        p.pos += p.vel * dt;
        p.pos.x += std::sin(menuAnimTime * 2.f + p.pos.y * 0.05f) * 8.f * dt;
        p.life += dt;
        if (p.life >= p.maxLife || p.pos.y < -15.f)
        {
            p.pos = { static_cast<float>(rand() % 960), 810.f };
            p.vel = { ((rand() % 20) - 10) * 1.5f, -15.f - (rand() % 25) };
            p.life = 0.f;
            p.maxLife = 3.f + (rand() % 4);
        }
    }
}

// ============================================
// ВИРТУАЛЬНЫЙ ЭКРАН И LETTERBOX (СОХРАНЕНИЕ ПРОПОРЦИЙ)
// ============================================
void Game::updateLetterboxView(unsigned int windowWidth, unsigned int windowHeight)
{
    camera.updateViewport(windowWidth, windowHeight, VIRTUAL_WIDTH, VIRTUAL_HEIGHT);
    window.setView(camera.uiView);
}

sf::Vector2f Game::getMouseVirtualCoords() const
{
    return camera.mapPixelToUI(sf::Mouse::getPosition(window), window);
}

sf::Vector2i Game::getMouseVirtualPixel() const
{
    sf::Vector2f c = getMouseVirtualCoords();
    return sf::Vector2i(static_cast<int>(std::round(c.x)), static_cast<int>(std::round(c.y)));
}

sf::Vector2f Game::getMouseWorldCoords() const
{
    return camera.mapPixelToWorld(sf::Mouse::getPosition(window), window);
}

sf::Vector2i Game::getMouseWorldPixel() const
{
    sf::Vector2f c = getMouseWorldCoords();
    return sf::Vector2i(static_cast<int>(std::floor(c.x)), static_cast<int>(std::floor(c.y)));
}

// ============================================
// START NEW GAME
// ============================================
void Game::startNewGame()
{
    // 1. Сброс игрока
    player.energy = player.maxEnergy;
    player.isExhausted = false;
    player.waterLevel = Player::MAX_WATER;
    player.isActing = false;
    player.actionTimer = 0.f;
    player.dirX = 0;
    player.dirY = 1;
    player.gold = 0;
    player.shape.setPosition({ house.exteriorPos.x + 32.f - 16.f, house.exteriorPos.y - 48.f });

    // 2. Сброс инвентаря на стартовый набор: только инструменты и 5 семян ягод
    inv = Inventory();
    inv.addItem("hoe", 1, 1);
    inv.addItem("watering_can", 1, 1);
    inv.addItem("axe", 1, 1);
    inv.addItem("pickaxe", 1, 1);
    inv.addItem("seeds", 5, 99);

    // 3. Сброс времени
    timeSystem = TimeSystem();

    // 4. Сброс дома и интерьера
    house.isInside = false;

    // 5. Генерация новой карты мира
    world.generateNewMap(rand() % 1000);

    // 6. Очистка и установка стартовых сундуков и мебели
    chests.clear();
    furniture.clear();
    droppedItems.clear();
    floatingTexts.clear();

    // Стартовый деревянный сундук на улице (Tile 13, 10) — пустой для хранения вещей
    Chest chest;
    chest.slotCount = 18;
    chest.type = "wooden";
    chest.position = { 13 * 32.f, 10 * 32.f }; // { 416.f, 320.f }
    chest.isInside = false;
    chests.push_back(chest);

    // Ящик сбыта товаров (Shipping Bin) возле дома (Tile 12, 10)
    Chest shippingBin;
    shippingBin.slotCount = 18;
    shippingBin.type = "shipping_bin";
    shippingBin.position = { 12 * 32.f, 10 * 32.f }; // { 384.f, 320.f }
    shippingBin.isInside = false;
    chests.push_back(shippingBin);

    // Магический котел возле сундука (Tile 14, 10)
    Furniture cauldronObj;
    cauldronObj.id = "cauldron";
    cauldronObj.position = { 14 * 32.f, 10 * 32.f }; // { 448.f, 320.f }
    cauldronObj.isInside = false;
    furniture.push_back(cauldronObj);

    // Внутри дома: кровать и ковер
    Furniture bedObj;
    bedObj.id = "bed";
    bedObj.position = { House::ROOM_X + 32.f, House::ROOM_Y + 85.f };
    bedObj.isInside = true;
    furniture.push_back(bedObj);

    Furniture carpetObj;
    carpetObj.id = "carpet";
    carpetObj.position = { House::ROOM_X + 160.f, House::ROOM_Y + 80.f };
    carpetObj.isInside = true;
    furniture.push_back(carpetObj);

    // 7. Сброс алхимии и навыков
    skills.reset();
    alchemy.isCauldronOpen = false;
    alchemy.isTableOpen = false;
    alchemy.showRecipes = false;

    // 8. Сброс окон и слота
    activeSlot = 0;
    isInventoryOpen = false;
    mapUI.isFullMapOpen = false;
    isDragging = false;
    isStickyDrag = false;
    rmbInspectPending = false;
    draggedItem = Item{};
    draggedFromSlot = -1;
    draggedFromChest = false;
    selectedInvSlot = -1;
    selectedChestSlot = -1;
    lastClickSlot = -1;
    nearbyChest = nullptr;
    nearbyFurnitureIdx = -1;
    playerPrompt.clear();
    inspectedItemId.clear();
    inspectedItemQuality = ItemQuality::Normal;

    triggerActiveSlotNotification();

    lastIsInside = house.isInside;
    camera.snapTo(player.shape.getPosition(), house.isInside, static_cast<float>(World::WIDTH), static_cast<float>(World::HEIGHT));
    mapUI.forceRefresh(world, house, chests, furniture);
}

// ============================================
// ЗАПУСК ЗАГРУЗКИ НОВОЙ ИГРЫ
// ============================================
void Game::startLoadingGame()
{
    gameState = GameState::Loading;
    loadingProgress = 0.f;
    loadingTimer = 0.f;
    currentTipIndex = rand() % 5;
    loadingStageText = "Инициализация алхимических систем...";

    // Генерация свежего мира и сброс состояния
    startNewGame();
}

void Game::updateMenu(float dt)
{
    menuAnimTime += dt;
    updateParticles(dt);

    sf::Vector2i mpos = getMouseVirtualPixel();
    hoveredMenuButton = -1;

    if (currentModal == MenuModal::None)
    {
        for (int i = 0; i < 6; i++)
        {
            if (UI::getMainMenuButtonRect(i).contains(static_cast<sf::Vector2f>(mpos)))
            {
                hoveredMenuButton = i;
                break;
            }
        }
    }
    else if (currentModal == MenuModal::Controls)
    {
        if (UI::getControlsBackButtonRect().contains(static_cast<sf::Vector2f>(mpos)))
        {
            hoveredMenuButton = 0;
        }
    }
    else if (currentModal == MenuModal::About)
    {
        if (UI::getAboutBackButtonRect().contains(static_cast<sf::Vector2f>(mpos)))
        {
            hoveredMenuButton = 0; // Для подсветки кнопки Назад в drawAboutModal
        }
    }
}

void Game::updateLoading(float dt)
{
    menuAnimTime += dt;
    loadingTimer += dt;
    float duration = 1.8f;
    loadingProgress = loadingTimer / duration;

    if (loadingProgress < 0.25f)
    {
        loadingStageText = "Очистка поля и вспашка почвы...";
    }
    else if (loadingProgress < 0.50f)
    {
        loadingStageText = "Генерация водоема и лесных зарослей...";
    }
    else if (loadingProgress < 0.75f)
    {
        loadingStageText = "Подготовка инструментов, семян и зелий...";
    }
    else if (loadingProgress < 0.95f)
    {
        loadingStageText = "Обустройство дома и алхимической лаборатории...";
    }
    else
    {
        loadingStageText = "Мир готов! Добро пожаловать на ферму!";
    }

    if (loadingProgress >= 1.0f)
    {
        loadingProgress = 1.0f;
        gameState = GameState::Playing;
    }
}

void Game::handleMenuEvents(const sf::Event& event)
{
    sf::Vector2i mpos = getMouseVirtualPixel();
    float mx = static_cast<float>(mpos.x);
    float my = static_cast<float>(mpos.y);

    if (const auto* mouseBtn = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (mouseBtn->button == sf::Mouse::Button::Left)
        {
            if (currentModal == MenuModal::None)
            {
                for (int i = 0; i < 6; i++)
                {
                    if (UI::getMainMenuButtonRect(i).contains(static_cast<sf::Vector2f>(mpos)))
                    {
                        if (i == 0) // Новая игра -> запуск загрузки
                        {
                            startLoadingGame();
                        }
                        else if (i == 1) // Загрузить игру
                        {
                            currentModal = MenuModal::Saves;
                            isSaveMode = false;
                            pendingDeleteSlot = -1;
                            refreshSaveSlots();
                        }
                        else if (i == 2) // Настройки
                        {
                            currentModal = MenuModal::Settings;
                        }
                        else if (i == 3) // Управление
                        {
                            currentModal = MenuModal::Controls;
                        }
                        else if (i == 4) // Об игре
                        {
                            currentModal = MenuModal::About;
                        }
                        else if (i == 5) // Выход
                        {
                            window.close();
                        }
                        return;
                    }
                }
            }
            else if (currentModal == MenuModal::Settings)
            {
                // Кнопка звука [ - ]
                if (UI::getSettingsSoundMinusRect().contains(static_cast<sf::Vector2f>(mpos)))
                {
                    settings.soundVolume = std::max(0, settings.soundVolume - 10);
                }
                // Кнопка звука [ + ]
                else if (UI::getSettingsSoundPlusRect().contains(static_cast<sf::Vector2f>(mpos)))
                {
                    settings.soundVolume = std::min(100, settings.soundVolume + 10);
                }
                // Кнопка музыки [ - ]
                else if (UI::getSettingsMusicMinusRect().contains(static_cast<sf::Vector2f>(mpos)))
                {
                    settings.musicVolume = std::max(0, settings.musicVolume - 10);
                }
                // Кнопка музыки [ + ]
                else if (UI::getSettingsMusicPlusRect().contains(static_cast<sf::Vector2f>(mpos)))
                {
                    settings.musicVolume = std::min(100, settings.musicVolume + 10);
                }
                // Кнопка Назад
                else if (UI::getSettingsBackButtonRect().contains(static_cast<sf::Vector2f>(mpos)))
                {
                    currentModal = MenuModal::None;
                }
            }
            else if (currentModal == MenuModal::Controls)
            {
                if (UI::getControlsBackButtonRect().contains(static_cast<sf::Vector2f>(mpos)))
                {
                    currentModal = MenuModal::None;
                }
            }
            else if (currentModal == MenuModal::Saves)
            {
                bool handled = false;
                for (int i = 0; i < 3; i++)
                {
                    const SaveSlotInfo& sInfo = (i < static_cast<int>(cachedSaveSlots.size())) ? cachedSaveSlots[i] : SaveSlotInfo{};

                    if (sInfo.exists)
                    {
                        // Кнопка [Загрузить / Записать]
                        if (UI::getSavesActionBtnRect(i).contains(static_cast<sf::Vector2f>(mpos)))
                        {
                            if (isSaveMode)
                            {
                                saveCurrentGame(i + 1);
                                refreshSaveSlots();
                            }
                            else
                            {
                                loadGameFromSlot(i + 1);
                            }
                            handled = true;
                            break;
                        }

                        // Кнопка [Удалить]
                        if (UI::getSavesDeleteBtnRect(i).contains(static_cast<sf::Vector2f>(mpos)))
                        {
                            if (pendingDeleteSlot == (i + 1))
                            {
                                deleteGameSlot(i + 1);
                                refreshSaveSlots();
                                pendingDeleteSlot = -1;
                            }
                            else
                            {
                                pendingDeleteSlot = i + 1;
                                sound.playClick();
                            }
                            handled = true;
                            break;
                        }
                    }
                    else if (isSaveMode)
                    {
                        // Пустой слот: кнопка [Сохранить]
                        if (UI::getSavesEmptyBtnRect(i).contains(static_cast<sf::Vector2f>(mpos)))
                        {
                            saveCurrentGame(i + 1);
                            refreshSaveSlots();
                            handled = true;
                            break;
                        }
                    }
                }

                // Кнопка [ НАЗАД ]
                if (!handled && UI::getSavesBackButtonRect().contains(static_cast<sf::Vector2f>(mpos)))
                {
                    currentModal = MenuModal::None;
                    pendingDeleteSlot = -1;
                    sound.playClick();
                }
                else if (!handled)
                {
                    pendingDeleteSlot = -1;
                }
            }
            else if (currentModal == MenuModal::Controls)
            {
                if (UI::getControlsBackButtonRect().contains(static_cast<sf::Vector2f>(mpos)))
                {
                    currentModal = MenuModal::None;
                }
            }
            else if (currentModal == MenuModal::About)
            {
                // Кнопка Назад
                if (UI::getAboutBackButtonRect().contains(static_cast<sf::Vector2f>(mpos)))
                {
                    currentModal = MenuModal::None;
                }
            }
        }
    }
    else if (const auto* keyPressed = event.getIf<sf::Event::KeyPressed>())
    {
        if (keyPressed->code == sf::Keyboard::Key::Escape)
        {
            if (currentModal != MenuModal::None)
            {
                currentModal = MenuModal::None;
            }
        }
        else if (keyPressed->code == sf::Keyboard::Key::Enter)
        {
            if (currentModal == MenuModal::None)
            {
                startLoadingGame();
            }
        }
    }
}

void Game::handleLoadingEvents(const sf::Event& event)
{
    if (const auto* keyPressed = event.getIf<sf::Event::KeyPressed>())
    {
        if (keyPressed->code == sf::Keyboard::Key::Space ||
            keyPressed->code == sf::Keyboard::Key::Enter)
        {
            loadingProgress = 1.0f;
            gameState = GameState::Playing;
        }
    }
    else if (const auto* mouseBtn = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (mouseBtn->button == sf::Mouse::Button::Left)
        {
            loadingProgress = 1.0f;
            gameState = GameState::Playing;
        }
    }
}

void Game::handlePauseEvents(const sf::Event& event)
{
    sf::Vector2i mpos = getMouseVirtualPixel();
    float mx = static_cast<float>(mpos.x);
    float my = static_cast<float>(mpos.y);

    if (const auto* mouseBtn = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (mouseBtn->button == sf::Mouse::Button::Left)
        {
            if (currentModal == MenuModal::None)
            {
                for (int i = 0; i < 7; i++)
                {
                    if (UI::getPauseMenuButtonRect(i).contains(static_cast<sf::Vector2f>(mpos)))
                    {
                        sound.playClick();
                        if (i == 0) // Продолжить
                        {
                            gameState = GameState::Playing;
                        }
                        else if (i == 1) // Сохранить игру
                        {
                            currentModal = MenuModal::Saves;
                            isSaveMode = true;
                            pendingDeleteSlot = -1;
                            refreshSaveSlots();
                        }
                        else if (i == 2) // Загрузить игру
                        {
                            currentModal = MenuModal::Saves;
                            isSaveMode = false;
                            pendingDeleteSlot = -1;
                            refreshSaveSlots();
                        }
                        else if (i == 3) // Настройки
                        {
                            currentModal = MenuModal::Settings;
                        }
                        else if (i == 4) // Управление
                        {
                            currentModal = MenuModal::Controls;
                        }
                        else if (i == 5) // В главное меню
                        {
                            gameState = GameState::MainMenu;
                            currentModal = MenuModal::None;
                        }
                        else if (i == 6) // Выйти из игры
                        {
                            window.close();
                        }
                        return;
                    }
                }
            }
            else if (currentModal == MenuModal::Saves)
            {
                bool handled = false;
                for (int i = 0; i < 3; i++)
                {
                    const SaveSlotInfo& sInfo = (i < static_cast<int>(cachedSaveSlots.size())) ? cachedSaveSlots[i] : SaveSlotInfo{};

                    if (sInfo.exists)
                    {
                        // Кнопка [Загрузить / Записать]
                        if (UI::getSavesActionBtnRect(i).contains(static_cast<sf::Vector2f>(mpos)))
                        {
                            if (isSaveMode)
                            {
                                saveCurrentGame(i + 1);
                                refreshSaveSlots();
                            }
                            else
                            {
                                loadGameFromSlot(i + 1);
                            }
                            handled = true;
                            break;
                        }

                        // Кнопка [Удалить]
                        if (UI::getSavesDeleteBtnRect(i).contains(static_cast<sf::Vector2f>(mpos)))
                        {
                            if (pendingDeleteSlot == (i + 1))
                            {
                                deleteGameSlot(i + 1);
                                refreshSaveSlots();
                                pendingDeleteSlot = -1;
                            }
                            else
                            {
                                pendingDeleteSlot = i + 1;
                                sound.playClick();
                            }
                            handled = true;
                            break;
                        }
                    }
                    else if (isSaveMode)
                    {
                        // Пустой слот: кнопка [Сохранить]
                        if (UI::getSavesEmptyBtnRect(i).contains(static_cast<sf::Vector2f>(mpos)))
                        {
                            saveCurrentGame(i + 1);
                            refreshSaveSlots();
                            handled = true;
                            break;
                        }
                    }
                }

                // Кнопка [ НАЗАД ]
                if (!handled && UI::getSavesBackButtonRect().contains(static_cast<sf::Vector2f>(mpos)))
                {
                    currentModal = MenuModal::None;
                    pendingDeleteSlot = -1;
                    sound.playClick();
                }
                else if (!handled)
                {
                    pendingDeleteSlot = -1;
                }
            }
            else if (currentModal == MenuModal::Settings)
            {
                // Кнопка звука [ - ]
                if (UI::getSettingsSoundMinusRect().contains(static_cast<sf::Vector2f>(mpos)))
                {
                    settings.soundVolume = std::max(0, settings.soundVolume - 10);
                }
                // Кнопка звука [ + ]
                else if (UI::getSettingsSoundPlusRect().contains(static_cast<sf::Vector2f>(mpos)))
                {
                    settings.soundVolume = std::min(100, settings.soundVolume + 10);
                }
                // Кнопка музыки [ - ]
                else if (UI::getSettingsMusicMinusRect().contains(static_cast<sf::Vector2f>(mpos)))
                {
                    settings.musicVolume = std::max(0, settings.musicVolume - 10);
                }
                // Кнопка музыки [ + ]
                else if (UI::getSettingsMusicPlusRect().contains(static_cast<sf::Vector2f>(mpos)))
                {
                    settings.musicVolume = std::min(100, settings.musicVolume + 10);
                }
                // Кнопка Назад
                else if (UI::getSettingsBackButtonRect().contains(static_cast<sf::Vector2f>(mpos)))
                {
                    currentModal = MenuModal::None;
                }
            }
            else if (currentModal == MenuModal::Controls)
            {
                if (UI::getControlsBackButtonRect().contains(static_cast<sf::Vector2f>(mpos)))
                {
                    currentModal = MenuModal::None;
                }
            }
        }
    }
    else if (const auto* keyPressed = event.getIf<sf::Event::KeyPressed>())
    {
        if (keyPressed->code == sf::Keyboard::Key::Escape)
        {
            if (currentModal != MenuModal::None)
            {
                currentModal = MenuModal::None;
            }
            else
            {
                gameState = GameState::Playing;
            }
        }
    }
}

// ============================================
// СИСТЕМА СОХРАНЕНИЙ И СЛОТОВ
// ============================================
void Game::refreshSaveSlots()
{
    cachedSaveSlots = SaveManager::getAllSlotsInfo();
}

void Game::saveCurrentGame(int slot)
{
    currentSaveSlot = slot;
    bool ok = SaveManager::saveGame(slot, player, inv, timeSystem, world, house, chests, furniture, alchemy, &skills);
    if (ok)
    {
        sound.playCoin();
        FloatingText ft;
        ft.text = "Игра сохранена в Слот " + std::to_string(slot) + "!";
        ft.position = { 340.f, 210.f };
        ft.color = sf::Color(140, 255, 140);
        ft.timer = 2.5f;
        floatingTexts.push_back(ft);
    }
}

void Game::loadGameFromSlot(int slot)
{
    if (!SaveManager::doesSlotExist(slot)) return;
    currentSaveSlot = slot;
    currentModal = MenuModal::None;
    sound.playClick();

    gameState = GameState::Loading;
    loadingProgress = 0.f;
    loadingTimer = 0.f;
    currentTipIndex = rand() % 5;
    loadingStageText = "Загрузка сохраненных данных мира...";

    skills.reset();
    SaveManager::loadGame(slot, player, inv, timeSystem, world, house, chests, furniture, alchemy, &skills);
    triggerActiveSlotNotification();

    mapUI.isFullMapOpen = false;
    isInventoryOpen = false;
    isDragging = false;
    isStickyDrag = false;
    rmbInspectPending = false;
    draggedItem = Item{};
    draggedFromSlot = -1;
    draggedFromChest = false;
    selectedInvSlot = -1;
    selectedChestSlot = -1;
    lastClickSlot = -1;
    lastIsInside = house.isInside;
    camera.snapTo(player.shape.getPosition(), house.isInside, static_cast<float>(World::WIDTH), static_cast<float>(World::HEIGHT));
    mapUI.forceRefresh(world, house, chests, furniture);
}

void Game::deleteGameSlot(int slot)
{
    SaveManager::deleteSlot(slot);
    sound.playPop();
    FloatingText ft;
    ft.text = "Сохранение в слоте " + std::to_string(slot) + " удалено.";
    ft.position = { 340.f, 210.f };
    ft.color = sf::Color(255, 130, 130);
    ft.timer = 2.0f;
    floatingTexts.push_back(ft);
}

// ============================================
// СОН В КРОВАТИ И СМЕНА ДНЯ
// ============================================
void Game::sleepInBed(bool fullRest)
{
    DayNightCycle::sleepInBed(fullRest, isTransitioningSleep, isTransitioningWake, fadeTarget, sleepReport, sound);
}

void Game::triggerSleep(bool fullRest)
{
    DayNightCycle::triggerSleep(fullRest, sleepReport, timeSystem, player, chests, itemDB, isInventoryOpen, alchemy, nearbyChest, isSleepNextHovered, &skills);
    gameState = GameState::Sleeping;
}

void Game::wakeUpFromSleep()
{
    DayNightCycle::wakeUpFromSleep(sleepReport, timeSystem, world, house, player, quests, inv, chests, furniture, alchemy, floatingTexts, currentSaveSlot, cachedSaveSlots, &skills);
    gameState = GameState::Playing;
    mapUI.forceRefresh(world, house, chests, furniture);
}

void Game::handleSleepingEvents(const sf::Event& event)
{
    if (isTransitioningSleep || isTransitioningWake) return;

    sf::Vector2i mpos = getMouseVirtualPixel();

    if (const auto* mouseBtn = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (mouseBtn->button == sf::Mouse::Button::Left)
        {
            if (UI::getSleepReportNextButtonRect().contains(static_cast<sf::Vector2f>(mpos)))
            {
                sound.playCoin();
                isTransitioningWake = true;
                fadeTarget = 255.f;
                return;
            }
        }
    }
    else if (const auto* keyPressed = event.getIf<sf::Event::KeyPressed>())
    {
        if (keyPressed->code == sf::Keyboard::Key::Space ||
            keyPressed->code == sf::Keyboard::Key::Enter ||
            keyPressed->code == sf::Keyboard::Key::E)
        {
            sound.playCoin();
            isTransitioningWake = true;
            fadeTarget = 255.f;
            return;
        }
    }
}

// ============================================
// ИГРОВОЙ ЦИКЛ
// ============================================
void Game::run()
{
    while (window.isOpen())
    {
        float dt = clock.restart().asSeconds();
        if (dt > 0.1f) dt = 0.1f;

        handleEvents();
        update(dt);
        render();
    }
}

// ============================================
// ОБРАБОТКА ВВОДА
// ============================================
void Game::handleEvents()
{
    while (const auto event = window.pollEvent())
    {
        if (event->is<sf::Event::Closed>())
        {
            window.close();
            return;
        }

        // Автоматическое сохранение пропорций (letterbox / pillarbox) при изменении размера окна
        if (const auto* resized = event->getIf<sf::Event::Resized>())
        {
            updateLetterboxView(resized->size.x, resized->size.y);
            continue;
        }

        // Обработка главного меню
        if (gameState == GameState::MainMenu)
        {
            handleMenuEvents(*event);
            continue;
        }

        // Обработка экрана загрузки
        if (gameState == GameState::Loading)
        {
            handleLoadingEvents(*event);
            continue;
        }

        // Обработка меню паузы
        if (gameState == GameState::PauseMenu)
        {
            handlePauseEvents(*event);
            continue;
        }

        // Обработка сна и отчёта о доходах
        if (gameState == GameState::Sleeping)
        {
            handleSleepingEvents(*event);
            continue;
        }

        // Обработка доски объявлений и заказов
        if (isOrdersBoardOpen)
        {
            handleOrdersBoardEvents(*event);
            continue;
        }

        // Блокировка управления во время затемнения экрана при переходе сна
        if (isTransitioningSleep || isTransitioningWake)
        {
            continue;
        }

        // --- КЛАВИАТУРА ---
        if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>())
        {
            // Escape: закрыть открытые окна или открыть меню паузы
            if (keyPressed->code == sf::Keyboard::Key::Escape)
            {
                if (isOrdersBoardOpen) isOrdersBoardOpen = false;
                else if (mapUI.isFullMapOpen) mapUI.isFullMapOpen = false;
                else if (alchemy.showRecipes) alchemy.showRecipes = false;
                else if (alchemy.isCauldronOpen) alchemy.isCauldronOpen = false;
                else if (alchemy.isTableOpen) alchemy.isTableOpen = false;
                else if (nearbyChest && nearbyChest->isOpen) { cancelInventoryDrag(); nearbyChest->isOpen = false; selectedChestSlot = -1; selectedInvSlot = -1; }
                else if (isInventoryOpen) { cancelInventoryDrag(); isInventoryOpen = false; selectedInvSlot = -1; }
                else
                {
                    gameState = GameState::PauseMenu;
                    hoveredPauseButton = -1;
                    currentModal = MenuModal::None;
                }
                return;
            }

            // Быстрое сохранение на F5
            if (keyPressed->code == sf::Keyboard::Key::F5)
            {
                saveCurrentGame(currentSaveSlot);
                refreshSaveSlots();
                return;
            }

            // Открытие / закрытие большой карты мира на M
            if (keyPressed->code == sf::Keyboard::Key::M)
            {
                if (!alchemy.isCauldronOpen && !alchemy.isTableOpen)
                {
                    mapUI.isFullMapOpen = !mapUI.isFullMapOpen;
                    if (mapUI.isFullMapOpen)
                    {
                        cancelInventoryDrag();
                        isInventoryOpen = false;
                        if (nearbyChest != nullptr) nearbyChest->isOpen = false;
                        selectedInvSlot = -1;
                        selectedChestSlot = -1;
                        mapUI.forceRefresh(world, house, chests, furniture);
                    }
                    sound.playClick();
                }
                return;
            }

            // Свернуть / развернуть мини-карту (радар) на N
            if (keyPressed->code == sf::Keyboard::Key::N)
            {
                mapUI.showMinimap = !mapUI.showMinimap;
                sound.playClick();
                return;
            }

            // Открытие / закрытие рецептов в котле на R
            if (keyPressed->code == sf::Keyboard::Key::R)
            {
                if (alchemy.isCauldronOpen)
                {
                    alchemy.showRecipes = !alchemy.showRecipes;
                    return;
                }
            }

            // Открытие / закрытие инвентаря на I или Tab
            if (keyPressed->code == sf::Keyboard::Key::I || keyPressed->code == sf::Keyboard::Key::Tab)
            {
                if (!alchemy.isCauldronOpen && !alchemy.isTableOpen)
                {
                    mapUI.isFullMapOpen = false;
                    if (isInventoryOpen)
                    {
                        cancelInventoryDrag();
                        selectedInvSlot = -1;
                        selectedChestSlot = -1;
                    }
                    isInventoryOpen = !isInventoryOpen;
                    if (isInventoryOpen && nearbyChest != nullptr)
                    {
                        nearbyChest->isOpen = false;
                    }
                }
                return;
            }

            // Выбор слота хотбара 1-9
            if (keyPressed->code >= sf::Keyboard::Key::Num1 && keyPressed->code <= sf::Keyboard::Key::Num9)
            {
                activeSlot = static_cast<int>(keyPressed->code) - static_cast<int>(sf::Keyboard::Key::Num1);
                triggerActiveSlotNotification();
                return;
            }

            // Взаимодействие на E
            if (keyPressed->code == sf::Keyboard::Key::E)
            {
                if (player.isActing) return;

                if (isOrdersBoardOpen)
                {
                    isOrdersBoardOpen = false;
                    return;
                }
                if (mapUI.isFullMapOpen)
                {
                    mapUI.isFullMapOpen = false;
                    return;
                }
                if (alchemy.isCauldronOpen)
                {
                    if (alchemy.showRecipes)
                    {
                        alchemy.showRecipes = false;
                        return;
                    }
                    alchemy.isCauldronOpen = false;
                    return;
                }
                if (alchemy.isTableOpen)
                {
                    alchemy.isTableOpen = false;
                    return;
                }
                if (nearbyChest != nullptr && nearbyChest->isOpen)
                {
                    cancelInventoryDrag();
                    nearbyChest->isOpen = false;
                    selectedChestSlot = -1;
                    selectedInvSlot = -1;
                    return;
                }
                if (isInventoryOpen)
                {
                    cancelInventoryDrag();
                    isInventoryOpen = false;
                    selectedInvSlot = -1;
                    return;
                }

                // Открытие доски заказов снаружи
                if (nearOrdersBoard)
                {
                    isOrdersBoardOpen = true;
                    sound.playClick();
                    return;
                }

                PlayerInteractionController::handleUseAction(player, inv, activeSlot, world, house, chests, furniture, nearbyChest, nearbyFurnitureIdx, alchemy, placement, sound, itemDB, floatingTexts, droppedItems, isTransitioningSleep, isTransitioningWake, fadeTarget, sleepReport, timeSystem.isRaining, &skills);
                return;
            }

            // Выбросить предмет на Q
            if (keyPressed->code == sf::Keyboard::Key::Q)
            {
                PlayerInteractionController::handleDropItem(player, inv, activeSlot, droppedItems);
                return;
            }
        }

        // --- МЫШЬ (ЛКМ) ---
        if (const auto* mousePressed = event->getIf<sf::Event::MouseButtonPressed>())
        {
            if (mousePressed->button == sf::Mouse::Button::Left)
            {
                sf::Vector2i mousePixel = getMouseVirtualPixel();
                float mx = static_cast<float>(mousePixel.x);
                float my = static_cast<float>(mousePixel.y);

                // 0. Большая карта мира [M]
                if (mapUI.isFullMapOpen)
                {
                    if (MapUI::getFullMapCloseButtonRect().contains({ mx, my }))
                    {
                        mapUI.isFullMapOpen = false;
                        sound.playClick();
                    }
                    return;
                }

                // 1. Интерактивный котел
                if (alchemy.isCauldronOpen)
                {
                    if (AlchemyController::handleCauldronClick(mx, my, alchemy, inv, sound, itemDB, floatingTexts))
                        return;
                }

                // 2. Стол алхимика (Ступка и пестик)
                if (alchemy.isTableOpen)
                {
                    if (AlchemyController::handleTableClick(mx, my, alchemy, inv, sound, itemDB, floatingTexts))
                        return;
                }

                // 3. Вкладки и крафт в инвентаре
                bool chestOpen = (nearbyChest != nullptr && nearbyChest->isOpen);
                if (isInventoryOpen && !chestOpen)
                {
                    int totalPotionPages = std::max(1, static_cast<int>((alchemy.getRecipes().size() + 2) / 3));
                    if (InventoryController::handleTabClicks(mx, my, currentTab, journalCategory, journalPage, totalPotionPages, sound))
                    {
                        if (currentTab != InventoryTab::Backpack)
                        {
                            cancelInventoryDrag();
                            selectedInvSlot = -1;
                        }
                        return;
                    }
                    if (currentTab == InventoryTab::Crafting)
                    {
                        if (InventoryController::handleCraftingClick(mx, my, inv, player, sound, floatingTexts))
                            return;
                    }
                }

                // 4. Выделение ячеек, разделение стопок, двойной клик (быстрый перенос) и Drag & Drop
                // Доступно ТОЛЬКО когда открыт сундук ИЛИ открыта вкладка «Рюкзак»
                if (chestOpen || (isInventoryOpen && currentTab == InventoryTab::Backpack))
                {
                    if (isDragging && isStickyDrag)
                    {
                        int dstChest = chestOpen ? getChestSlotUnderMouse(mousePixel) : -1;
                        int dstInv = getSlotUnderMouse(mousePixel);
                        InventoryController::handleDragRelease(mx, my, mousePixel, isDragging, draggedItem, draggedFromSlot,
                            draggedFromChest, nearbyChest, inv, itemDB, sound, floatingTexts, player.shape.getPosition());
                        isStickyDrag = false;
                        lastClickSlot = -1;
                        sound.playPop();

                        if (dstChest != -1)
                        {
                            selectedChestSlot = dstChest;
                            selectedInvSlot = -1;
                        }
                        else if (dstInv != -1)
                        {
                            selectedInvSlot = dstInv;
                            selectedChestSlot = -1;
                            if (dstInv < UI::HOTBAR_SLOTS)
                            {
                                activeSlot = dstInv;
                                triggerActiveSlotNotification();
                            }
                        }
                        return;
                    }

                    if (chestOpen && nearbyChest != nullptr && nearbyChest->type != "shipping_bin" &&
                        UI::getChestDepositSimilarRect().contains(static_cast<sf::Vector2f>(mousePixel)))
                    {
                        cancelInventoryDrag();
                        lastClickSlot = -1;
                        int moved = StorageSystem::transferMatchingToChest(inv, *nearbyChest, itemDB);
                        if (moved > 0)
                        {
                            sound.playPop();
                            activeItemNotification = "Сложено похожее: +" + std::to_string(moved) + " шт.";
                        }
                        else
                        {
                            sound.playClick();
                            activeItemNotification = "Нет подходящих предметов (или сундук полон)";
                        }
                        activeNotificationTimer = 2.0f;
                        return;
                    }

                    bool isCtrl = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LControl) ||
                                  sf::Keyboard::isKeyPressed(sf::Keyboard::Key::RControl);
                    int cslot = chestOpen ? getChestSlotUnderMouse(mousePixel) : -1;
                    int slot = getSlotUnderMouse(mousePixel);

                    if (isCtrl && InventoryController::trySplitStack(mousePixel, isInventoryOpen, nearbyChest, inv,
                                    isDragging, isStickyDrag, draggedItem, draggedFromSlot, draggedFromChest, draggedFromHotbar))
                    {
                        lastClickSlot = -1;
                        if (cslot != -1) { selectedChestSlot = cslot; selectedInvSlot = -1; }
                        else if (slot != -1) { selectedInvSlot = slot; selectedChestSlot = -1; }
                        sound.playPop();
                        return;
                    }

                    if (cslot != -1)
                    {
                        selectedChestSlot = cslot;
                        selectedInvSlot = -1;
                        bool isDouble = (lastClickSlot == cslot && lastClickWasChest &&
                                         doubleClickClock.getElapsedTime().asSeconds() <= 0.35f);
                        if (isDouble && nearbyChest != nullptr)
                        {
                            cancelInventoryDrag();
                            lastClickSlot = -1;
                            if (StorageSystem::transferToPlayer(*nearbyChest, cslot, inv, itemDB))
                            {
                                sound.playPop();
                            }
                            return;
                        }
                        lastClickSlot = cslot;
                        lastClickWasChest = true;
                        doubleClickClock.restart();
                    }
                    else if (slot != -1)
                    {
                        selectedInvSlot = slot;
                        selectedChestSlot = -1;
                        if (slot < UI::HOTBAR_SLOTS)
                        {
                            activeSlot = slot;
                            triggerActiveSlotNotification();
                        }

                        bool isDouble = (lastClickSlot == slot && !lastClickWasChest &&
                                         doubleClickClock.getElapsedTime().asSeconds() <= 0.35f);
                        if (isDouble)
                        {
                            cancelInventoryDrag();
                            lastClickSlot = -1;
                            bool moved = false;
                            if (chestOpen && nearbyChest != nullptr)
                            {
                                moved = StorageSystem::transferToChest(inv, slot, *nearbyChest, itemDB, floatingTexts, player.shape.getPosition());
                            }
                            else
                            {
                                moved = StorageSystem::transferBetweenHotbarAndBackpack(inv, slot, itemDB);
                            }
                            if (moved) sound.playPop();
                            return;
                        }
                        lastClickSlot = slot;
                        lastClickWasChest = false;
                        doubleClickClock.restart();
                    }
                    else
                    {
                        lastClickSlot = -1;
                    }

                    bool isShift = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LShift) ||
                                   sf::Keyboard::isKeyPressed(sf::Keyboard::Key::RShift);
                    if (InventoryController::handleDragStart(mx, my, mousePixel, isShift, isInventoryOpen, nearbyChest,
                            inv, itemDB, floatingTexts, player.shape.getPosition(), isDragging, draggedItem,
                            draggedFromSlot, draggedFromChest, draggedFromHotbar))
                    {
                        return;
                    }
                }
                else if (!isInventoryOpen && !alchemy.isCauldronOpen && !alchemy.isTableOpen)
                {
                    // Клик по мини-карте (свернуть [—] или открыть полную карту)
                    if (MapUI::getMinimapCollapseRect(mapUI.showMinimap).contains({ mx, my }))
                    {
                        mapUI.showMinimap = !mapUI.showMinimap;
                        sound.playClick();
                        return;
                    }
                    if (mapUI.showMinimap && MapUI::getMinimapOpenFullRect().contains({ mx, my }))
                    {
                        mapUI.isFullMapOpen = true;
                        mapUI.forceRefresh(world, house, chests, furniture);
                        sound.playClick();
                        return;
                    }

                    // Клик мыши по ячейке хотбара делает её активной (всегда в виртуальных координатах)
                    float totalHotbarWidth = UI::HOTBAR_SLOTS * UI::SLOT_SIZE + (UI::HOTBAR_SLOTS + 1) * UI::SLOT_PADDING;
                    float hotbarX = (VIRTUAL_WIDTH - totalHotbarWidth) / 2.f;
                    float hotbarY = VIRTUAL_HEIGHT - UI::SLOT_SIZE - 20.f;

                    bool clickedHotbar = false;
                    for (int i = 0; i < UI::HOTBAR_SLOTS; i++)
                    {
                        float sx = hotbarX + UI::SLOT_PADDING + i * (UI::SLOT_SIZE + UI::SLOT_PADDING);
                        if (isInside(mx, my, sx, hotbarY, UI::SLOT_SIZE))
                        {
                            activeSlot = i;
                            triggerActiveSlotNotification();
                            clickedHotbar = true;
                            return;
                        }
                    }

                    if (!clickedHotbar)
                    {
                        const Item& actItm = inv.getSlot(activeSlot);
                        if (actItm.id == "axe" || actItm.id == "pickaxe")
                        {
                            if (tryPickupFurniture())
                            {
                                player.playAction(actItm.id == "axe" ? PlayerAction::Axe : PlayerAction::Pickaxe);
                                return;
                            }
                        }
                        else if (actItm.id == "chest" || actItm.id == "bed" || actItm.id == "alchemist_table" ||
                                 actItm.id == "cauldron" || actItm.id == "carpet")
                        {
                            sf::Vector2i tc = player.getTileCoords();
                            int ptx = tc.x;
                            int pty = tc.y;
                            sf::Vector2i mw = getMouseWorldPixel();
                            int htx = static_cast<int>(std::floor(mw.x / 32.f));
                            int hty = static_cast<int>(std::floor(mw.y / 32.f));

                            if (std::abs(htx - ptx) <= 3 && std::abs(hty - pty) <= 3)
                            {
                                if (tryPlaceFurnitureAt(actItm.id, htx, hty))
                                {
                                    return;
                                }
                            }
                            else
                            {
                                if (tryPlaceFurniture(actItm.id))
                                {
                                    return;
                                }
                            }
                        }
                    }
                }
            }
            // ПКМ: Подробный осмотр предмета или употребление зелий/ягод
            else if (mousePressed->button == sf::Mouse::Button::Right)
            {
                if (mapUI.isFullMapOpen)
                {
                    return;
                }
                sf::Vector2i mousePixel = getMouseVirtualPixel();
                float mx = static_cast<float>(mousePixel.x);
                float my = static_cast<float>(mousePixel.y);

                // 1. Проверяем клик ПКМ по предмету в котле или на столе алхимика
                if (alchemy.isCauldronOpen || alchemy.isTableOpen)
                {
                    if (AlchemyController::handleRightClick(mx, my, alchemy, inv, inspectedItemId, &inspectedItemQuality))
                        return;
                }

                // 3. Проверяем клик ПКМ по предмету в инвентаре или сундуке
                if ((nearbyChest && nearbyChest->isOpen) || (isInventoryOpen && currentTab == InventoryTab::Backpack))
                {
                    if (isDragging)
                    {
                        if (InventoryController::tryPlaceOneFromDragged(mousePixel, isDragging, isStickyDrag, draggedItem,
                                draggedFromSlot, draggedFromChest, nearbyChest, inv, itemDB, floatingTexts, player.shape.getPosition()))
                        {
                            sound.playPop();
                        }
                        return;
                    }

                    if (nearbyChest && nearbyChest->isOpen)
                    {
                        int cslot = getChestSlotUnderMouse(mousePixel);
                        if (cslot != -1 && !nearbyChest->inventory.getSlot(cslot).isEmpty())
                        {
                            const Item& cItm = nearbyChest->inventory.getSlot(cslot);
                            selectedChestSlot = cslot;
                            selectedInvSlot = -1;
                            if (cItm.count <= 1)
                            {
                                rmbInspectPending = false;
                                inspectedItemId = cItm.id;
                                inspectedItemQuality = cItm.quality;
                            }
                            else
                            {
                                rmbInspectPending = true;
                                rmbPressSlot = cslot;
                                rmbPressFromChest = true;
                                rmbHoldClock.restart();
                            }
                            return;
                        }
                    }
                    int slot = getSlotUnderMouse(mousePixel);
                    if (slot != -1 && !inv.getSlot(slot).isEmpty())
                    {
                        const Item& sItm = inv.getSlot(slot);
                        selectedInvSlot = slot;
                        selectedChestSlot = -1;
                        if (sItm.count <= 1)
                        {
                            rmbInspectPending = false;
                            inspectedItemId = sItm.id;
                            inspectedItemQuality = sItm.quality;
                        }
                        else
                        {
                            rmbInspectPending = true;
                            rmbPressSlot = slot;
                            rmbPressFromChest = false;
                            rmbHoldClock.restart();
                        }
                        return;
                    }
                    return;
                }
                if (isInventoryOpen)
                {
                    return;
                }

                // 4. Проверяем клик ПКМ по ячейке хотбара на главном экране (в виртуальных координатах)
                float totalHotbarWidth = UI::HOTBAR_SLOTS * UI::SLOT_SIZE + (UI::HOTBAR_SLOTS + 1) * UI::SLOT_PADDING;
                float hotbarX = (VIRTUAL_WIDTH - totalHotbarWidth) / 2.f;
                float hotbarY = VIRTUAL_HEIGHT - UI::SLOT_SIZE - 20.f;

                for (int i = 0; i < UI::HOTBAR_SLOTS; i++)
                {
                    float sx = hotbarX + UI::SLOT_PADDING + i * (UI::SLOT_SIZE + UI::SLOT_PADDING);
                    if (isInside(mx, my, sx, hotbarY, UI::SLOT_SIZE))
                    {
                        const Item& sItem = inv.getSlot(i);
                        if (!sItem.isEmpty())
                        {
                            inspectedItemId = sItem.id;
                            inspectedItemQuality = sItem.quality;
                            return;
                        }
                    }
                }

                // 5. Если клик ПКМ совершен в мире — употребление зелья/ягоды или установка мебели
                PlayerInteractionController::handleConsumeOrUseItem(player, inv, activeSlot, world, house,
                    chests, furniture, placement, itemDB, floatingTexts, &skills);
            }
        }

        // --- МЫШЬ (ОТПУСКАНИЕ КНОПОК) ---
        if (const auto* mouseReleased = event->getIf<sf::Event::MouseButtonReleased>())
        {
            if (mouseReleased->button == sf::Mouse::Button::Right)
            {
                bool wasPending = rmbInspectPending;
                rmbInspectPending = false;
                inspectedItemId.clear();
                inspectedItemQuality = ItemQuality::Normal;

                if (wasPending && !isDragging && rmbHoldClock.getElapsedTime().asSeconds() < 0.20f)
                {
                    sf::Vector2i mousePixel = getMouseVirtualPixel();
                    bool chestOpenNow = (nearbyChest != nullptr && nearbyChest->isOpen);
                    bool sameSlot = rmbPressFromChest
                        ? (chestOpenNow && getChestSlotUnderMouse(mousePixel) == rmbPressSlot)
                        : (getSlotUnderMouse(mousePixel) == rmbPressSlot);
                    if (sameSlot && InventoryController::trySplitStack(mousePixel, isInventoryOpen, nearbyChest, inv,
                                        isDragging, isStickyDrag, draggedItem, draggedFromSlot, draggedFromChest, draggedFromHotbar))
                    {
                        sound.playPop();
                    }
                }
            }
            if (mouseReleased->button == sf::Mouse::Button::Left && isDragging && !isStickyDrag)
            {
                sf::Vector2i mousePixel = getMouseVirtualPixel();
                float mx = static_cast<float>(mousePixel.x);
                float my = static_cast<float>(mousePixel.y);
                bool chestOpenNow = (nearbyChest != nullptr && nearbyChest->isOpen);
                int dstChest = chestOpenNow ? getChestSlotUnderMouse(mousePixel) : -1;
                int dstInv = getSlotUnderMouse(mousePixel);

                InventoryController::handleDragRelease(mx, my, mousePixel, isDragging, draggedItem, draggedFromSlot,
                    draggedFromChest, nearbyChest, inv, itemDB, sound, floatingTexts, player.shape.getPosition());

                if (dstChest != -1)
                {
                    selectedChestSlot = dstChest;
                    selectedInvSlot = -1;
                }
                else if (dstInv != -1)
                {
                    selectedInvSlot = dstInv;
                    selectedChestSlot = -1;
                    if (dstInv < UI::HOTBAR_SLOTS)
                    {
                        activeSlot = dstInv;
                        triggerActiveSlotNotification();
                    }
                }
            }
        }

        // --- КОЛЕСИКО МЫШИ (ЗУМ КАМЕРЫ) ---
        if (const auto* wheelEvent = event->getIf<sf::Event::MouseWheelScrolled>())
        {
            bool anyModalOpen = isInventoryOpen || (nearbyChest && nearbyChest->isOpen) ||
                                alchemy.isCauldronOpen || alchemy.isTableOpen || isOrdersBoardOpen ||
                                mapUI.isFullMapOpen ||
                                gameState == GameState::MainMenu || gameState == GameState::PauseMenu;
            if (!anyModalOpen && gameState == GameState::Playing)
            {
                camera.handleZoom(wheelEvent->delta);
            }
        }
    }
}

// ============================================
// ПОИСК СЛОТА СУНДУКА ПОД МЫШЬЮ
// ============================================
int Game::getChestSlotUnderMouse(sf::Vector2i mousePos)
{
    return InventoryController::getChestSlotUnderMouse(mousePos, nearbyChest);
}

// ============================================
// ПОИСК СЛОТА ПОД МЫШЬЮ
// ============================================
int Game::getSlotUnderMouse(sf::Vector2i mousePos)
{
    bool chestOpen = (nearbyChest != nullptr && nearbyChest->isOpen);
    return InventoryController::getSlotUnderMouse(mousePos, chestOpen);
}

void Game::cancelInventoryDrag()
{
    if (!isDragging) return;
    if (draggedFromChest && nearbyChest != nullptr && draggedFromSlot >= 0 && draggedFromSlot < nearbyChest->slotCount)
    {
        if (nearbyChest->inventory.getSlot(draggedFromSlot).isEmpty())
            nearbyChest->inventory.setSlot(draggedFromSlot, draggedItem);
        else
            nearbyChest->inventory.addItem(draggedItem.id, draggedItem.count, 99, draggedItem.quality);
    }
    else if (draggedFromSlot >= 0 && draggedFromSlot < Inventory::SIZE)
    {
        if (inv.getSlot(draggedFromSlot).isEmpty())
            inv.setSlot(draggedFromSlot, draggedItem);
        else
            inv.addItem(draggedItem.id, draggedItem.count, 99, draggedItem.quality);
    }
    isDragging = false;
    isStickyDrag = false;
    rmbInspectPending = false;
    draggedItem = Item{};
    draggedFromSlot = -1;
    draggedFromChest = false;
}

// ============================================
// УВЕДОМЛЕНИЕ О ПРЕДМЕТЕ В РУКЕ
// ============================================
void Game::triggerActiveSlotNotification()
{
    const Item& itm = inv.getSlot(activeSlot);
    if (!itm.isEmpty())
    {
        const ItemData* d = itemDB.find(itm.id);
        std::string label = (d ? d->name : itm.id) + getQualityTag(itm.quality);
        if (itm.id == "watering_can")
        {
            label += " (" + std::to_string(player.waterLevel) + "/" + std::to_string(Player::MAX_WATER) + ")";
        }
        activeItemNotification = label;
        activeNotificationTimer = 1.5f;
    }
    else
    {
        activeItemNotification = "";
        activeNotificationTimer = 0.f;
    }
}

// ============================================
// ОБНОВЛЕНИЕ СОСТОЯНИЯ
// ============================================
void Game::update(float dt)
{
    // Синхронизация громкости музыки, эффектов и аудио-системы
    sound.update();
    sound.setVolume(static_cast<float>(settings.soundVolume));
    sound.setMusicVolume(static_cast<float>(settings.musicVolume));
    sound.updateAmbience(dt, gameState == GameState::Playing, timeSystem.isRaining, house.isInside, timeSystem.getHour());

    // Обновление плавного перехода экрана (Fade in / Fade out)
    if (fadeAlpha < fadeTarget)
    {
        fadeAlpha = std::min(fadeAlpha + fadeSpeed * dt, fadeTarget);
    }
    else if (fadeAlpha > fadeTarget)
    {
        fadeAlpha = std::max(fadeAlpha - fadeSpeed * dt, fadeTarget);
    }

    if (isTransitioningSleep && fadeAlpha >= 254.f)
    {
        isTransitioningSleep = false;
        triggerSleep(sleepReport.fullRest);
        fadeTarget = 0.f; // плавно осветляем экран отчёта о продажах
    }
    else if (isTransitioningWake && fadeAlpha >= 254.f)
    {
        isTransitioningWake = false;
        wakeUpFromSleep();
        fadeTarget = 0.f; // плавно осветляем экран пробуждения в новом дне
    }

    if (gameState == GameState::MainMenu)
    {
        updateMenu(dt);
        return;
    }

    if (gameState == GameState::Loading)
    {
        updateLoading(dt);
        return;
    }

    if (gameState == GameState::PauseMenu)
    {
        sf::Vector2i mpos = getMouseVirtualPixel();
        hoveredPauseButton = -1;
        if (currentModal == MenuModal::None)
        {
            for (int i = 0; i < 7; i++)
            {
                if (UI::getPauseMenuButtonRect(i).contains(static_cast<sf::Vector2f>(mpos)))
                {
                    hoveredPauseButton = i;
                    break;
                }
            }
        }
        else if (currentModal == MenuModal::Controls)
        {
            if (UI::getControlsBackButtonRect().contains(static_cast<sf::Vector2f>(mpos)))
            {
                hoveredPauseButton = 0;
            }
        }
        return;
    }

    if (gameState == GameState::Sleeping)
    {
        menuAnimTime += dt;
        sf::Vector2i mpos = getMouseVirtualPixel();
        isSleepNextHovered = UI::getSleepReportNextButtonRect().contains(static_cast<sf::Vector2f>(mpos));
        return;
    }

    // 1. Время и суточный цикл
    timeSystem.update(dt);
    weather.update(dt, timeSystem.isRaining);

    // Дождь автоматически поливает все грядки на улице
    if (timeSystem.isRaining)
    {
        for (int y = 0; y < World::HEIGHT; ++y)
        {
            for (int x = 0; x < World::WIDTH; ++x)
            {
                if (world.map[y][x].type == 1 && !world.map[y][x].overgrown && !world.map[y][x].watered)
                {
                    world.map[y][x].watered = true;
                }
            }
        }
    }

    // Комендантский час: если игрок не лег спать до 02:00 — потеря сознания!
    if (timeSystem.hasPassedOut())
    {
        sleepInBed(false);
    }

    // 2. Алхимия: варка в котле
    if (alchemy.isBrewing)
    {
        alchemy.brewTimer += dt;
        if (alchemy.brewTimer >= AlchemySystem::BREW_DURATION)
        {
            BrewResult res = alchemy.finishBrewing(skills.getDoubleBrewChance(), skills.getPotionUpgradeChance());
            sound.playBrew();
            FloatingText ft;
            ft.text = res.message;
            ft.position = { 500.f, 250.f };
            if (!res.success)
                ft.color = sf::Color(255, 120, 120);
            else if (res.resultCount > 1)
                ft.color = sf::Color(235, 185, 255);
            else if (res.resultQuality == ItemQuality::Gold)
                ft.color = sf::Color(255, 220, 75);
            else if (res.resultQuality == ItemQuality::Silver)
                ft.color = sf::Color(195, 228, 255);
            else
                ft.color = sf::Color(140, 255, 140);
            ft.timer = (res.resultCount > 1 || res.resultQuality != ItemQuality::Normal) ? 2.4f : 2.0f;
            floatingTexts.push_back(ft);

            if (res.success)
            {
                skills.stats.potionsBrewed += res.resultCount;
                if (res.resultQuality == ItemQuality::Silver) skills.stats.silverItemsFound += res.resultCount;
                else if (res.resultQuality == ItemQuality::Gold) skills.stats.goldItemsFound += res.resultCount;

                int newLvl = 0;
                if (skills.addXp(SkillType::Alchemy, 14, newLvl))
                {
                    sound.playLevelUp();
                    FloatingText lvlFt;
                    lvlFt.text = "Навык: " + SkillSystem::getSkillName(SkillType::Alchemy) + " ур. " + std::to_string(newLvl) + "!";
                    lvlFt.position = { 340.f, 210.f };
                    lvlFt.color = sf::Color(255, 225, 90);
                    lvlFt.timer = 2.8f;
                    floatingTexts.push_back(lvlFt);
                }
            }
        }
    }

    // 3. Алхимия: измельчение в ступке
    if (alchemy.isGrinding)
    {
        alchemy.grindTimer += dt;
        if (alchemy.grindTimer >= AlchemySystem::GRIND_DURATION)
        {
            if (alchemy.finishGrinding())
            {
                skills.stats.powdersGround++;
                FloatingText ft;
                ft.text = "+1 Порошок получен!" + getQualityTag(alchemy.mortarOutput.quality);
                ft.position = { 550.f, 250.f };
                if (alchemy.mortarOutput.quality == ItemQuality::Gold)
                    ft.color = sf::Color(255, 220, 75);
                else if (alchemy.mortarOutput.quality == ItemQuality::Silver)
                    ft.color = sf::Color(195, 228, 255);
                else
                    ft.color = sf::Color(255, 215, 100);
                ft.timer = 1.5f;
                floatingTexts.push_back(ft);

                int newLvl = 0;
                if (skills.addXp(SkillType::Alchemy, 6, newLvl))
                {
                    sound.playLevelUp();
                    FloatingText lvlFt;
                    lvlFt.text = "Навык: " + SkillSystem::getSkillName(SkillType::Alchemy) + " ур. " + std::to_string(newLvl) + "!";
                    lvlFt.position = { 340.f, 210.f };
                    lvlFt.color = sf::Color(255, 225, 90);
                    lvlFt.timer = 2.8f;
                    floatingTexts.push_back(lvlFt);
                }
            }
        }
    }

    // 4. Обновление анимаций мебели (котел 4 кадра; стол алхимика статичный)
    for (auto& f : furniture)
    {
        if (f.id == "cauldron")
        {
            f.animTimer += dt;
            if (f.animTimer >= 0.18f)
            {
                f.animTimer -= 0.18f;
                f.animFrame = (f.animFrame + 1) % 4;
            }
        }
    }

    // Показ или сброс карточки осмотра предмета при удержании ПКМ
    if (!sf::Mouse::isButtonPressed(sf::Mouse::Button::Right))
    {
        inspectedItemId.clear();
        inspectedItemQuality = ItemQuality::Normal;
        rmbInspectPending = false;
    }
    else if (rmbInspectPending && inspectedItemId.empty() && rmbHoldClock.getElapsedTime().asSeconds() >= 0.20f)
    {
        if (rmbPressFromChest && nearbyChest != nullptr && nearbyChest->isOpen &&
            rmbPressSlot >= 0 && rmbPressSlot < nearbyChest->slotCount)
        {
            const Item& itm = nearbyChest->inventory.getSlot(rmbPressSlot);
            if (!itm.isEmpty())
            {
                inspectedItemId = itm.id;
                inspectedItemQuality = itm.quality;
            }
        }
        else if (!rmbPressFromChest && rmbPressSlot >= 0 && rmbPressSlot < Inventory::SIZE)
        {
            const Item& itm = inv.getSlot(rmbPressSlot);
            if (!itm.isEmpty())
            {
                inspectedItemId = itm.id;
                inspectedItemQuality = itm.quality;
            }
        }
    }

    // 5. Перемещение игрока
    if (!isInventoryOpen && !alchemy.isCauldronOpen && !alchemy.isTableOpen &&
        !(nearbyChest && nearbyChest->isOpen) && !mapUI.isFullMapOpen && !isOrdersBoardOpen &&
        !isTransitioningSleep && !isTransitioningWake)
    {
        std::vector<sf::FloatRect> obstacles;
        if (house.isInside)
        {
            obstacles = house.getInteriorObstacles();
            for (const auto& c : chests)
            {
                if (c.isInside)
                    obstacles.push_back(sf::FloatRect(c.position, { 32.f, 32.f }));
            }
            for (const auto& f : furniture)
            {
                if (f.isInside)
                {
                    auto obs = f.getObstacle();
                    if (obs.size.x > 0.f && obs.size.y > 0.f)
                        obstacles.push_back(obs);
                }
            }
        }
        else
        {
            obstacles = world.getObstacles();
            auto houseObs = house.getExteriorObstacles();
            obstacles.insert(obstacles.end(), houseObs.begin(), houseObs.end());
            for (const auto& c : chests)
            {
                if (!c.isInside)
                    obstacles.push_back(sf::FloatRect(c.position, { 32.f, 32.f }));
            }
            for (const auto& f : furniture)
            {
                if (!f.isInside)
                {
                    auto obs = f.getObstacle();
                    if (obs.size.x > 0.f && obs.size.y > 0.f)
                        obstacles.push_back(obs);
                }
            }
            // Доска объявлений снаружи (Tile 15, 10 -> { 480.f, 320.f }, ровно 1 тайл)
            obstacles.push_back(sf::FloatRect({ 480.f, 320.f }, { 32.f, 32.f }));
        }
        float boundsW = house.isInside ? (House::ROOM_X + House::ROOM_W + 50.f) : (World::WIDTH * World::TILE_SIZE);
        float boundsH = house.isInside ? (House::ROOM_Y + House::ROOM_H + 50.f) : (World::HEIGHT * World::TILE_SIZE);
        player.update(dt, boundsW, boundsH, obstacles);

        // Звуки шагов под ногами (трава / грядка / деревянный пол дома)
        if (player.isMoving && !player.isActing)
        {
            footstepTimer -= dt;
            if (footstepTimer <= 0.f)
            {
                int tileType = 0;
                if (!house.isInside)
                {
                    sf::Vector2i tc = player.getTileCoords();
                    int tx = std::clamp(tc.x, 0, World::WIDTH - 1);
                    int ty = std::clamp(tc.y, 0, World::HEIGHT - 1);
                    tileType = world.map[ty][tx].type;
                }
                sound.playFootstep(house.isInside, tileType);
                footstepTimer = (player.speedBuffTimer > 0.f) ? 0.22f : 0.34f;
            }
        }
        else
        {
            footstepTimer = 0.05f;
        }
    }
    else
    {
        footstepTimer = 0.05f;
    }

    // 6. Всплывающие уведомления и тексты
    if (activeNotificationTimer > 0.f)
    {
        activeNotificationTimer -= dt;
    }

    for (auto it = floatingTexts.begin(); it != floatingTexts.end(); )
    {
        it->timer -= dt;
        it->position.y -= 18.f * dt;
        if (it->timer <= 0.f)
        {
            it = floatingTexts.erase(it);
        }
        else
        {
            ++it;
        }
    }

    // 7. Подбор предметов с земли на ферме
    if (!house.isInside)
    {
        sf::Vector2f ppos = player.shape.getPosition();
        for (auto it = droppedItems.begin(); it != droppedItems.end(); )
        {
            it->age += dt;
            float dx = ppos.x - it->position.x;
            float dy = ppos.y - it->position.y;
            if (dx * dx + dy * dy < 28.f * 28.f && it->age > 0.4f)
            {
                inv.addItem(it->item.id, it->item.count, 99, it->item.quality);

                FloatingText ft;
                const ItemData* d = itemDB.find(it->item.id);
                ft.text = "+" + std::to_string(it->item.count) + " " + (d ? d->name : it->item.id) + getQualityTag(it->item.quality);
                ft.position = it->position;
                if (it->item.quality == ItemQuality::Gold)
                {
                    ft.color = sf::Color(255, 218, 70);
                    ft.timer = 1.6f;
                }
                else if (it->item.quality == ItemQuality::Silver)
                {
                    ft.color = sf::Color(195, 228, 255);
                    ft.timer = 1.5f;
                }
                else
                {
                    ft.color = sf::Color(255, 255, 150);
                    ft.timer = 1.2f;
                }
                floatingTexts.push_back(ft);

                sound.playPop();
                it = droppedItems.erase(it);
            }
            else
            {
                ++it;
            }
        }
    }

    // 8. Проверка ближайших интерактивных объектов и подсказок
    Chest* prevNearby = nearbyChest;
    nearbyChest = nullptr;
    nearbyFurnitureIdx = -1;
    nearOrdersBoard = false;
    playerPrompt.clear();

    bool anyModalOpen = isInventoryOpen || (prevNearby != nullptr && prevNearby->isOpen) ||
                        alchemy.isCauldronOpen || alchemy.isTableOpen || isOrdersBoardOpen;
    if (anyModalOpen)
    {
        if (prevNearby != nullptr && prevNearby->isOpen)
        {
            nearbyChest = prevNearby;
        }
        return;
    }

    sf::Vector2f ppos = player.shape.getPosition();

    // Тайл строго перед персонажем (по направлению взгляда от основания ног)
    sf::Vector2i pTile = player.getTileCoords();
    int ptx = pTile.x;
    int pty = pTile.y;
    int targetTx = ptx + player.dirX;
    int targetTy = pty + player.dirY;
    sf::FloatRect targetTile({ targetTx * 32.f, targetTy * 32.f }, { 32.f, 32.f });

    const Item& activeItem = inv.getSlot(activeSlot);
    bool hasTool = (activeItem.id == "axe" || activeItem.id == "pickaxe");

    // 1. Проверка доски заказов снаружи (Tile 15, 10 -> { 480.f, 320.f })
    if (!house.isInside && targetTx == 15 && targetTy == 10)
    {
        nearOrdersBoard = true;
        playerPrompt = "[E] Доска объявлений и заказов";
    }

    // 2. Сундуки в текущей локации (взаимодействие ТОЛЬКО если персонаж смотрит прямо на тайл сундука)
    if (!nearOrdersBoard)
    {
        for (auto& chest : chests)
        {
            if (chest.isInside == house.isInside)
            {
                int cTx = static_cast<int>(std::round(chest.position.x / 32.f));
                int cTy = static_cast<int>(std::round(chest.position.y / 32.f));

                if (targetTx == cTx && targetTy == cTy)
                {
                    nearbyChest = &chest;
                    if (chest.type == "shipping_bin")
                    {
                        playerPrompt = "[E] Открыть ящик сбыта товаров";
                    }
                    else
                    {
                        if (hasTool) playerPrompt = "[E] Открыть | [ЛКМ x3] Забрать сундук";
                        else playerPrompt = "[E] Открыть сундук";
                    }
                    break;
                }
            }
        }
    }
    if (prevNearby != nullptr && nearbyChest != prevNearby)
    {
        prevNearby->isOpen = false;
    }

    // 3. Мебель в текущей локации (взаимодействие ТОЛЬКО если целевой тайл взгляда попадает на объект)
    if (nearbyChest == nullptr && !nearOrdersBoard)
    {
        for (size_t i = 0; i < furniture.size(); i++)
        {
            auto& f = furniture[i];
            if (f.isInside == house.isInside)
            {
                sf::FloatRect b = f.getBounds();
                if (b.findIntersection(targetTile).has_value())
                {
                    nearbyFurnitureIdx = static_cast<int>(i);
                    if (hasTool)
                    {
                        playerPrompt = "[E] Использовать | [ЛКМ x3] Забрать";
                    }
                    else if (f.id == "bed")
                    {
                        playerPrompt = "[E] Лечь спать";
                    }
                    else if (f.id == "cauldron")
                    {
                        playerPrompt = "[E] Варить зелья";
                    }
                    else if (f.id == "alchemist_table")
                    {
                        playerPrompt = "[E] Измельчить ингредиенты";
                    }
                    break;
                }
            }
        }
    }

    // Двери и установка предметов (вход и выход только если смотрим в сторону двери)
    if (playerPrompt.empty())
    {
        if (house.isInside && house.isNearExitDoor(ppos) && player.dirY > 0)
        {
            playerPrompt = "[E] Выйти на ферму";
        }
        else if (!house.isInside && house.isNearExteriorDoor(ppos) && player.dirY < 0)
        {
            playerPrompt = "[E] Войти в дом";
        }
        else if (activeItem.id == "chest" || activeItem.id == "bed" || activeItem.id == "alchemist_table" ||
                 activeItem.id == "cauldron" || activeItem.id == "carpet" || activeItem.id == "window")
        {
            playerPrompt = "[E] Установить перед собой | [ЛКМ] По сетке";
        }
        else if (!house.isInside && (activeItem.id == "watering_can" || activeItem.id == "empty_flask"))
        {
            sf::Vector2i wt = player.getTargetTileCoords();
            if (wt.x >= 0 && wt.x < World::WIDTH && wt.y >= 0 && wt.y < World::HEIGHT &&
                world.map[wt.y][wt.x].type == 2)
            {
                if (activeItem.id == "empty_flask")
                {
                    playerPrompt = "[E] Набрать воду во флакон";
                }
                else if (player.waterLevel < Player::MAX_WATER)
                {
                    playerPrompt = "[E] Набрать воду (" + std::to_string(player.waterLevel) + "/" + std::to_string(Player::MAX_WATER) + ")";
                }
                else
                {
                    playerPrompt = "Лейка полна (" + std::to_string(Player::MAX_WATER) + "/" + std::to_string(Player::MAX_WATER) + ")";
                }
            }
        }
        if (playerPrompt.empty() && !house.isInside)
        {
            sf::Vector2i tt = player.getTargetTileCoords();
            if (tt.x >= 0 && tt.x < World::WIDTH && tt.y >= 0 && tt.y < World::HEIGHT)
            {
                const Tile& targetT = world.map[tt.y][tt.x];
                if (targetT.type == 4 && targetT.plotId >= 0 && !World::isPlotUnlocked(targetT.plotId))
                {
                    playerPrompt = "Закрытый участок (откроется позже)";
                }
                else if (targetT.type == 1 && targetT.overgrown && World::isPlotUnlocked(targetT.plotId) && activeItem.id == "hoe")
                {
                    playerPrompt = "[E / ЛКМ] Взрыхлить заросшую грядку";
                }
            }
        }
    }

    // Мгновенный перенос фокуса камеры при переходе между улицей и домом
    if (lastIsInside != house.isInside)
    {
        camera.snapTo(player.shape.getPosition(), house.isInside, static_cast<float>(World::WIDTH), static_cast<float>(World::HEIGHT));
        lastIsInside = house.isInside;
    }

    // Обновление камеры (следование за игроком / комната дома, зум)
    camera.update(dt, player.shape.getPosition(), house.isInside, static_cast<float>(World::WIDTH), static_cast<float>(World::HEIGHT));

    // Обновление пиксельной текстуры карты мира и радара
    mapUI.update(dt, world, house, chests, furniture);
}

// ============================================
// ОТРИСОВКА
// ============================================
void Game::render()
{
    window.clear(sf::Color::Black);
    window.setView(camera.uiView);

    if (gameState == GameState::MainMenu)
    {
        ui.drawMainMenu(window, menuAnimTime, hoveredMenuButton, currentModal, settings, cachedSaveSlots, isSaveMode, pendingDeleteSlot, menuParticles);
        window.display();
        return;
    }

    if (gameState == GameState::Loading)
    {
        window.clear(sf::Color::Black);
        window.setView(camera.uiView);
        const std::vector<std::string> loadingTips = {
            "Удерживайте ПКМ на предмете в рюкзаке, чтобы узнать его цену, качество и эффекты.",
            "Внутри дома можно свободно расставлять мебель (сундуки, кровать, ковёр, котёл).",
            "Нажмите [R] возле котла, чтобы открыть алхимическую книгу рецептов зелий.",
            "Клик ПКМ или Ctrl+ЛКМ делит стопку пополам, а ПКМ с предметом кладёт по 1 штуке.",
            "Пополняйте лейку у пруда клавишей [E] и ложитесь спать до 02:00 для 100% энергии!"
        };
        std::string tip = loadingTips[currentTipIndex % loadingTips.size()];
        ui.drawLoadingScreen(window, loadingProgress, loadingStageText, tip, menuAnimTime);
        window.display();
        return;
    }

    if (gameState == GameState::Sleeping)
    {
        window.clear();
        window.setView(camera.uiView);
        ui.drawSleepReport(window, sleepReport, menuAnimTime, isSleepNextHovered);
        if (fadeAlpha > 0.5f)
        {
            sf::RectangleShape fadeRect({ VIRTUAL_WIDTH, VIRTUAL_HEIGHT });
            fadeRect.setFillColor(sf::Color(0, 0, 0, static_cast<std::uint8_t>(std::clamp(fadeAlpha, 0.f, 255.f))));
            window.draw(fadeRect);
        }
        window.display();
        return;
    }

    window.clear(sf::Color(20, 20, 25));

    // ============================================
    // ФАЗА 1: МИР (камера, следование за игроком, зум)
    // ============================================
    window.setView(camera.worldView);

    sf::Vector2f ppos = player.shape.getPosition();

    // 1. Отрисовка мира / интерьера дома (2 независимые локации)
    if (house.isInside)
    {
        // ЛОКАЦИЯ 2: ИНТЕРЬЕР ДОМА (ОТДЕЛЬНАЯ СЦЕНА)
        house.drawInterior(window);

        // Ковры на полу (под ногами игрока и под мебелью)
        for (const auto& f : furniture)
        {
            if (f.isInside && f.id == "carpet")
            {
                drawFurniturePiece(window, f);
            }
        }

        // Сундуки и мебель сзади игрока (выше по Y)
        for (const auto& c : chests)
        {
            if (c.isInside && c.position.y + 16.f <= ppos.y + 18.f)
            {
                chestSprite->setPosition(c.position);
                window.draw(*chestSprite);
            }
        }
        for (const auto& f : furniture)
        {
            if (f.isInside && f.id != "carpet" && f.getSortY() <= ppos.y + 18.f)
            {
                drawFurniturePiece(window, f);
            }
        }

        // Игрок и предмет в руках (при взгляде вверх предмет рисуется за персонажем)
        if (player.dirY < 0) ui.drawHeldItem(window, player, inv.getSlot(activeSlot));
        player.draw(window);
        if (player.dirY >= 0) ui.drawHeldItem(window, player, inv.getSlot(activeSlot));

        // Сундуки и мебель спереди игрока (ниже по Y)
        for (const auto& c : chests)
        {
            if (c.isInside && c.position.y + 16.f > ppos.y + 18.f)
            {
                chestSprite->setPosition(c.position);
                window.draw(*chestSprite);
            }
        }
        for (const auto& f : furniture)
        {
            if (f.isInside && f.id != "carpet" && f.getSortY() > ppos.y + 18.f)
            {
                drawFurniturePiece(window, f);
            }
        }
    }
    else
    {
        // ЛОКАЦИЯ 1: ВНЕШНИЙ МИР / УЛИЦА
        world.draw(window);

        auto drawNoticeBoard = [&](sf::RenderWindow& w) {
            float bx = 480.f;
            float by = 320.f;

            // Две деревянные стойки
            sf::RectangleShape postL({ 4.f, 30.f });
            postL.setPosition({ bx + 4.f, by + 2.f });
            postL.setFillColor(sf::Color(85, 48, 22));
            w.draw(postL);

            sf::RectangleShape postR({ 4.f, 30.f });
            postR.setPosition({ bx + 24.f, by + 2.f });
            postR.setFillColor(sf::Color(85, 48, 22));
            w.draw(postR);

            // Доска-щит
            sf::RectangleShape board({ 30.f, 20.f });
            board.setPosition({ bx + 1.f, by + 3.f });
            board.setFillColor(sf::Color(160, 105, 55));
            board.setOutlineColor(sf::Color(70, 38, 16));
            board.setOutlineThickness(1.5f);
            w.draw(board);

            // Горизонтальный шов
            sf::RectangleShape seam({ 28.f, 1.f });
            seam.setPosition({ bx + 2.f, by + 13.f });
            seam.setFillColor(sf::Color(115, 70, 32));
            w.draw(seam);

            // Верхний козырек
            sf::RectangleShape roof({ 32.f, 4.f });
            roof.setPosition({ bx, by });
            roof.setFillColor(sf::Color(110, 60, 24));
            roof.setOutlineColor(sf::Color(55, 28, 10));
            roof.setOutlineThickness(1.f);
            w.draw(roof);

            // Листок объявления 1
            sf::RectangleShape note1({ 9.f, 11.f });
            note1.setPosition({ bx + 4.f, by + 7.f });
            note1.setFillColor(sf::Color(245, 238, 210));
            note1.setOutlineColor(sf::Color(170, 150, 115));
            note1.setOutlineThickness(0.8f);
            w.draw(note1);

            sf::CircleShape pin1(1.2f);
            pin1.setPosition({ bx + 7.5f, by + 6.5f });
            pin1.setFillColor(sf::Color(220, 50, 50));
            w.draw(pin1);

            // Листок объявления 2
            sf::RectangleShape note2({ 10.f, 12.f });
            note2.setPosition({ bx + 16.f, by + 8.f });
            note2.setFillColor(sf::Color(240, 230, 195));
            note2.setOutlineColor(sf::Color(170, 150, 115));
            note2.setOutlineThickness(0.8f);
            w.draw(note2);

            sf::CircleShape pin2(1.2f);
            pin2.setPosition({ bx + 19.5f, by + 7.5f });
            pin2.setFillColor(sf::Color(50, 120, 220));
            w.draw(pin2);
        };

        // Деревья и заборы сзади игрока (выше по Y)
        world.drawFencesBehind(window, player);
        world.drawTreesBehind(window, player);

        // 1. Сундуки, доска и мебель сзади игрока (выше по Y)
        if (320.f + 16.f <= ppos.y + 18.f)
        {
            drawNoticeBoard(window);
        }
        for (const auto& chest : chests)
        {
            if (!chest.isInside && chest.position.y + 16.f <= ppos.y + 18.f)
            {
                if (chest.type == "shipping_bin")
                {
                    sf::RectangleShape binBase({ 32.f, 22.f });
                    binBase.setPosition({ chest.position.x, chest.position.y + 10.f });
                    binBase.setFillColor(sf::Color(135, 80, 42));
                    binBase.setOutlineColor(sf::Color(65, 38, 18));
                    binBase.setOutlineThickness(1.5f);
                    window.draw(binBase);

                    sf::RectangleShape plank({ 32.f, 2.f });
                    plank.setPosition({ chest.position.x, chest.position.y + 20.f });
                    plank.setFillColor(sf::Color(95, 55, 25));
                    window.draw(plank);

                    sf::RectangleShape binLid({ 34.f, 10.f });
                    binLid.setPosition({ chest.position.x - 1.f, chest.position.y + 2.f });
                    binLid.setFillColor(sf::Color(165, 105, 55));
                    binLid.setOutlineColor(sf::Color(80, 45, 20));
                    binLid.setOutlineThickness(1.5f);
                    window.draw(binLid);

                    sf::RectangleShape bandL({ 4.f, 29.f });
                    bandL.setPosition({ chest.position.x + 4.f, chest.position.y + 3.f });
                    bandL.setFillColor(sf::Color(215, 175, 75));
                    bandL.setOutlineColor(sf::Color(130, 95, 30));
                    bandL.setOutlineThickness(1.f);
                    window.draw(bandL);

                    sf::RectangleShape bandR({ 4.f, 29.f });
                    bandR.setPosition({ chest.position.x + 24.f, chest.position.y + 3.f });
                    bandR.setFillColor(sf::Color(215, 175, 75));
                    bandR.setOutlineColor(sf::Color(130, 95, 30));
                    bandR.setOutlineThickness(1.f);
                    window.draw(bandR);

                    sf::CircleShape badge(6.f);
                    badge.setPosition({ chest.position.x + 10.f, chest.position.y - 12.f });
                    badge.setFillColor(sf::Color(255, 215, 30));
                    badge.setOutlineColor(sf::Color(180, 130, 15));
                    badge.setOutlineThickness(1.5f);
                    window.draw(badge);

                    sf::Text gTxt(ui.font);
                    gTxt.setString("G");
                    gTxt.setCharacterSize(10);
                    gTxt.setFillColor(sf::Color(90, 50, 0));
                    gTxt.setPosition({ chest.position.x + 13.5f, chest.position.y - 14.f });
                    window.draw(gTxt);
                }
                else if (chestSprite)
                {
                    chestSprite->setPosition(chest.position);
                    window.draw(*chestSprite);
                }
            }
        }
        for (const auto& f : furniture)
        {
            if (!f.isInside && f.getSortY() <= ppos.y + 18.f)
            {
                drawFurniturePiece(window, f);
            }
        }

        // Физика и глубина (Y-sorting) дома и игрока
        if (player.shape.getPosition().y + Player::SIZE < house.exteriorPos.y - 40.f)
        {
            if (player.dirY < 0) ui.drawHeldItem(window, player, inv.getSlot(activeSlot));
            player.draw(window);
            if (player.dirY >= 0) ui.drawHeldItem(window, player, inv.getSlot(activeSlot));
            house.drawExterior(window);
        }
        else
        {
            house.drawExterior(window);
            if (player.dirY < 0) ui.drawHeldItem(window, player, inv.getSlot(activeSlot));
            player.draw(window);
            if (player.dirY >= 0) ui.drawHeldItem(window, player, inv.getSlot(activeSlot));
        }

        // 2. Сундуки и мебель спереди игрока (ниже по Y)
        for (const auto& chest : chests)
        {
            if (!chest.isInside && chest.position.y + 16.f > ppos.y + 18.f)
            {
                if (chest.type == "shipping_bin")
                {
                    sf::RectangleShape binBase({ 32.f, 22.f });
                    binBase.setPosition({ chest.position.x, chest.position.y + 10.f });
                    binBase.setFillColor(sf::Color(135, 80, 42));
                    binBase.setOutlineColor(sf::Color(65, 38, 18));
                    binBase.setOutlineThickness(1.5f);
                    window.draw(binBase);

                    sf::RectangleShape plank({ 32.f, 2.f });
                    plank.setPosition({ chest.position.x, chest.position.y + 20.f });
                    plank.setFillColor(sf::Color(95, 55, 25));
                    window.draw(plank);

                    sf::RectangleShape binLid({ 34.f, 10.f });
                    binLid.setPosition({ chest.position.x - 1.f, chest.position.y + 2.f });
                    binLid.setFillColor(sf::Color(165, 105, 55));
                    binLid.setOutlineColor(sf::Color(80, 45, 20));
                    binLid.setOutlineThickness(1.5f);
                    window.draw(binLid);

                    sf::RectangleShape bandL({ 4.f, 29.f });
                    bandL.setPosition({ chest.position.x + 4.f, chest.position.y + 3.f });
                    bandL.setFillColor(sf::Color(215, 175, 75));
                    bandL.setOutlineColor(sf::Color(130, 95, 30));
                    bandL.setOutlineThickness(1.f);
                    window.draw(bandL);

                    sf::RectangleShape bandR({ 4.f, 29.f });
                    bandR.setPosition({ chest.position.x + 24.f, chest.position.y + 3.f });
                    bandR.setFillColor(sf::Color(215, 175, 75));
                    bandR.setOutlineColor(sf::Color(130, 95, 30));
                    bandR.setOutlineThickness(1.f);
                    window.draw(bandR);

                    sf::CircleShape badge(6.f);
                    badge.setPosition({ chest.position.x + 10.f, chest.position.y - 12.f });
                    badge.setFillColor(sf::Color(255, 215, 30));
                    badge.setOutlineColor(sf::Color(180, 130, 15));
                    badge.setOutlineThickness(1.5f);
                    window.draw(badge);

                    sf::Text gTxt(ui.font);
                    gTxt.setString("G");
                    gTxt.setCharacterSize(10);
                    gTxt.setFillColor(sf::Color(90, 50, 0));
                    gTxt.setPosition({ chest.position.x + 13.5f, chest.position.y - 14.f });
                    window.draw(gTxt);
                }
                else if (chestSprite)
                {
                    chestSprite->setPosition(chest.position);
                    window.draw(*chestSprite);
                }
            }
        }
        for (const auto& f : furniture)
        {
            if (!f.isInside && f.getSortY() > ppos.y + 18.f)
            {
                drawFurniturePiece(window, f);
            }
        }
        if (320.f + 16.f > ppos.y + 18.f)
        {
            drawNoticeBoard(window);
        }

        // Деревья и заборы спереди игрока (ниже по Y)
        world.drawFencesInFront(window, player);
        world.drawTreesInFront(window, player);

        // Предметы на земле
        for (const auto& drop : droppedItems)
        {
            ui.drawDroppedItem(window, drop);
        }

        // Маркер целевого тайла
        sf::Vector2i targetCoords = player.getTargetTileCoords();
        int targetX = targetCoords.x;
        int targetY = targetCoords.y;
        if (targetX >= 0 && targetX < World::WIDTH && targetY >= 0 && targetY < World::HEIGHT)
        {
            targetMarker.setPosition({ targetX * World::TILE_SIZE, targetY * World::TILE_SIZE });
            window.draw(targetMarker);
        }
    }

    // Сетка и зона установки предметов при удержании мебели в руках
    bool anyModalOpen = isInventoryOpen || (nearbyChest != nullptr && nearbyChest->isOpen) ||
                        alchemy.isCauldronOpen || alchemy.isTableOpen || isOrdersBoardOpen ||
                        mapUI.isFullMapOpen;
    if (!anyModalOpen)
    {
        drawPlacementGrid(window);
    }

    // 2. Ночное освещение (широкий комфортный свет, привязанный только к игроку)
    std::vector<std::pair<sf::Vector2f, float>> lights;
    lights.push_back({ { ppos.x + Player::SIZE / 2.f, ppos.y + Player::SIZE / 2.f }, 215.f });
    sf::Vector2f viewTopLeft = camera.worldView.getCenter() - camera.worldView.getSize() / 2.f;
    timeSystem.drawNightOverlay(window, lights, viewTopLeft, camera.worldView.getSize());

    // Всплывающий текст в игровом мире
    ui.drawFloatingTexts(window, floatingTexts);

    // ============================================
    // ФАЗА 2: ИНТЕРФЕЙС И ПОГОДА (фиксированный UI слой 960x800)
    // ============================================
    window.setView(camera.uiView);

    // Погода (дождь на открытом воздухе поверх экрана)
    weather.draw(window, timeSystem.isRaining, house.isInside, VIRTUAL_WIDTH, VIRTUAL_HEIGHT);

    // 4. Экран затемнения (сон / переход)
    timeSystem.drawFade(window);

    // 5. HUD: день, часы (красные в полночь), золото
    ui.drawHUD(window, timeSystem.currentDay, timeSystem.getTimeString(), timeSystem.isCurfew(), timeSystem.getHour(), player.gold);

    // 6. Шкала выносливости (энергия)
    ui.drawEnergyBar(window, player.energy, player.maxEnergy);

    ui.setWaterDisplay(player.waterLevel, Player::MAX_WATER);

    // 7. Хотбар и мини-карта (радар)
    bool chestOpen = (nearbyChest != nullptr && nearbyChest->isOpen);
    if (!isInventoryOpen && !chestOpen && !alchemy.isCauldronOpen && !alchemy.isTableOpen && !isOrdersBoardOpen && !mapUI.isFullMapOpen)
    {
        ui.drawHotbar(window, inv, activeSlot, itemDB);
        mapUI.drawMinimap(window, ui.font, player, house, getMouseVirtualCoords());
    }

    // 8. Окно инвентаря
    ui.drawInventory(window, inv, activeSlot, isInventoryOpen || chestOpen, isDragging, chestOpen, itemDB, static_cast<int>(currentTab), journalCategory, &alchemy, &quests.dailyQuests, &skills, selectedInvSlot, timeSystem.currentDay, journalPage);

    // 9. Интерактивный котел
    if (alchemy.isCauldronOpen)
    {
        ui.drawInteractiveCauldron(window, inv, alchemy, itemDB);
    }

    // 10. Стол алхимика (Ступка и пестик)
    if (alchemy.isTableOpen)
    {
        ui.drawMortarStation(window, inv, alchemy, itemDB);
    }

    // 11. Окно сундука
    if (chestOpen)
    {
        std::string cTitle = (nearbyChest->type == "shipping_bin") ? "Ящик сбыта товаров (продажа во время сна)" : "Сундук";
        ui.drawChest(window, nearbyChest->inventory, nearbyChest->slotCount, true, itemDB, cTitle, selectedChestSlot);
    }

    // 12. Доска объявлений и лавка припасов
    if (isOrdersBoardOpen)
    {
        ui.drawOrdersBoardModal(window, ordersBoardTab, dailyQuests, shopCatalog, inv, player.gold, itemDB, getMouseVirtualCoords());
    }

    // 12.5. Большая карта фермы [M]
    if (mapUI.isFullMapOpen)
    {
        mapUI.drawFullMap(window, ui.font, world, player, house, chests, furniture, getMouseVirtualCoords());
    }

    // 12. Перетаскиваемый предмет (только при открытом сундуке или вкладке Рюкзак)
    if (isDragging && (chestOpen || (isInventoryOpen && currentTab == InventoryTab::Backpack)))
    {
        sf::Vector2i mousePixel = getMouseVirtualPixel();
        ui.drawItemIcon(window,
            static_cast<float>(mousePixel.x) - UI::SLOT_SIZE / 2.f,
            static_cast<float>(mousePixel.y) - UI::SLOT_SIZE / 2.f,
            draggedItem);
    }

    // 13. Тексты и подсказки над хотбаром
    bool showPrompt = !playerPrompt.empty() && !anyModalOpen && gameState == GameState::Playing;
    if (showPrompt)
    {
        ui.drawInteractionPrompt(window, playerPrompt);
    }
    if (activeNotificationTimer > 0.f && !activeItemNotification.empty())
    {
        ui.drawActiveItemNotification(window, activeItemNotification, activeNotificationTimer, showPrompt);
    }

    // 14. Тултип предмета под курсором
    if (!ui.hoveredItemName.empty())
    {
        ui.drawTooltip(window, getMouseVirtualPixel(), ui.hoveredItemName);
        ui.hoveredItemName = "";
    }

    // 15. Подробная карточка предмета при зажатии ПКМ
    if (!inspectedItemId.empty())
    {
        const ItemData* d = itemDB.find(inspectedItemId);
        if (d)
        {
            ui.drawDetailedItemCard(window, getMouseVirtualPixel(), *d, inspectedItemQuality);
        }
    }

    // 16. Меню паузы поверх игры
    if (gameState == GameState::PauseMenu)
    {
        ui.drawPauseMenu(window, hoveredPauseButton, currentModal, settings, cachedSaveSlots, isSaveMode, pendingDeleteSlot);
    }

    // 17. Плавное затемнение экрана (Fade transition)
    if (fadeAlpha > 0.5f)
    {
        sf::RectangleShape fadeRect({ VIRTUAL_WIDTH, VIRTUAL_HEIGHT });
        fadeRect.setFillColor(sf::Color(0, 0, 0, static_cast<std::uint8_t>(std::clamp(fadeAlpha, 0.f, 255.f))));
        window.draw(fadeRect);
    }

    window.display();
}

// ============================================
// TRANSFER TO CHEST
// ============================================
void Game::transferToChest(Inventory& srcInv, int srcSlot, Chest& chest, const ItemDatabase& itemDB)
{
    StorageSystem::transferToChest(srcInv, srcSlot, chest, itemDB, floatingTexts, player.shape.getPosition());
}

// ============================================
// БЫСТРЫЙ ПЕРЕНОС (SHIFT + КЛИК ИЗ СУНДУКА В ИНВЕНТАРЬ)
// ============================================
void Game::transferToPlayer(Chest& chest, int chestSlot, Inventory& playerInv, const ItemDatabase& itemDB)
{
    StorageSystem::transferToPlayer(chest, chestSlot, playerInv, itemDB);
}
