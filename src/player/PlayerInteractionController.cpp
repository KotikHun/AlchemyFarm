#include "player/PlayerInteractionController.hpp"
#include "world/DayNightCycle.hpp"
#include <algorithm>

bool PlayerInteractionController::handleUseAction(Player& player,
                                                 Inventory& inv,
                                                 int activeSlot,
                                                 World& world,
                                                 House& house,
                                                 std::vector<Chest>& chests,
                                                 std::vector<Furniture>& furniture,
                                                 Chest* nearbyChest,
                                                 int nearbyFurnitureIdx,
                                                 AlchemySystem& alchemy,
                                                 PlacementSystem& placement,
                                                 SoundManager& sound,
                                                 const ItemDatabase& itemDB,
                                                 std::vector<FloatingText>& floatingTexts,
                                                 std::vector<DroppedItem>& droppedItems,
                                                 bool& isTransitioningSleep,
                                                 bool isTransitioningWake,
                                                 float& fadeTarget,
                                                 SleepReport& sleepReport,
                                                 bool isRaining,
                                                 SkillSystem* skills)
{
    sf::Vector2f ppos = player.shape.getPosition();
    const Item& activeItem = inv.getSlot(activeSlot);
    bool hasTool = (activeItem.id == "axe" || activeItem.id == "pickaxe");

    // 1. Двери (вход и выход из дома по направлению взгляда)
    if (house.isInside && house.isNearExitDoor(ppos) && player.dirY > 0)
    {
        house.exit(player);
        sound.playDoor();
        return true;
    }
    if (!house.isInside && house.isNearExteriorDoor(ppos) && player.dirY < 0)
    {
        house.enter(player);
        sound.playDoor();
        return true;
    }

    // 2. Сундук (клавиша взаимодействия [E] открывает/закрывает сундук)
    if (nearbyChest != nullptr)
    {
        nearbyChest->isOpen = !nearbyChest->isOpen;
        sound.playClick();
        return true;
    }

    // 3. Функциональная мебель (кровать, котел, стол)
    if (nearbyFurnitureIdx >= 0 && nearbyFurnitureIdx < static_cast<int>(furniture.size()))
    {
        auto& f = furniture[nearbyFurnitureIdx];
        if (f.id == "bed")
        {
            DayNightCycle::sleepInBed(true, isTransitioningSleep, isTransitioningWake, fadeTarget, sleepReport, sound);
            return true;
        }
        if (f.id == "cauldron")
        {
            alchemy.isCauldronOpen = !alchemy.isCauldronOpen;
            sound.playClick();
            return true;
        }
        if (f.id == "alchemist_table")
        {
            alchemy.isTableOpen = !alchemy.isTableOpen;
            sound.playClick();
            return true;
        }
    }

    // 4. Если в руках топор или кирка: попытка демонтажа мебели (3 быстрых удара)
    if (hasTool)
    {
        if (placement.tryPickupFurniture(house, player, inv, chests, furniture, floatingTexts, itemDB, nearbyChest, nearbyFurnitureIdx, &droppedItems))
        {
            player.playAction(activeItem.id == "axe" ? PlayerAction::Axe : PlayerAction::Pickaxe);
            return true;
        }
    }

    // 5. Установка мебели из рук перед собой (сундук, кровать, котел, стол, ковер)
    if (activeItem.id == "chest" || activeItem.id == "bed" || activeItem.id == "alchemist_table" ||
        activeItem.id == "cauldron" || activeItem.id == "carpet")
    {
        if (placement.tryPlaceFurniture(activeItem.id, house, world, player, inv, chests, furniture, floatingTexts, itemDB))
        {
            return true;
        }
    }

    // 6. Набор воды во флакон
    if (activeItem.id == "empty_flask")
    {
        sf::Vector2i tt = player.getTargetTileCoords();
        int pcx = tt.x;
        int pcy = tt.y;
        if (pcx >= 0 && pcx < World::WIDTH && pcy >= 0 && pcy < World::HEIGHT)
        {
            if (world.map[pcy][pcx].type == 2) // Вода
            {
                inv.removeItem("empty_flask", 1);
                inv.addItem("water_flask", 1, 99);
                sound.playWater();
                FloatingText ft;
                ft.text = "+1 Флакон с чистой водой";
                ft.position = { ppos.x - 20.f, ppos.y - 25.f };
                ft.color = sf::Color(140, 220, 255);
                ft.timer = 1.4f;
                floatingTexts.push_back(ft);
                return true;
            }
        }
    }

    // 6.5. Лейка: пополнение у пруда или проверка на пустую лейку
    if (activeItem.id == "watering_can" && !house.isInside)
    {
        sf::Vector2i tt = player.getTargetTileCoords();
        if (tt.x >= 0 && tt.x < World::WIDTH && tt.y >= 0 && tt.y < World::HEIGHT)
        {
            const Tile& targetTile = world.map[tt.y][tt.x];
            if (targetTile.type == 2) // Пруд с водой
            {
                player.playAction(PlayerAction::Water);
                sound.playWater();
                FloatingText ft;
                if (player.waterLevel < Player::MAX_WATER)
                {
                    player.waterLevel = Player::MAX_WATER;
                    ft.text = "Лейка наполнена (" + std::to_string(player.waterLevel) + "/" + std::to_string(Player::MAX_WATER) + ")!";
                    ft.color = sf::Color(125, 220, 255);
                }
                else
                {
                    ft.text = "Лейка уже полная (" + std::to_string(Player::MAX_WATER) + "/" + std::to_string(Player::MAX_WATER) + ")";
                    ft.color = sf::Color(180, 225, 245);
                }
                ft.position = { ppos.x - 45.f, ppos.y - 26.f };
                ft.timer = 1.6f;
                floatingTexts.push_back(ft);
                return true;
            }
            if (targetTile.type == 1 && !targetTile.watered && player.waterLevel <= 0)
            {
                sound.playPop();
                FloatingText ft;
                ft.text = "Лейка пуста! Наберите воду у пруда.";
                ft.position = { ppos.x - 65.f, ppos.y - 26.f };
                ft.color = sf::Color(135, 210, 255);
                ft.timer = 1.8f;
                floatingTexts.push_back(ft);
                return true;
            }
        }
    }

    // 7. Анимация действий инструментами (с учетом шанса экономии энергии от навыков)
    auto rollSaveEnergy = [&](float chance) -> bool {
        if (chance <= 0.f) return false;
        return (static_cast<float>(std::rand() % 1000) / 1000.f) < chance;
    };
    float herbSave = skills ? skills->getHerbalismEnergySaveChance() : 0.f;
    float forSave  = skills ? skills->getForagingEnergySaveChance() : 0.f;

    bool acted = false;
    if (activeItem.id == "hoe") {
        player.playAction(PlayerAction::Hoe);
        if (!rollSaveEnergy(herbSave)) player.useEnergy(2.f);
        sound.playHoe();
        acted = true;
    }
    else if (activeItem.id == "watering_can") {
        player.playAction(PlayerAction::Water);
        if (!rollSaveEnergy(herbSave)) player.useEnergy(1.f);
        sound.playWater();
        acted = true;
    }
    else if (activeItem.id == "axe") {
        player.playAction(PlayerAction::Axe);
        if (!rollSaveEnergy(forSave)) player.useEnergy(2.f);
        sound.playAxe();
        acted = true;
    }
    else if (activeItem.id == "pickaxe") {
        player.playAction(PlayerAction::Pickaxe);
        if (!rollSaveEnergy(forSave)) player.useEnergy(2.f);
        sound.playPickaxe();
        acted = true;
    }

    // Взаимодействие с миром (грядки, сорняки, деревья)
    if (!house.isInside)
    {
        world.interact(player, activeItem.id, inv, droppedItems, isRaining, &sound, skills, &floatingTexts);
        acted = true;
    }
    return acted;
}

bool PlayerInteractionController::handleDropItem(Player& player,
                                                 Inventory& inv,
                                                 int activeSlot,
                                                 std::vector<DroppedItem>& droppedItems)
{
    const Item& itm = inv.getSlot(activeSlot);
    if (!itm.isEmpty())
    {
        DroppedItem drop;
        drop.item = Item{ itm.id, 1, itm.quality };
        drop.position = {
            player.shape.getPosition().x + player.dirX * 24.f,
            player.shape.getPosition().y + player.dirY * 24.f
        };
        droppedItems.push_back(drop);
        inv.removeFromSlot(activeSlot, 1);
        return true;
    }
    return false;
}

bool PlayerInteractionController::handleConsumeOrUseItem(Player& player,
                                                         Inventory& inv,
                                                         int activeSlot,
                                                         World& world,
                                                         House& house,
                                                         std::vector<Chest>& chests,
                                                         std::vector<Furniture>& furniture,
                                                         PlacementSystem& placement,
                                                         const ItemDatabase& itemDB,
                                                         std::vector<FloatingText>& floatingTexts,
                                                         SkillSystem* skills)
{
    const Item& itm = inv.getSlot(activeSlot);
    if (itm.isEmpty()) return false;

    sf::Vector2f ppos = player.shape.getPosition();
    const float qMult = getPotionQualityMultiplier(itm.quality);
    const std::string qTag = getQualityTag(itm.quality);

    struct PotionSpec {
        const char* id;
        float energy;
        bool protectSleep;
        float regenTime;
        float regenRate;
        float speedTime;
        const char* name;
        sf::Color color;
        float ftTime;
    };

    static const PotionSpec potions[] = {
        { "chamomile_decoction",  20.f, true,   0.f, 0.f,  0.f, "Ромашковый отвар",    sf::Color(160, 255, 170), 2.0f },
        { "chamomile_tea",        45.f, true,  30.f, 1.0f, 0.f, "Ромашковый чай",      sf::Color(160, 255, 170), 2.0f },
        { "chamomile_tincture",   75.f, true,  30.f, 3.0f, 0.f, "Настойка ромашки",    sf::Color(140, 255, 180), 2.2f },
        { "berry_juice",          35.f, false,  0.f, 0.f,  0.f, "Ягодный морс",        sf::Color(255, 150, 190), 1.6f },
        { "berry_decoction",      70.f, false,  0.f, 0.f,  0.f, "Спелый взвар",        sf::Color(255, 130, 180), 1.8f },
        { "berry_elixir",        110.f, false,  0.f, 0.f,  0.f, "Ягодный эликсир",     sf::Color(255, 100, 170), 2.0f },
        { "forest_infusion",      40.f, true,   0.f, 0.f,  0.f, "Лесной сбор",         sf::Color(200, 160, 255), 1.8f },
        { "tonic_infusion",       80.f, true,  30.f, 2.0f, 0.f, "Тонизирующий настой", sf::Color(210, 150, 255), 2.0f },
        { "grand_nectar",        120.f, true,  30.f, 3.0f, 60.f,"Великий нектар",      sf::Color(225, 170, 255), 2.5f },
        { "energy_potion",        50.f, false,  0.f, 0.f,  0.f, "Энергетик",           sf::Color(120, 255, 140), 1.5f },
        { "speed_potion",          0.f, false,  0.f, 0.f, 30.f, "Зелье скорости",      sf::Color(255, 230,  90), 1.5f }
    };

    for (const auto& p : potions)
    {
        if (itm.id == p.id)
        {
            inv.removeFromSlot(activeSlot, 1);
            inv.addItem("empty_flask", 1, 99);
            if (skills) skills->stats.potionsUsed++;

            int healed = static_cast<int>(std::round(p.energy * qMult));
            if (healed > 0) player.restoreEnergy(static_cast<float>(healed));
            if (p.protectSleep) player.chamomileProtection = true;
            if (p.regenTime > 0.f)
            {
                player.regenTimer = p.regenTime * qMult;
                player.regenRate = p.regenRate;
            }
            if (p.speedTime > 0.f)
            {
                player.speedBuffTimer = p.speedTime * qMult;
            }

            std::string msg = std::string(p.name) + qTag + ":";
            if (healed > 0) msg += " +" + std::to_string(healed) + " Энергии";
            if (p.speedTime > 0.f) msg += " +40% Скорости (" + std::to_string(static_cast<int>(std::round(p.speedTime * qMult))) + "с)";
            if (p.regenTime > 0.f) msg += ", Регенерация";
            if (p.protectSleep) msg += ", Защита сна";

            FloatingText ft;
            ft.text = msg;
            ft.position = ppos;
            ft.color = p.color;
            ft.timer = p.ftTime;
            floatingTexts.push_back(ft);
            return true;
        }
    }

    if (itm.id == "growth_potion")
    {
        inv.removeFromSlot(activeSlot, 1);
        inv.addItem("empty_flask", 1, 99);
        if (skills) skills->stats.potionsUsed++;

        // Качественное зелье роста охватывает больший радиус грядок (2 -> 3 при золотом)
        int radius = (itm.quality == ItemQuality::Gold) ? 3 : 2;
        sf::Vector2i tc = player.getTileCoords();
        for (int dy = -radius; dy <= radius; dy++)
        {
            for (int dx = -radius; dx <= radius; dx++)
            {
                int tx = tc.x + dx;
                int ty = tc.y + dy;
                if (tx >= 0 && tx < World::WIDTH && ty >= 0 && ty < World::HEIGHT)
                {
                    if (world.map[ty][tx].plantStage > 0 && world.map[ty][tx].plantStage < 4)
                    {
                        world.map[ty][tx].plantStage = 4; // Мгновенный урожай
                    }
                }
            }
        }

        FloatingText ft;
        ft.text = "Эликсир роста" + qTag + ": Посевы созрели!";
        ft.position = ppos;
        ft.color = sf::Color(230, 160, 255);
        ft.timer = 1.8f;
        floatingTexts.push_back(ft);
        return true;
    }
    else if (itm.id == "berry")
    {
        inv.removeFromSlot(activeSlot, 1);
        int heal = static_cast<int>(std::round(15.f * qMult));
        player.restoreEnergy(static_cast<float>(heal));

        FloatingText ft;
        ft.text = "+" + std::to_string(heal) + " Энергии" + qTag;
        ft.position = ppos;
        ft.color = sf::Color(255, 180, 200);
        ft.timer = 1.2f;
        floatingTexts.push_back(ft);
        return true;
    }
    else if (itm.id == "chest" || itm.id == "bed" || itm.id == "alchemist_table" ||
             itm.id == "cauldron" || itm.id == "carpet")
    {
        return placement.tryPlaceFurniture(itm.id, house, world, player, inv, chests, furniture, floatingTexts, itemDB);
    }

    return false;
}
