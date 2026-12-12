#include "stdafx.h"

#include "doctest.h"

#include "ClientDataScope.h"

#include "Data/DataHandler/MixData/MixRecipeStorage.h"
#include "Data/GameData/MixData/MixRecipesJson.h"

#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace
{
using Data::Items::ItemDataIssue;
using Data::Items::ItemDataIssueSeverity;
using SEASON3A::MIX_RECIPE;
using SEASON3A::MIX_RECIPE_ITEM;
using SEASON3A::MixRecipeTable;

const std::filesystem::path ClientDirectory = std::filesystem::path(MU_TEST_DATA_DIR).parent_path();

// The recipes as the client read them from mix.bmd before Data/Mix/MixRecipes.json replaced it: the recipe count of
// each mix type, then the recipes as MIX_RECIPE records, all of it XOR-encrypted.
constexpr size_t MixBmdRecordSize = 656;
static_assert(sizeof(MIX_RECIPE) == MixBmdRecordSize, "MIX_RECIPE is the record of mix.bmd");

void Decrypt(char* bytes, size_t size)
{
    constexpr unsigned char Key[] = {0xFC, 0xCF, 0xAB};
    for (size_t at = 0; at < size; ++at)
    {
        bytes[at] = static_cast<char>(static_cast<unsigned char>(bytes[at]) ^ Key[at % std::size(Key)]);
    }
}

MixRecipeTable ReadMixBmd(const std::filesystem::path& file)
{
    std::ifstream stream(file, std::ios::binary);
    REQUIRE(stream);
    std::vector<char> bytes((std::istreambuf_iterator<char>(stream)), std::istreambuf_iterator<char>());

    int counts[SEASON3A::MAX_MIX_TYPES] = {};
    REQUIRE(bytes.size() >= sizeof(counts));
    Decrypt(bytes.data(), sizeof(counts));
    std::memcpy(counts, bytes.data(), sizeof(counts));

    MixRecipeTable table;
    size_t at = sizeof(counts);
    for (int type = 0; type < SEASON3A::MAX_MIX_TYPES; ++type)
    {
        for (int i = 0; i < counts[type]; ++i)
        {
            REQUIRE(at + MixBmdRecordSize <= bytes.size());
            Decrypt(bytes.data() + at, MixBmdRecordSize);
            MIX_RECIPE recipe;
            std::memcpy(&recipe, bytes.data() + at, MixBmdRecordSize);
            table[type].push_back(recipe);
            at += MixBmdRecordSize;
        }
    }
    CHECK(at == bytes.size());
    return table;
}

void CheckSource(const MIX_RECIPE_ITEM& json, const MIX_RECIPE_ITEM& bmd)
{
    CHECK(json.m_sTypeMin == bmd.m_sTypeMin);
    CHECK(json.m_sTypeMax == bmd.m_sTypeMax);
    CHECK(json.m_iLevelMin == bmd.m_iLevelMin);
    CHECK(json.m_iLevelMax == bmd.m_iLevelMax);
    CHECK(json.m_iOptionMin == bmd.m_iOptionMin);
    CHECK(json.m_iOptionMax == bmd.m_iOptionMax);
    CHECK(json.m_iDurabilityMin == bmd.m_iDurabilityMin);
    CHECK(json.m_iDurabilityMax == bmd.m_iDurabilityMax);
    CHECK(json.m_iCountMin == bmd.m_iCountMin);
    CHECK(json.m_iCountMax == bmd.m_iCountMax);
    CHECK(json.m_dwSpecialItem == bmd.m_dwSpecialItem);
}

// Every field the client reads. The rate entries and sources past their counts are not read; mix.bmd has leftovers
// there.
void CheckRecipe(const MIX_RECIPE& json, const MIX_RECIPE& bmd)
{
    CHECK(json.m_iMixIndex == bmd.m_iMixIndex);
    CHECK(json.m_iMixID == bmd.m_iMixID);
    for (int line = 0; line < MAX_MIX_NAMES; ++line)
    {
        CHECK(json.m_iMixName[line] == bmd.m_iMixName[line]);
    }
    for (int line = 0; line < MAX_MIX_DESCRIPTIONS; ++line)
    {
        CHECK(json.m_iMixDesc[line] == bmd.m_iMixDesc[line]);
        CHECK(json.m_iMixAdvice[line] == bmd.m_iMixAdvice[line]);
    }
    CHECK(json.m_iWidth == bmd.m_iWidth);
    CHECK(json.m_iHeight == bmd.m_iHeight);
    CHECK(json.m_iRequiredLevel == bmd.m_iRequiredLevel);
    CHECK(json.m_bRequiredZenType == bmd.m_bRequiredZenType);
    CHECK(json.m_dwRequiredZen == bmd.m_dwRequiredZen);
    CHECK(json.m_iSuccessRate == bmd.m_iSuccessRate);
    CHECK(json.m_bMixOption == bmd.m_bMixOption);
    CHECK(json.m_bCharmOption == bmd.m_bCharmOption);
    CHECK(json.m_bChaosCharmOption == bmd.m_bChaosCharmOption);
    REQUIRE(json.m_iNumRateData == bmd.m_iNumRateData);
    for (int token = 0; token < bmd.m_iNumRateData; ++token)
    {
        CHECK(json.m_RateToken[token].op == bmd.m_RateToken[token].op);
        CHECK(json.m_RateToken[token].value == bmd.m_RateToken[token].value);
    }
    REQUIRE(json.m_iNumMixSoruces == bmd.m_iNumMixSoruces);
    for (int source = 0; source < bmd.m_iNumMixSoruces; ++source)
    {
        CheckSource(json.m_MixSources[source], bmd.m_MixSources[source]);
    }
}

struct ReadResult
{
    MixRecipeTable recipes;
    std::vector<ItemDataIssue> issues;
};

ReadResult Read(const std::string& text)
{
    ReadResult result;
    Data::Mix::ReadMixRecipesJson(text, "MixRecipes.json", result.recipes, result.issues);
    return result;
}

ReadResult ReadRecipe(const std::string& recipe)
{
    return Read(R"({"formatVersion": 1, "recipes": [)" + recipe + "]}");
}

size_t CountRecipes(const MixRecipeTable& recipes)
{
    size_t count = 0;
    for (const auto& list : recipes)
    {
        count += list.size();
    }
    return count;
}

bool HasFatal(const std::vector<ItemDataIssue>& issues, const std::string& field)
{
    for (const ItemDataIssue& issue : issues)
    {
        if (issue.severity == ItemDataIssueSeverity::Fatal && issue.field == field)
        {
            return true;
        }
    }
    return false;
}
} // namespace

TEST_CASE("MixRecipes.json: every recipe has the values of mix.bmd, field by field [data][mix]")
{
    const MixRecipeTable bmd = ReadMixBmd(MU_TEST_MIX_BMD);
    ClientDataScope client(ClientDirectory);
    const Data::Mix::MixRecipesLoadResult loaded = Data::Mix::LoadMixRecipesFile();
    for (const ItemDataIssue& issue : loaded.issues)
    {
        INFO(issue.field << ": " << issue.message);
        CHECK(false);
    }

    CHECK(CountRecipes(bmd) == 99);
    for (int type = 0; type < SEASON3A::MAX_MIX_TYPES; ++type)
    {
        INFO("mix type " << type);
        REQUIRE(loaded.recipes[type].size() == bmd[type].size());
        for (size_t recipe = 0; recipe < bmd[type].size(); ++recipe)
        {
            INFO("recipe " << recipe);
            CheckRecipe(loaded.recipes[type][recipe], bmd[type][recipe]);
        }
    }
}

TEST_CASE("MixRecipes.json: invalid JSON is fatal and reads no recipe [data][mix]")
{
    const ReadResult result = Read("{ not json");

    CHECK(CountRecipes(result.recipes) == 0);
    REQUIRE(result.issues.size() == 1);
    CHECK(result.issues.front().severity == ItemDataIssueSeverity::Fatal);
    CHECK(result.issues.front().source == "MixRecipes.json");
}

TEST_CASE("MixRecipes.json: a newer format or no list of recipes is fatal [data][mix]")
{
    CHECK(HasFatal(Read(R"({"formatVersion": 99, "recipes": []})").issues, "formatVersion"));
    CHECK(HasFatal(Read(R"({"formatVersion": 1})").issues, "recipes"));
}

TEST_CASE("MixRecipes.json: wrong values are fatal, name the field and leave the recipe out [data][mix]")
{
    const auto checkFatal = [](const std::string& recipe, const std::string& field)
    {
        INFO(recipe);
        const ReadResult result = ReadRecipe(recipe);
        CHECK(HasFatal(result.issues, field));
        CHECK(CountRecipes(result.recipes) == 0);
    };
    checkFatal(R"({"mixType": "unknown", "index": 0, "id": 1})", "recipes[0].mixType");
    checkFatal(R"({"mixType": "trainer", "id": 1})", "recipes[0].index");
    checkFatal(R"({"mixType": "trainer", "index": 0, "id": 1, "zenType": "AB"})", "recipes[0].zenType");
    checkFatal(R"({"mixType": "trainer", "index": 0, "id": 1, "name": [1, 2, 3, 4]})", "recipes[0].name");
    checkFatal(R"({"mixType": "trainer", "index": 0, "id": 1, "successRate": ["item", "%"]})",
               "recipes[0].successRate[1]");
    checkFatal(R"({"mixType": "trainer", "index": 0, "id": 1, "sources": [{"special": ["shiny"]}]})",
               "recipes[0].sources[0].special");
    checkFatal(R"({"mixType": "trainer", "index": 0, "id": 1, "sources": [{"itemMin": 40000}]})",
               "recipes[0].sources[0].itemMin");
}

TEST_CASE("MixRecipes.json: a recipe's values go into the fields the mix window reads [data][mix]")
{
    const ReadResult result = ReadRecipe(R"json({"mixType": "chaosCard", "index": 2, "id": 7, "name": [613, 614],
        "width": -1, "height": 2, "requiredLevel": 10, "zenType": "B", "zen": 500,
        "successRate": ["int", "(", "wing", "/", 2.5, ")"], "maxSuccessRate": 90, "mixOption": "E",
        "charmOption": "A", "chaosCharmOption": "U",
        "sources": [{"itemMin": 6159, "itemMax": 6160, "levelMax": 255, "countMin": 1, "countMax": 3,
                     "special": ["excellent", "socket"]}]})json");

    REQUIRE(result.issues.empty());
    REQUIRE(result.recipes[SEASON3A::MIXTYPE_CHAOS_CARD].size() == 1);
    const MIX_RECIPE& recipe = result.recipes[SEASON3A::MIXTYPE_CHAOS_CARD].front();
    CHECK(recipe.m_iMixIndex == 2);
    CHECK(recipe.m_iMixID == 7);
    CHECK(recipe.m_iMixName[0] == 613);
    CHECK(recipe.m_iMixName[1] == 614);
    CHECK(recipe.m_iMixName[2] == 0);
    CHECK(recipe.m_iMixDesc[0] == 0);
    CHECK(recipe.m_iWidth == -1);
    CHECK(recipe.m_iHeight == 2);
    CHECK(recipe.m_iRequiredLevel == 10);
    CHECK(recipe.m_bRequiredZenType == 'B');
    CHECK(recipe.m_dwRequiredZen == 500);
    CHECK(recipe.m_iSuccessRate == 90);
    CHECK(recipe.m_bMixOption == 'E');
    CHECK(recipe.m_bCharmOption == 'A');
    CHECK(recipe.m_bChaosCharmOption == 'U');
    REQUIRE(recipe.m_iNumRateData == 6);
    CHECK(recipe.m_RateToken[0].op == SEASON3A::MRCP_INT);
    CHECK(recipe.m_RateToken[1].op == SEASON3A::MRCP_LP);
    CHECK(recipe.m_RateToken[2].op == SEASON3A::MRCP_WING);
    CHECK(recipe.m_RateToken[3].op == SEASON3A::MRCP_DIV);
    CHECK(recipe.m_RateToken[4].op == SEASON3A::MRCP_NUMBER);
    CHECK(recipe.m_RateToken[4].value == 2.5f);
    CHECK(recipe.m_RateToken[5].op == SEASON3A::MRCP_RP);
    REQUIRE(recipe.m_iNumMixSoruces == 1);
    const MIX_RECIPE_ITEM& source = recipe.m_MixSources[0];
    CHECK(source.m_sTypeMin == 6159);
    CHECK(source.m_sTypeMax == 6160);
    CHECK(source.m_iLevelMin == 0);
    CHECK(source.m_iLevelMax == 255);
    CHECK(source.m_iCountMin == 1);
    CHECK(source.m_iCountMax == 3);
    CHECK(source.m_dwSpecialItem == (SEASON3A::RCP_SP_EXCELLENT | SEASON3A::RCP_SP_SOCKETITEM));
}
