#include "stdafx.h"

#include "MixRecipeStorage.h"

#include "Core/Utilities/Log/MuLogger.h"
#include "Data/DataHandler/DataIssueReport.h"
#include "Data/DataHandler/TextFile.h"
#include "Data/GameData/MixData/MixRecipesJson.h"

#include <optional>

namespace Data::Mix
{
namespace
{
constexpr const char* MixRecipesFile = "Data/Mix/MixRecipes.json";
constexpr std::string_view MixRecipesLabel = "MixRecipes";
constexpr std::string_view MixRecipesName = "chaos-mix recipes";
} // namespace

std::filesystem::path GetMixRecipesFile()
{
    return MixRecipesFile;
}

MixRecipesLoadResult LoadMixRecipesFile()
{
    MixRecipesLoadResult result;
    const std::optional<std::string> text = ReadTextFile(GetMixRecipesFile());
    if (!text)
    {
        result.issues.push_back({Items::ItemDataIssueSeverity::Fatal, GetMixRecipesFile().generic_string(),
                                 Items::ItemDataIssue::NoItem, Items::ItemDataIssue::NoItem, "", "could not be read"});
        return result;
    }
    ReadMixRecipesJson(*text, GetMixRecipesFile().generic_string(), result.recipes, result.issues);
    return result;
}

bool LoadMixRecipes(MixRecipesLoadResult& result, std::string& errorMessage)
{
    result = LoadMixRecipesFile();
    LogDataIssues(MixRecipesLabel, result.issues);
    if (Items::HasFatal(result.issues))
    {
        errorMessage = DescribeFatalIssues(MixRecipesName, GetMixRecipesFile().parent_path(), result.issues);
        return false;
    }
    size_t count = 0;
    for (const auto& recipes : result.recipes)
    {
        count += recipes.size();
    }
    MU_LOG_INFO(mu::log::Get("data"), "Loaded {} chaos-mix recipes", count);
    return true;
}
} // namespace Data::Mix
