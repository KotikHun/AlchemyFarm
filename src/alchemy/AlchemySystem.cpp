#include "alchemy/AlchemySystem.hpp"
#include "items/ItemIds.hpp"
#include <nlohmann/json.hpp>
#include <fstream>
#include <iostream>

AlchemySystem::AlchemySystem()
{
    loadRecipesFromFile("data/recipes.json");
}

bool AlchemySystem::loadRecipesFromFile(const std::string& path)
{
    std::ifstream file(path);
    if (!file.is_open())
    {
        std::cerr << "AlchemySystem: cannot open " << path << std::endl;
        return false;
    }

    nlohmann::json j;
    try
    {
        file >> j;
    }
    catch (const std::exception& e)
    {
        std::cerr << "AlchemySystem: JSON parse error: " << e.what() << std::endl;
        return false;
    }

    recipes.clear();
    if (j.contains("cauldronRecipes") && j["cauldronRecipes"].is_array())
    {
        for (const auto& rj : j["cauldronRecipes"])
        {
            PotionRecipe r;
            r.resultId = rj.value("resultId", "");
            r.name = rj.value("name", "");
            r.baseId = rj.value("baseId", std::string(ItemId::WaterFlask));
            r.description = rj.value("description", "");
            r.effectText = rj.value("effectText", "");
            r.formulaText = rj.value("formulaText", "");
            r.discovered = rj.value("discovered", false);

            if (rj.contains("ingredients") && rj["ingredients"].is_object())
            {
                for (auto it = rj["ingredients"].begin(); it != rj["ingredients"].end(); ++it)
                {
                    int qty = it.value().get<int>();
                    if (qty > 0)
                    {
                        r.requiredIngredients[it.key()] = qty;
                    }
                }
            }

            if (!r.resultId.empty() && !r.requiredIngredients.empty())
            {
                recipes.push_back(std::move(r));
            }
        }
    }

    grindingRecipes.clear();
    if (j.contains("grindingRecipes") && j["grindingRecipes"].is_array())
    {
        for (const auto& gj : j["grindingRecipes"])
        {
            std::string inputId = gj.value("inputId", "");
            std::string outputId = gj.value("outputId", "");
            if (!inputId.empty() && !outputId.empty())
            {
                grindingRecipes[inputId] = outputId;
            }
        }
    }

    return true;
}

const PotionRecipe* AlchemySystem::findMatchingRecipe() const
{
    if (cauldronBase.isEmpty()) return nullptr;

    // Считаем ингредиенты в котле
    std::map<std::string, int> counts;
    for (const auto& itm : cauldronIngredients)
    {
        if (!itm.isEmpty())
        {
            counts[itm.id] += itm.count;
        }
    }

    if (counts.empty()) return nullptr;

    // Ищем точное совпадение
    for (const auto& r : recipes)
    {
        if (r.baseId == cauldronBase.id && r.requiredIngredients == counts)
        {
            return &r;
        }
    }

    return nullptr;
}

bool AlchemySystem::tryStartBrewing(std::string& outError)
{
    if (isBrewing) return false;

    if (cauldronBase.id != ItemId::WaterFlask)
    {
        outError = "В центре котла должен быть флакон с чистой водой!";
        return false;
    }

    // Проверяем, есть ли хоть какие-то ингредиенты в ячейках
    bool hasAny = false;
    for (const auto& itm : cauldronIngredients)
    {
        if (!itm.isEmpty())
        {
            hasAny = true;
            break;
        }
    }

    if (!hasAny)
    {
        outError = "Положите ингредиенты в ячейки вокруг котла!";
        return false;
    }

    isBrewing = true;
    brewTimer = 0.f;
    return true;
}

BrewResult AlchemySystem::finishBrewing(float doubleBrewChance, float upgradeQualityChance)
{
    isBrewing = false;
    brewTimer = 0.f;

    const PotionRecipe* matched = findMatchingRecipe();

    // Вычисляем среднее качество положенных ингредиентов
    int totalIngCount = 0;
    int totalQualitySum = 0;
    for (const auto& itm : cauldronIngredients)
    {
        if (!itm.isEmpty())
        {
            totalIngCount += itm.count;
            totalQualitySum += static_cast<int>(itm.quality) * itm.count;
        }
    }

    ItemQuality baseQuality = ItemQuality::Normal;
    if (totalIngCount > 0)
    {
        float avgQ = static_cast<float>(totalQualitySum) / static_cast<float>(totalIngCount);
        if (avgQ >= 1.5f) baseQuality = ItemQuality::Gold;
        else if (avgQ >= 0.7f) baseQuality = ItemQuality::Silver;
    }

    // Очищаем ингредиенты в ячейках
    for (auto& itm : cauldronIngredients)
    {
        itm = Item{};
    }

    BrewResult res;
    if (matched != nullptr)
    {
        // Шанс повысить качество от уровня навыка Алхимии
        ItemQuality finalQuality = baseQuality;
        if (finalQuality != ItemQuality::Gold && upgradeQualityChance > 0.f)
        {
            float roll = static_cast<float>(std::rand() % 1000) / 1000.f;
            if (roll < upgradeQualityChance)
            {
                finalQuality = (finalQuality == ItemQuality::Normal) ? ItemQuality::Silver : ItemQuality::Gold;
            }
        }

        // Шанс сварить двойную порцию от уровня Алхимии
        int brewCount = 1;
        if (doubleBrewChance > 0.f)
        {
            float roll = static_cast<float>(std::rand() % 1000) / 1000.f;
            if (roll < doubleBrewChance)
            {
                brewCount = 2;
            }
        }

        // Успешная варка!
        res.success = true;
        res.resultId = matched->resultId;
        res.resultName = matched->name;
        res.resultQuality = finalQuality;
        res.resultCount = brewCount;
        res.message = "+" + std::to_string(brewCount) + " " + matched->name + getQualityTag(finalQuality) + " сварено!";
        cauldronBase = Item{ matched->resultId, brewCount, finalQuality };

        // Разблокируем рецепт (по resultId, чтобы открылись оба варианта зелья в книге)
        unlockRecipe(matched->resultId);
    }
    else
    {
        // Рецепт не совпал: вода испорчена, ингредиенты сгорели
        res.success = false;
        res.resultId = "";
        res.message = "Варка не удалась! Неизвестный рецепт (смесь сгорела).";
        cauldronBase = Item{ ItemId::EmptyFlask, 1 }; // Остался только пустой флакон
    }

    return res;
}

bool AlchemySystem::canGrind(int maxOutputStack) const
{
    if (mortarInput.isEmpty()) return false;
    std::string resId = getGrindResultId();
    if (resId.empty()) return false;

    if (!mortarOutput.isEmpty())
    {
        if (mortarOutput.id != resId || mortarOutput.quality != mortarInput.quality || mortarOutput.count >= maxOutputStack)
            return false;
    }
    return true;
}

std::string AlchemySystem::getGrindResultFor(const std::string& inputId) const
{
    auto it = grindingRecipes.find(inputId);
    if (it != grindingRecipes.end())
        return it->second;
    return "";
}

std::string AlchemySystem::getGrindResultId() const
{
    return getGrindResultFor(mortarInput.id);
}

void AlchemySystem::startGrinding(int maxOutputStack)
{
    if (!canGrind(maxOutputStack) || isGrinding) return;
    isGrinding = true;
    grindTimer = 0.f;
}

bool AlchemySystem::finishGrinding(int maxOutputStack)
{
    if (!isGrinding) return false;
    isGrinding = false;
    grindTimer = 0.f;

    std::string resId = getGrindResultId();
    if (resId.empty()) return false;

    // Защита: если выходная ячейка занята другим предметом / другим качеством или переполнена, не тратим сырьё
    if (!mortarOutput.isEmpty() &&
        (mortarOutput.id != resId || mortarOutput.quality != mortarInput.quality || mortarOutput.count >= maxOutputStack))
    {
        return false;
    }

    ItemQuality inQual = mortarInput.quality;

    // Тратим 1 входной предмет
    mortarInput.count--;
    if (mortarInput.count <= 0)
    {
        mortarInput = Item{};
    }

    // Добавляем в выход (порошок наследует качество сырья)
    if (mortarOutput.isEmpty())
    {
        mortarOutput = Item{ resId, 1, inQual };
    }
    else if (mortarOutput.id == resId && mortarOutput.quality == inQual)
    {
        mortarOutput.count++;
    }
    return true;
}

void AlchemySystem::unlockRecipe(const std::string& recipeIdentifier)
{
    for (auto& r : recipes)
    {
        if (r.name == recipeIdentifier || r.resultId == recipeIdentifier)
        {
            r.discovered = true;
        }
    }
}
