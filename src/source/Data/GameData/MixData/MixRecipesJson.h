#pragma once

#include "Data/GameData/ItemData/ItemDataIssue.h"
#include "Data/GameData/MixData/MixRecipe.h"

#include <string>
#include <string_view>
#include <vector>

// Data/Mix/MixRecipes.json: reading and its checks.
namespace Data::Mix
{
constexpr int MixRecipesFormatVersion = 1;

// Appends the file's recipes to `recipes`, each to the list of its mix type in the order of the file, and its
// problems to `issues`. A recipe with a fatal problem is left out.
void ReadMixRecipesJson(std::string_view text, const std::string& source, SEASON3A::MixRecipeTable& recipes,
                        std::vector<Items::ItemDataIssue>& issues);
} // namespace Data::Mix
