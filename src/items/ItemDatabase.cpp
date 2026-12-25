#include "items/ItemDatabase.hpp"
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>
#include <SFML/Graphics.hpp>

// ============================================
// ЗАГРУЗКА ИЗ ФАЙЛА
// ============================================
bool ItemDatabase::loadFromFile(const std::string& path)
{
    std::ifstream file(path);
    if (!file.is_open())
    {
        sf::err() << "ItemDatabase: cannot open " << path << std::endl;
        return false;
    }

    nlohmann::json j;
    try
    {
        file >> j;
    }
    catch (const std::exception& e)
    {
        sf::err() << "ItemDatabase: JSON parse error: " << e.what() << std::endl;
        return false;
    }

    // Очищаем
    items.clear();
    idToIndex.clear();

    // Загружаем предметы
    if (!j.contains("items") || !j["items"].is_array())
    {
        sf::err() << "ItemDatabase: no 'items' array in JSON" << std::endl;
        return false;
    }

    for (const auto& itemJson : j["items"])
    {
        ItemData data;
        data.id = itemJson.value("id", "");
        data.name = itemJson.value("name", "Unknown");
        data.maxStack = itemJson.value("maxStack", 1);
        data.isTool = itemJson.value("isTool", false);
        data.category = itemJson.value("category", "Предмет");
        data.description = itemJson.value("description", "");
        data.effects = itemJson.value("effects", "");
        data.sellPrice = itemJson.value("sellPrice", 0);

        if (itemJson.contains("icon") && itemJson["icon"].is_object())
        {
            const auto& ic = itemJson["icon"];
            data.icon.path = ic.value("path", "");
            data.icon.fallbackLetter = ic.value("fallbackLetter", "?");
            if (ic.contains("fallbackColor") && ic["fallbackColor"].is_array() && ic["fallbackColor"].size() >= 3)
            {
                data.icon.fallbackColor = {
                    ic["fallbackColor"][0].get<int>(),
                    ic["fallbackColor"][1].get<int>(),
                    ic["fallbackColor"][2].get<int>()
                };
            }
        }
        else
        {
            data.icon.path = "assets/sprites/icons/" + data.id + ".png";
        }

        if (itemJson.contains("consumable") && itemJson["consumable"].is_object())
        {
            const auto& cj = itemJson["consumable"];
            data.consumable.isConsumable = true;
            data.consumable.energy = cj.value("energy", 0.f);
            data.consumable.protectSleep = cj.value("protectSleep", false);
            data.consumable.regenTime = cj.value("regenTime", 0.f);
            data.consumable.regenRate = cj.value("regenRate", 0.f);
            data.consumable.speedTime = cj.value("speedTime", 0.f);
            data.consumable.speedMult = cj.value("speedMult", 1.4f);
            data.consumable.growthRadius = cj.value("growthRadius", 0);
            data.consumable.returnsEmptyFlask = cj.value("returnsEmptyFlask", false);
            data.consumable.floatingDuration = cj.value("floatingDuration", 1.6f);
            data.consumable.customMessage = cj.value("customMessage", "");
            if (cj.contains("floatingColor") && cj["floatingColor"].is_array() && cj["floatingColor"].size() >= 3)
            {
                data.consumable.floatingColor = {
                    cj["floatingColor"][0].get<int>(),
                    cj["floatingColor"][1].get<int>(),
                    cj["floatingColor"][2].get<int>()
                };
            }
        }

        if (itemJson.contains("furniture") && itemJson["furniture"].is_object())
        {
            const auto& fj = itemJson["furniture"];
            data.furniture.isFurniture = true;
            data.furniture.insideOnly = fj.value("insideOnly", false);
            data.furniture.passable = fj.value("passable", false);
            data.furniture.width = fj.value("width", 32.f);
            data.furniture.height = fj.value("height", 32.f);
            data.furniture.obsOffsetX = fj.value("obsOffsetX", 0.f);
            data.furniture.obsOffsetY = fj.value("obsOffsetY", 0.f);
            data.furniture.obsWidth = fj.value("obsWidth", data.furniture.width);
            data.furniture.obsHeight = fj.value("obsHeight", data.furniture.height);
            data.furniture.originOffsetX = fj.value("originOffsetX", 0.f);
            data.furniture.originOffsetY = fj.value("originOffsetY", 0.f);
            data.furniture.sortOffsetY = fj.value("sortOffsetY", data.furniture.height);
            data.furniture.tileWidth = fj.value("tileWidth", 1);
            data.furniture.tileHeight = fj.value("tileHeight", 1);
            data.furniture.interactPrompt = fj.value("interactPrompt", "");
        }

        if (data.id.empty())
        {
            sf::err() << "ItemDatabase: item with empty id, skipped" << std::endl;
            continue;
        }

        int index = static_cast<int>(items.size());
        idToIndex[data.id] = index;
        items.push_back(data);
    }

    std::cout << "ItemDatabase: loaded " << items.size() << " items" << std::endl;
    return true;
}

bool ItemDatabase::loadCraftingRecipes(const std::string& path)
{
    std::ifstream file(path);
    if (!file.is_open())
    {
        sf::err() << "ItemDatabase: cannot open " << path << std::endl;
        return false;
    }

    nlohmann::json j;
    try
    {
        file >> j;
    }
    catch (const std::exception& e)
    {
        sf::err() << "ItemDatabase: recipes JSON parse error: " << e.what() << std::endl;
        return false;
    }

    craftingRecipes.clear();
    if (j.contains("craftingRecipes") && j["craftingRecipes"].is_array())
    {
        for (const auto& rj : j["craftingRecipes"])
        {
            CraftingRecipe rec;
            rec.resultId = rj.value("resultId", "");
            rec.resultCount = rj.value("resultCount", 1);
            rec.displayName = rj.value("displayName", rec.resultId);
            rec.costText = rj.value("costText", "");
            rec.missingText = rj.value("missingText", "Недостаточно материалов!");
            rec.craftedMessage = rj.value("craftedMessage", "");
            if (rj.contains("messageColor") && rj["messageColor"].is_array() && rj["messageColor"].size() >= 3)
            {
                rec.messageColor = {
                    rj["messageColor"][0].get<int>(),
                    rj["messageColor"][1].get<int>(),
                    rj["messageColor"][2].get<int>()
                };
            }
            if (rj.contains("ingredients") && rj["ingredients"].is_array())
            {
                for (const auto& ij : rj["ingredients"])
                {
                    CraftingIngredient ing;
                    ing.itemId = ij.value("itemId", "");
                    ing.count = ij.value("count", 1);
                    if (!ing.itemId.empty() && ing.count > 0)
                    {
                        rec.ingredients.push_back(ing);
                    }
                }
            }
            if (!rec.resultId.empty())
            {
                craftingRecipes.push_back(rec);
            }
        }
    }

    return true;
}

// ============================================
// ПОИСК ПРЕДМЕТА ПО ID
// ============================================
const ItemData* ItemDatabase::find(const std::string& id) const
{
    auto it = idToIndex.find(id);
    if (it == idToIndex.end())
    {
        return nullptr;
    }
    return &items[it->second];
}

int ItemDatabase::getMaxStack(const std::string& id, int fallback) const
{
    const ItemData* d = find(id);
    if (d && d->maxStack > 0)
        return d->maxStack;
    return fallback;
}

bool ItemDatabase::isFurniture(const std::string& id) const
{
    const ItemData* d = find(id);
    return d != nullptr && d->furniture.isFurniture;
}
