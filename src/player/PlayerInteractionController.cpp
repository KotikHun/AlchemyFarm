#include "player/PlayerInteractionController.hpp"
#include "items/ItemIds.hpp"
#include "world/DayNightCycle.hpp"
#include <algorithm>
#include <cmath>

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
    bool hasTool = (activeItem.id == ItemId::Axe || activeItem.id == ItemId::Pickaxe);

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
        if (f.id == ItemId::Bed)
        {
            DayNightCycle::sleepInBed(true, isTransitioningSleep, isTransitioningWake, fadeTarget, sleepReport, sound);
            return true;
        }
        if (f.id == ItemId::Cauldron)
        {
            alchemy.isCauldronOpen = !alchemy.isCauldronOpen;
            sound.playClick();
            return true;
        }
        if (f.id == ItemId::AlchemistTable)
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
            player.playAction(activeItem.id == ItemId::Axe ? PlayerAction::Axe : PlayerAction::Pickaxe);
            return true;
        }
    }

    // 5. Установка мебели из рук перед собой
    if (itemDB.isFurniture(activeItem.id))
    {
        if (placement.tryPlaceFurniture(activeItem.id, house, world, player, inv, chests, furniture, floatingTexts, itemDB))
        {
            return true;
        }
    }

    // 6. Набор воды во флакон
    if (activeItem.id == ItemId::EmptyFlask)
    {
        sf::Vector2i tt = player.getTargetTileCoords();
        int pcx = tt.x;
        int pcy = tt.y;
        if (pcx >= 0 && pcx < World::WIDTH && pcy >= 0 && pcy < World::HEIGHT)
        {
            if (world.map[pcy][pcx].type == TileType::Water)
            {
                inv.removeItem(ItemId::EmptyFlask, 1);
                inv.addItem(ItemId::WaterFlask, 1, itemDB.getMaxStack(ItemId::WaterFlask));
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
    if (activeItem.id == ItemId::WateringCan && !house.isInside)
    {
        sf::Vector2i tt = player.getTargetTileCoords();
        if (tt.x >= 0 && tt.x < World::WIDTH && tt.y >= 0 && tt.y < World::HEIGHT)
        {
            const Tile& targetTile = world.map[tt.y][tt.x];
            if (targetTile.type == TileType::Water) // Пруд с водой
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
            if (targetTile.type == TileType::Farmland && !targetTile.watered && player.waterLevel <= 0)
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
    if (activeItem.id == ItemId::Hoe) {
        player.playAction(PlayerAction::Hoe);
        if (!rollSaveEnergy(herbSave)) player.useEnergy(2.f);
        sound.playHoe();
        acted = true;
    }
    else if (activeItem.id == ItemId::WateringCan) {
        player.playAction(PlayerAction::Water);
        if (!rollSaveEnergy(herbSave)) player.useEnergy(1.f);
        sound.playWater();
        acted = true;
    }
    else if (activeItem.id == ItemId::Axe) {
        player.playAction(PlayerAction::Axe);
        if (!rollSaveEnergy(forSave)) player.useEnergy(2.f);
        sound.playAxe();
        acted = true;
    }
    else if (activeItem.id == ItemId::Pickaxe) {
        player.playAction(PlayerAction::Pickaxe);
        if (!rollSaveEnergy(forSave)) player.useEnergy(2.f);
        sound.playPickaxe();
        acted = true;
    }

    // Взаимодействие с миром (грядки, сорняки, деревья)
    if (!house.isInside)
    {
        InteractionFeedback feedback;
        world.interact(player, activeItem.id, inv, droppedItems, isRaining, skills, &feedback);
        for (auto s : feedback.sounds)
        {
            if (s == GameSoundEvent::Rustle) sound.playRustle();
            else if (s == GameSoundEvent::LevelUp) sound.playLevelUp();
            else if (s == GameSoundEvent::Pop) sound.playPop();
        }
        for (const auto& t : feedback.texts)
        {
            FloatingText ft;
            ft.text = t.text;
            ft.position = t.position;
            ft.timer = t.duration;
            ft.maxTime = t.duration;
            ft.color = t.color;
            floatingTexts.push_back(ft);
        }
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

    const ItemData* data = itemDB.find(itm.id);
    if (!data) return false;

    sf::Vector2f ppos = player.shape.getPosition();

    // 1. Расходники и зелья (данные из data/items.json -> consumable)
    if (data->consumable.isConsumable)
    {
        const auto& c = data->consumable;
        const float qMult = getPotionQualityMultiplier(itm.quality);
        const std::string qTag = getQualityTag(itm.quality);

        inv.removeFromSlot(activeSlot, 1);
        if (c.returnsEmptyFlask)
        {
            inv.addItem(ItemId::EmptyFlask, 1, itemDB.getMaxStack(ItemId::EmptyFlask));
            if (skills) skills->stats.potionsUsed++;
        }

        int healed = static_cast<int>(std::round(c.energy * qMult));
        if (healed > 0) player.restoreEnergy(static_cast<float>(healed));
        if (c.protectSleep) player.chamomileProtection = true;
        if (c.regenTime > 0.f)
        {
            player.regenTimer = c.regenTime * qMult;
            player.regenRate = c.regenRate;
        }
        if (c.speedTime > 0.f)
        {
            player.speedBuffTimer = c.speedTime * qMult;
            player.speedBuffMult = c.speedMult;
        }

        if (c.growthRadius > 0)
        {
            int radius = (itm.quality == ItemQuality::Gold) ? (c.growthRadius + 1) : c.growthRadius;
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
        }

        std::string msg;
        if (!c.customMessage.empty())
        {
            msg = data->name + qTag + ": " + c.customMessage;
        }
        else if (!c.returnsEmptyFlask && healed > 0 && !c.protectSleep && c.regenTime <= 0.f && c.speedTime <= 0.f)
        {
            msg = "+" + std::to_string(healed) + " Энергии" + qTag;
        }
        else
        {
            msg = data->name + qTag + ":";
            if (healed > 0) msg += " +" + std::to_string(healed) + " Энергии";
            if (c.speedTime > 0.f)
            {
                int pct = static_cast<int>(std::round((c.speedMult - 1.f) * 100.f));
                msg += " +" + std::to_string(pct) + "% Скорости (" +
                       std::to_string(static_cast<int>(std::round(c.speedTime * qMult))) + "с)";
            }
            if (c.regenTime > 0.f) msg += ", Регенерация";
            if (c.protectSleep) msg += ", Защита сна";
        }

        FloatingText ft;
        ft.text = msg;
        ft.position = ppos;
        ft.color = sf::Color(
            static_cast<std::uint8_t>(c.floatingColor[0]),
            static_cast<std::uint8_t>(c.floatingColor[1]),
            static_cast<std::uint8_t>(c.floatingColor[2])
        );
        ft.timer = c.floatingDuration;
        floatingTexts.push_back(ft);
        return true;
    }

    // 2. Размещение мебели из рук по ПКМ
    if (data->furniture.isFurniture)
    {
        return placement.tryPlaceFurniture(itm.id, house, world, player, inv, chests, furniture, floatingTexts, itemDB);
    }

    return false;
}
