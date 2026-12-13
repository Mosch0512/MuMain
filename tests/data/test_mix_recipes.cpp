#include "stdafx.h"

#include "doctest.h"

#include "ClientDataScope.h"

#include "Data/DataHandler/MixData/MixRecipeStorage.h"
#include "Data/GameData/MixData/MixRecipesJson.h"
#include "GameLogic/Items/MixMgr.h"

#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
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

bool HasIssue(const std::vector<ItemDataIssue>& issues, ItemDataIssueSeverity severity, const std::string& field)
{
    for (const ItemDataIssue& issue : issues)
    {
        if (issue.severity == severity && issue.field == field)
        {
            return true;
        }
    }
    return false;
}

bool HasFatal(const std::vector<ItemDataIssue>& issues, const std::string& field)
{
    return HasIssue(issues, ItemDataIssueSeverity::Fatal, field);
}

bool HasWarning(const std::vector<ItemDataIssue>& issues, const std::string& field)
{
    return HasIssue(issues, ItemDataIssueSeverity::Warning, field);
}

// A trainer recipe with these fields added.
std::string TrainerRecipe(const std::string& fields)
{
    return R"({"mixType": "trainer", "id": 1, )" + fields + "}";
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
    checkFatal(R"({"mixType": "unknown", "id": 1})", "recipes[0].mixType");
    checkFatal(R"({"mixType": "trainer"})", "recipes[0].id");
    checkFatal(TrainerRecipe(R"("zenType": "AB")"), "recipes[0].zenType");
    checkFatal(TrainerRecipe(R"("zen": -1)"), "recipes[0].zen");
    checkFatal(TrainerRecipe(R"("zen": 2147483648)"), "recipes[0].zen");
    checkFatal(TrainerRecipe(R"("maxSuccessRate": -1)"), "recipes[0].maxSuccessRate");
    checkFatal(TrainerRecipe(R"("maxSuccessRate": 101)"), "recipes[0].maxSuccessRate");
    checkFatal(R"({"mixType": "trainer", "id": -1})", "recipes[0].id");
    checkFatal(R"({"mixType": "trainer", "id": 256})", "recipes[0].id");
    checkFatal(TrainerRecipe(R"("name": [1, 2, 3, 4])"), "recipes[0].name");
    checkFatal(TrainerRecipe(R"("successRate": ["item", "%"])"), "recipes[0].successRate[1]");
    checkFatal(TrainerRecipe(R"("successRate": [1e39])"), "recipes[0].successRate[0]");
    checkFatal(TrainerRecipe(R"("successRate": [1, "+", -1e39])"), "recipes[0].successRate[2]");
    checkFatal(TrainerRecipe(R"("sources": [{"special": ["shiny"]}])"), "recipes[0].sources[0].special");
    checkFatal(TrainerRecipe(R"("sources": [{"itemMin": 40000}])"), "recipes[0].sources[0].itemMin");
}

TEST_CASE("MixRecipes.json: a success rate formula the mix window can't work out is fatal [data][mix]")
{
    const std::string longFormula = []
    {
        std::string formula = "1";
        for (int pair = 0; pair < 15; ++pair)
        {
            formula += R"(, "+", 1)";
        }
        return formula + R"(, "*")";
    }();
    const std::string malformed[] = {
        R"j(["int", 50])j",       R"j(["int"])j",          R"j(["item", "*"])j", R"j(["+"])j",
        R"j(["(", "item"])j",     R"j(["item", ")"])j",    R"j(["(", ")"])j",    R"j(["item", "item"])j",
        R"j([50, "(", 1, ")"])j", "[" + longFormula + "]",
    };
    for (const std::string& formula : malformed)
    {
        INFO(formula);
        const ReadResult result = ReadRecipe(TrainerRecipe(R"("successRate": )" + formula));
        CHECK(HasFatal(result.issues, "recipes[0].successRate"));
        CHECK(CountRecipes(result.recipes) == 0);
    }

    const std::string wellFormed[] = {
        R"(["maxRate"])",
        R"([50, "+", "luck"])",
        R"j(["int", "(", "wing", "/", 4000000, ")", "+", "int", "(", "excellent", "/", 40000, ")"])j",
        R"j([50, "+", "int", "(", "(", "firstItemLevel", "-", 4, ")", "/", 3, ")", "*", 10])j",
        R"j(["(", "equipment", "*", 100, ")", "/", 3000000])j",
    };
    for (const std::string& formula : wellFormed)
    {
        INFO(formula);
        const ReadResult result = ReadRecipe(TrainerRecipe(R"("successRate": )" + formula));
        CHECK(result.issues.empty());
        CHECK(CountRecipes(result.recipes) == 1);
    }
}

TEST_CASE("MixRecipes.json: a recipe's index in its window is its place in the file [data][mix]")
{
    const ReadResult result = Read(R"({"formatVersion": 1, "recipes": [
        {"mixType": "trainer", "id": 1}, {"mixType": "osbourne", "id": 2}, {"mixType": "trainer", "id": 3}]})");

    REQUIRE(result.issues.empty());
    REQUIRE(result.recipes[SEASON3A::MIXTYPE_TRAINER].size() == 2);
    CHECK(result.recipes[SEASON3A::MIXTYPE_TRAINER][0].m_iMixIndex == 0);
    CHECK(result.recipes[SEASON3A::MIXTYPE_TRAINER][1].m_iMixIndex == 1);
    CHECK(result.recipes[SEASON3A::MIXTYPE_TRAINER][1].m_iMixID == 3);
    REQUIRE(result.recipes[SEASON3A::MIXTYPE_OSBOURNE].size() == 1);
    CHECK(result.recipes[SEASON3A::MIXTYPE_OSBOURNE][0].m_iMixIndex == 0);

    CHECK(HasWarning(ReadRecipe(TrainerRecipe(R"("index": 4)")).issues, "recipes[0].index"));
}

TEST_CASE("MixRecipes.json: an unknown text number and a range the wrong way round are warnings [data][mix]")
{
    const ReadResult texts =
        ReadRecipe(TrainerRecipe(R"("name": [613, 12345], "description": [0, 610], "advice": [99999])"));
    CHECK(HasWarning(texts.issues, "recipes[0].name[1]"));
    CHECK(HasWarning(texts.issues, "recipes[0].advice[0]"));
    CHECK_FALSE(HasWarning(texts.issues, "recipes[0].name[0]"));
    CHECK_FALSE(HasWarning(texts.issues, "recipes[0].description[0]"));
    CHECK_FALSE(HasWarning(texts.issues, "recipes[0].description[1]"));
    CHECK(CountRecipes(texts.recipes) == 1);

    const ReadResult ranges = ReadRecipe(TrainerRecipe(
        R"("sources": [{"itemMin": 10, "itemMax": 5, "levelMin": 9, "levelMax": 3, "countMin": 2, "countMax": 1},
                       {"itemMin": 5, "itemMax": 5, "levelMax": 255, "countMin": 1, "countMax": 1}])"));
    CHECK(HasWarning(ranges.issues, "recipes[0].sources[0].itemMax"));
    CHECK(HasWarning(ranges.issues, "recipes[0].sources[0].levelMax"));
    CHECK(HasWarning(ranges.issues, "recipes[0].sources[0].countMax"));
    CHECK_FALSE(HasWarning(ranges.issues, "recipes[0].sources[1].itemMax"));
    CHECK_FALSE(HasWarning(ranges.issues, "recipes[0].sources[1].levelMax"));
    CHECK_FALSE(HasWarning(ranges.issues, "recipes[0].sources[1].countMax"));
    CHECK(CountRecipes(ranges.recipes) == 1);
}

TEST_CASE("MixRecipes.json: the zen goes up to the largest int, the id from 0 to 255 [data][mix]")
{
    const ReadResult zen = ReadRecipe(TrainerRecipe(R"("zen": 2147483647)"));
    REQUIRE(zen.issues.empty());
    REQUIRE(zen.recipes[SEASON3A::MIXTYPE_TRAINER].size() == 1);
    CHECK(zen.recipes[SEASON3A::MIXTYPE_TRAINER].front().m_dwRequiredZen == 2147483647u);

    for (const int id : {0, 255})
    {
        INFO("id " << id);
        const ReadResult result = ReadRecipe(R"({"mixType": "trainer", "id": )" + std::to_string(id) + "}");
        REQUIRE(result.issues.empty());
        REQUIRE(result.recipes[SEASON3A::MIXTYPE_TRAINER].size() == 1);
        CHECK(result.recipes[SEASON3A::MIXTYPE_TRAINER].front().m_iMixID == id);
    }
}

TEST_CASE("MixRecipes.json: a recipe's values go into the fields the mix window reads [data][mix]")
{
    const ReadResult result = ReadRecipe(R"json({"mixType": "chaosCard", "id": 7, "name": [613, 614],
        "width": -1, "height": 2, "requiredLevel": 10, "zenType": "B", "zen": 500,
        "successRate": ["int", "(", "wing", "/", 2.5, ")"], "maxSuccessRate": 90, "mixOption": "E",
        "charmOption": "A", "chaosCharmOption": "U",
        "sources": [{"itemMin": 6159, "itemMax": 6160, "levelMax": 255, "countMin": 1, "countMax": 3,
                     "special": ["excellent", "socket"]}]})json");

    REQUIRE(result.issues.empty());
    REQUIRE(result.recipes[SEASON3A::MIXTYPE_CHAOS_CARD].size() == 1);
    const MIX_RECIPE& recipe = result.recipes[SEASON3A::MIXTYPE_CHAOS_CARD].front();
    CHECK(recipe.m_iMixIndex == 0);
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

namespace
{
// The success rate the mix window works out for a recipe, with `itemValue` as the value of the items in the box.
class SuccessRateProbe : public SEASON3A::CMixRecipes
{
public:
    int Evaluate(const MIX_RECIPE& recipe, DWORD itemValue, WORD charmBonus = 0)
    {
        Reset();
        AddRecipe(std::make_unique<MIX_RECIPE>(recipe).release());
        m_iCurMixIndex = 1;
        m_dwTotalItemValue = itemValue;
        m_wTotalCharmBonus = charmBonus;
        SEASON3A::CMixItem none;
        CalcMixRate(0, &none);
        return GetSuccessRate();
    }

    // The zen the mix window asks for the recipe at the given success rate, before the chaos tax.
    DWORD Zen(const MIX_RECIPE& recipe, int successRate)
    {
        Reset();
        AddRecipe(std::make_unique<MIX_RECIPE>(recipe).release());
        m_iCurMixIndex = 1;
        m_iSuccessRate = successRate;
        SEASON3A::CMixItem none;
        CalcMixReqZen(0, &none);
        return GetReqiredZen();
    }
};

MIX_RECIPE TrainerRecipeRead(const std::string& fields)
{
    const ReadResult result = ReadRecipe(TrainerRecipe(fields));
    REQUIRE(result.issues.empty());
    REQUIRE(result.recipes[SEASON3A::MIXTYPE_TRAINER].size() == 1);
    return result.recipes[SEASON3A::MIXTYPE_TRAINER].front();
}

int SuccessRate(const std::string& formula, DWORD itemValue = 0)
{
    const ReadResult result = ReadRecipe(TrainerRecipe(R"("maxSuccessRate": 60, "successRate": )" + formula));
    REQUIRE(result.issues.empty());
    REQUIRE(result.recipes[SEASON3A::MIXTYPE_TRAINER].size() == 1);
    SuccessRateProbe probe;
    return probe.Evaluate(result.recipes[SEASON3A::MIXTYPE_TRAINER].front(), itemValue);
}
} // namespace

TEST_CASE("Mix window: a success rate out of the int range is capped, a division by zero or an overflow is 0 "
          "[data][mix]")
{
    CHECK(SuccessRate(R"(["item", "/", 20000])", 1000000) == 50);
    CHECK(SuccessRate(R"([100, "/", 0])") == 0);
    CHECK(SuccessRate(R"(["item", "/", "luck"])", 5) == 0);
    CHECK(SuccessRate(R"([1e30, "*", 1e30])") == 0);
    CHECK(SuccessRate(R"([1000000, "*", 1000000, "*", 1000000])") == 60);
    CHECK(SuccessRate(R"(["item"])", 0xFFFFFFFF) == 60);
    CHECK(SuccessRate(R"j(["int", "(", "item", "*", 1000, ")", "/", 1000])j", 4000000000) == 60);
}

TEST_CASE("Mix window: the charm bonus goes on top of the largest success rate and stops at 100 [data][mix]")
{
    SuccessRateProbe probe;
    const MIX_RECIPE recipe = TrainerRecipeRead(R"("maxSuccessRate": 100, "charmOption": "A", "successRate": [1e30])");
    CHECK(probe.Evaluate(recipe, 0, 10) == 100);
    CHECK(probe.Evaluate(TrainerRecipeRead(R"("maxSuccessRate": 50, "charmOption": "A", "successRate": [80])"), 0,
                         10) == 60);
}

TEST_CASE("Mix window: a price per percent stops at the largest int, and so does the chaos tax on top [data][mix]")
{
    SuccessRateProbe probe;
    CHECK(probe.Zen(TrainerRecipeRead(R"("zenType": "B", "zen": 10000)"), 30) == 300000u);
    CHECK(probe.Zen(TrainerRecipeRead(R"("zenType": "B", "zen": 100000000)"), 30) == 2147483647u);
    CHECK(probe.Zen(TrainerRecipeRead(R"("zenType": "B", "zen": 2147483647)"), 100) == 2147483647u);

    CHECK(SEASON3A::WithChaosTax(1000, 30) == 1300);
    CHECK(SEASON3A::WithChaosTax(1000, 0) == 1000);
    CHECK(SEASON3A::WithChaosTax(2000000000, 30) == 2147483647);
    CHECK(SEASON3A::WithChaosTax(2147483647u, 100) == 2147483647);
}
