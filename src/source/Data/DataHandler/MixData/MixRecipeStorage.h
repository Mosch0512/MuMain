#pragma once

#include "Data/GameData/ItemData/ItemDataIssue.h"
#include "Data/GameData/MixData/MixRecipe.h"

#include <filesystem>
#include <string>
#include <vector>

// Reads Data/Mix/MixRecipes.json.
namespace Data::Mix
{
// "Data/Mix/MixRecipes.json", from the game folder.
std::filesystem::path GetMixRecipesFile();

struct MixRecipesLoadResult
{
    SEASON3A::MixRecipeTable recipes;
    std::vector<Items::ItemDataIssue> issues;
};

MixRecipesLoadResult LoadMixRecipesFile();

// At start: the file into `result`, its problems logged. False, with `errorMessage` describing them, on fatal ones.
bool LoadMixRecipes(MixRecipesLoadResult& result, std::string& errorMessage);
} // namespace Data::Mix
