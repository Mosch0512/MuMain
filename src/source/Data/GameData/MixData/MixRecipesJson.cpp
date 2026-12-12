#include "stdafx.h"

#include "MixRecipesJson.h"

#include "Data/GameData/ItemData/ItemJsonCommon.h"
#include "Data/GameData/MixData/MixRecipeTexts.h"

#include <algorithm>
#include <array>
#include <climits>
#include <cstdint>
#include <string>
#include <type_traits>
#include <utility>

namespace Data::Mix
{
namespace
{
using Items::ItemDataIssue;
using Items::ItemDataIssueSeverity;
using Items::Json::OrderedJson;
using SEASON3A::MIX_RECIPE;
using SEASON3A::MIX_RECIPE_ITEM;

namespace Keys
{
constexpr const char* Recipes = "recipes";
constexpr const char* MixType = "mixType";
constexpr const char* Id = "id";
constexpr const char* Name = "name";
constexpr const char* Description = "description";
constexpr const char* Advice = "advice";
constexpr const char* Width = "width";
constexpr const char* Height = "height";
constexpr const char* RequiredLevel = "requiredLevel";
constexpr const char* ZenType = "zenType";
constexpr const char* Zen = "zen";
constexpr const char* SuccessRate = "successRate";
constexpr const char* MaxSuccessRate = "maxSuccessRate";
constexpr const char* MixOption = "mixOption";
constexpr const char* CharmOption = "charmOption";
constexpr const char* ChaosCharmOption = "chaosCharmOption";
constexpr const char* Sources = "sources";
constexpr const char* ItemMin = "itemMin";
constexpr const char* ItemMax = "itemMax";
constexpr const char* LevelMin = "levelMin";
constexpr const char* LevelMax = "levelMax";
constexpr const char* OptionMin = "optionMin";
constexpr const char* OptionMax = "optionMax";
constexpr const char* DurabilityMin = "durabilityMin";
constexpr const char* DurabilityMax = "durabilityMax";
constexpr const char* CountMin = "countMin";
constexpr const char* CountMax = "countMax";
constexpr const char* Special = "special";
} // namespace Keys

// In the order of MIXTYPE_*.
constexpr std::array<const char*, SEASON3A::MAX_MIX_TYPES> MixTypeNames = {
    "goblinNormal", "goblinChaosItem", "goblinAdd380",  "castleSenior", "trainer",    "osbourne",     "jerridon",
    "elpis",        "chaosCard",       "cherryBlossom", "extractSeed",  "seedSphere", "attachSocket", "detachSocket"};

// The rate formula's operators and values; a number is a JSON number.
constexpr std::array<std::pair<const char*, SEASON3A::_MIXRATE_OPS>, 16> RateTokenNames = {{
    {"+", SEASON3A::MRCP_ADD},
    {"-", SEASON3A::MRCP_SUB},
    {"*", SEASON3A::MRCP_MUL},
    {"/", SEASON3A::MRCP_DIV},
    {"(", SEASON3A::MRCP_LP},
    {")", SEASON3A::MRCP_RP},
    {"int", SEASON3A::MRCP_INT},
    {"maxRate", SEASON3A::MRCP_MAXRATE},
    {"item", SEASON3A::MRCP_ITEM},
    {"wing", SEASON3A::MRCP_WING},
    {"excellent", SEASON3A::MRCP_EXCELLENT},
    {"equipment", SEASON3A::MRCP_EQUIP},
    {"set", SEASON3A::MRCP_SET},
    {"firstItemLevel", SEASON3A::MRCP_LEVEL1},
    {"nonJewelItem", SEASON3A::MRCP_NONJEWELITEM},
    {"luck", SEASON3A::MRCP_LUCKOPT},
}};

constexpr std::array<std::pair<const char*, DWORD>, 5> SpecialNames = {{
    {"excellent", SEASON3A::RCP_SP_EXCELLENT},
    {"add380", SEASON3A::RCP_SP_ADD380ITEM},
    {"set", SEASON3A::RCP_SP_SETITEM},
    {"harmony", SEASON3A::RCP_SP_HARMONY},
    {"socket", SEASON3A::RCP_SP_SOCKETITEM},
}};

const Items::Json::KeySet RecipeKeys{Keys::MixType,
                                     Keys::Id,
                                     Keys::Name,
                                     Keys::Description,
                                     Keys::Advice,
                                     Keys::Width,
                                     Keys::Height,
                                     Keys::RequiredLevel,
                                     Keys::ZenType,
                                     Keys::Zen,
                                     Keys::SuccessRate,
                                     Keys::MaxSuccessRate,
                                     Keys::MixOption,
                                     Keys::CharmOption,
                                     Keys::ChaosCharmOption,
                                     Keys::Sources};

const Items::Json::KeySet SourceKeys{Keys::ItemMin,   Keys::ItemMax,   Keys::LevelMin,      Keys::LevelMax,
                                     Keys::OptionMin, Keys::OptionMax, Keys::DurabilityMin, Keys::DurabilityMax,
                                     Keys::CountMin,  Keys::CountMax,  Keys::Special};

// The item numbers of the sources are shorts, the zen an unsigned 32-bit number; the other numbers ints.
constexpr int MinItemNumber = SHRT_MIN;
constexpr int MaxItemNumber = SHRT_MAX;
constexpr long long MaxZen = UINT32_MAX;

// "a, b or c" of the names of a table of names or of (name, value) pairs.
template <typename TEntry, size_t Count> std::string ListNames(const std::array<TEntry, Count>& entries)
{
    std::string list;
    for (size_t at = 0; at < Count; ++at)
    {
        if constexpr (std::is_same_v<TEntry, const char*>)
        {
            list += entries[at];
        }
        else
        {
            list += entries[at].first;
        }
        if (at + 2 < Count)
        {
            list += ", ";
        }
        else if (at + 2 == Count)
        {
            list += " or ";
        }
    }
    return list;
}

// Reads the fields of one recipe or source, each problem a fatal one.
class EntryReader
{
public:
    EntryReader(const OrderedJson& json, std::string field, const std::string& source,
                std::vector<ItemDataIssue>& issues)
        : m_json(json), m_field(std::move(field)), m_source(source), m_issues(issues)
    {
    }

    bool Fail(const std::string& field, const std::string& message)
    {
        m_issues.push_back(
            {ItemDataIssueSeverity::Fatal, m_source, ItemDataIssue::NoItem, ItemDataIssue::NoItem, field, message});
        return false;
    }

    std::string Field(std::string_view key) const
    {
        return m_field + "." + std::string(key);
    }

    const OrderedJson* Find(const char* key) const
    {
        const auto found = m_json.find(key);
        return found == m_json.end() ? nullptr : &*found;
    }

    // A field that is left out reads as 0 unless it is required.
    template <typename T> bool Whole(const char* key, int low, int high, T& value, bool required = false)
    {
        const OrderedJson* found = Find(key);
        if (found == nullptr && !required)
        {
            return true;
        }
        static const OrderedJson Missing;
        int number = 0;
        if (!Items::Json::ReadWholeNumberInRange(found == nullptr ? Missing : *found, Field(key), low, high, number,
                                                 [this](const std::string& field, const std::string& message)
                                                 { Fail(field, message); }))
        {
            return false;
        }
        value = static_cast<T>(number);
        return true;
    }

    // One capital letter, as the mix window compares the option with 'A', 'B', ...
    bool Letter(const char* key, BYTE& value)
    {
        const OrderedJson* found = Find(key);
        if (found == nullptr)
        {
            return true;
        }
        if (!found->is_string() || found->get_ref<const std::string&>().size() != 1 ||
            found->get_ref<const std::string&>()[0] < 'A' || found->get_ref<const std::string&>()[0] > 'Z')
        {
            return Fail(Field(key), "must be one capital letter");
        }
        value = static_cast<BYTE>(found->get_ref<const std::string&>()[0]);
        return true;
    }

    // Up to `count` text numbers; the ones left out are 0.
    bool Texts(const char* key, int* values, size_t count)
    {
        const OrderedJson* found = Find(key);
        if (found == nullptr)
        {
            return true;
        }
        if (!found->is_array() || found->size() > count)
        {
            return Fail(Field(key), "must be a list of up to " + std::to_string(count) + " text numbers");
        }
        for (size_t at = 0; at < found->size(); ++at)
        {
            if (!Items::Json::ReadWholeNumberInRange(
                    (*found)[at], Field(key) + "[" + std::to_string(at) + "]", 0, INT_MAX, values[at],
                    [this](const std::string& field, const std::string& message) { Fail(field, message); }))
            {
                return false;
            }
            if (values[at] != 0 && !SEASON3A::IsMixRecipeText(values[at]))
            {
                Warn(Field(key) + "[" + std::to_string(at) + "]",
                     std::to_string(values[at]) + " is no text the mix window has; it shows nothing there");
            }
        }
        return true;
    }

    // The zen, an unsigned 32-bit number.
    bool Zen(DWORD& zen)
    {
        const OrderedJson* found = Find(Keys::Zen);
        if (found == nullptr)
        {
            return true;
        }
        long long number = 0;
        if (!found->is_number_integer() || !Data::Json::ReadWholeNumber(*found, number) || number < 0 ||
            number > MaxZen)
        {
            return Fail(Field(Keys::Zen), "must be a whole number from 0 to " + std::to_string(MaxZen));
        }
        zen = static_cast<DWORD>(number);
        return true;
    }

    // A warning when the source's `minKey` is above its `maxKey`: no item fits.
    template <typename T> void WarnAboutRange(const char* minKey, T minimum, const char* maxKey, T maximum)
    {
        if (minimum > maximum)
        {
            Warn(Field(maxKey), "is below " + std::string(minKey) + ": no item fits the source");
        }
    }

    void Warn(const std::string& field, const std::string& message)
    {
        m_issues.push_back(
            {ItemDataIssueSeverity::Warning, m_source, ItemDataIssue::NoItem, ItemDataIssue::NoItem, field, message});
    }

    void WarnAboutUnknownKeys(const Items::Json::KeySet& keys)
    {
        Items::Json::WarnAboutUnknownKeys(m_json, keys, m_field + ".",
                                          [this](const std::string& field, const std::string& message)
                                          {
                                              m_issues.push_back({ItemDataIssueSeverity::Warning, m_source,
                                                                  ItemDataIssue::NoItem, ItemDataIssue::NoItem, field,
                                                                  message});
                                          });
    }

    const std::string& Source() const
    {
        return m_source;
    }

    std::vector<ItemDataIssue>& Issues()
    {
        return m_issues;
    }

private:
    const OrderedJson& m_json;
    std::string m_field;
    const std::string& m_source;
    std::vector<ItemDataIssue>& m_issues;
};

bool ReadMixType(EntryReader& reader, int& mixType)
{
    const OrderedJson* found = reader.Find(Keys::MixType);
    const auto named = std::find_if(MixTypeNames.begin(), MixTypeNames.end(), [&](const char* name)
                                    { return found != nullptr && found->is_string() && *found == name; });
    if (named == MixTypeNames.end())
    {
        return reader.Fail(reader.Field(Keys::MixType), "must name a mix type: " + ListNames(MixTypeNames));
    }
    mixType = static_cast<int>(named - MixTypeNames.begin());
    return true;
}

bool ReadRateToken(EntryReader& reader, const OrderedJson& json, const std::string& field,
                   SEASON3A::MIXRATE_TOKEN& token)
{
    if (json.is_number())
    {
        token = {SEASON3A::MRCP_NUMBER, json.get<float>()};
        return true;
    }
    const auto named = std::find_if(RateTokenNames.begin(), RateTokenNames.end(),
                                    [&](const auto& entry) { return json.is_string() && json == entry.first; });
    if (named == RateTokenNames.end())
    {
        return reader.Fail(field, json.dump() + " is no number and none of " + ListNames(RateTokenNames));
    }
    token = {named->second, 0.0f};
    return true;
}

// Checks a success rate formula as CMixRecipes::MixrateAddSub works it out: terms joined by + and -, each factors
// joined by * and /, each factor a number, a value, a bracket or int followed by a bracket. Empty when it is one,
// else what is wrong.
class RateFormulaCheck
{
public:
    RateFormulaCheck(const SEASON3A::MIXRATE_TOKEN* tokens, int count) : m_tokens(tokens), m_count(count) {}

    std::string Check()
    {
        if (m_count == 0)
        {
            return "";
        }
        if (!Sum())
        {
            return m_error;
        }
        if (m_at < m_count)
        {
            return "has a \")\" without its \"(\" or two values without an operator between them at entry " +
                   std::to_string(m_at);
        }
        return "";
    }

private:
    bool Is(SEASON3A::_MIXRATE_OPS op) const
    {
        return m_at < m_count && m_tokens[m_at].op == op;
    }

    bool Error(const std::string& message)
    {
        m_error = message;
        return false;
    }

    bool Sum()
    {
        if (!Product())
        {
            return false;
        }
        while (Is(SEASON3A::MRCP_ADD) || Is(SEASON3A::MRCP_SUB))
        {
            ++m_at;
            if (!Product())
            {
                return false;
            }
        }
        return true;
    }

    bool Product()
    {
        if (!Factor())
        {
            return false;
        }
        while (Is(SEASON3A::MRCP_MUL) || Is(SEASON3A::MRCP_DIV))
        {
            ++m_at;
            if (!Factor())
            {
                return false;
            }
        }
        return true;
    }

    bool Factor()
    {
        if (m_at >= m_count)
        {
            return Error("ends where a number or a value is missing");
        }
        switch (m_tokens[m_at].op)
        {
        case SEASON3A::MRCP_INT:
            ++m_at;
            if (!Is(SEASON3A::MRCP_LP))
            {
                return Error("has int without a \"(\" after it at entry " + std::to_string(m_at - 1));
            }
            [[fallthrough]];
        case SEASON3A::MRCP_LP:
            ++m_at;
            if (!Sum())
            {
                return false;
            }
            if (!Is(SEASON3A::MRCP_RP))
            {
                return Error("has a \"(\" without its \")\"");
            }
            ++m_at;
            return true;
        case SEASON3A::MRCP_ADD:
        case SEASON3A::MRCP_SUB:
        case SEASON3A::MRCP_MUL:
        case SEASON3A::MRCP_DIV:
        case SEASON3A::MRCP_RP:
            return Error("has no number or value before entry " + std::to_string(m_at));
        default:
            ++m_at;
            return true;
        }
    }

    const SEASON3A::MIXRATE_TOKEN* m_tokens;
    int m_count;
    int m_at = 0;
    std::string m_error;
};

bool ReadSuccessRate(EntryReader& reader, MIX_RECIPE& recipe)
{
    const OrderedJson* found = reader.Find(Keys::SuccessRate);
    if (found == nullptr)
    {
        return true;
    }
    if (!found->is_array() || found->size() > MAX_MIX_RATE_TOKEN)
    {
        return reader.Fail(reader.Field(Keys::SuccessRate),
                           "must be a list of up to " + std::to_string(MAX_MIX_RATE_TOKEN) + " entries");
    }
    for (size_t at = 0; at < found->size(); ++at)
    {
        const std::string field = reader.Field(Keys::SuccessRate) + "[" + std::to_string(at) + "]";
        if (!ReadRateToken(reader, (*found)[at], field, recipe.m_RateToken[at]))
        {
            return false;
        }
    }
    recipe.m_iNumRateData = static_cast<int>(found->size());
    const std::string error = RateFormulaCheck(recipe.m_RateToken, recipe.m_iNumRateData).Check();
    if (!error.empty())
    {
        return reader.Fail(reader.Field(Keys::SuccessRate), error);
    }
    return true;
}

bool ReadSpecial(EntryReader& reader, DWORD& special)
{
    const OrderedJson* found = reader.Find(Keys::Special);
    if (found == nullptr)
    {
        return true;
    }
    if (!found->is_array())
    {
        return reader.Fail(reader.Field(Keys::Special), "must be a list of names");
    }
    for (const OrderedJson& name : *found)
    {
        const auto named = std::find_if(SpecialNames.begin(), SpecialNames.end(),
                                        [&](const auto& entry) { return name.is_string() && name == entry.first; });
        if (named == SpecialNames.end())
        {
            return reader.Fail(reader.Field(Keys::Special), name.dump() + " is none of " + ListNames(SpecialNames));
        }
        special |= named->second;
    }
    return true;
}

bool ReadSource(EntryReader& reader, MIX_RECIPE_ITEM& source)
{
    reader.WarnAboutUnknownKeys(SourceKeys);
    const bool read = reader.Whole(Keys::ItemMin, MinItemNumber, MaxItemNumber, source.m_sTypeMin) &&
                      reader.Whole(Keys::ItemMax, MinItemNumber, MaxItemNumber, source.m_sTypeMax) &&
                      reader.Whole(Keys::LevelMin, INT_MIN, INT_MAX, source.m_iLevelMin) &&
                      reader.Whole(Keys::LevelMax, INT_MIN, INT_MAX, source.m_iLevelMax) &&
                      reader.Whole(Keys::OptionMin, INT_MIN, INT_MAX, source.m_iOptionMin) &&
                      reader.Whole(Keys::OptionMax, INT_MIN, INT_MAX, source.m_iOptionMax) &&
                      reader.Whole(Keys::DurabilityMin, INT_MIN, INT_MAX, source.m_iDurabilityMin) &&
                      reader.Whole(Keys::DurabilityMax, INT_MIN, INT_MAX, source.m_iDurabilityMax) &&
                      reader.Whole(Keys::CountMin, INT_MIN, INT_MAX, source.m_iCountMin) &&
                      reader.Whole(Keys::CountMax, INT_MIN, INT_MAX, source.m_iCountMax) &&
                      ReadSpecial(reader, source.m_dwSpecialItem);
    if (read)
    {
        reader.WarnAboutRange(Keys::ItemMin, source.m_sTypeMin, Keys::ItemMax, source.m_sTypeMax);
        reader.WarnAboutRange(Keys::LevelMin, source.m_iLevelMin, Keys::LevelMax, source.m_iLevelMax);
        reader.WarnAboutRange(Keys::CountMin, source.m_iCountMin, Keys::CountMax, source.m_iCountMax);
    }
    return read;
}

bool ReadSources(EntryReader& reader, MIX_RECIPE& recipe)
{
    const OrderedJson* found = reader.Find(Keys::Sources);
    if (found == nullptr)
    {
        return true;
    }
    if (!found->is_array() || found->size() > MAX_MIX_SOURCES)
    {
        return reader.Fail(reader.Field(Keys::Sources),
                           "must be a list of up to " + std::to_string(MAX_MIX_SOURCES) + " items");
    }
    for (size_t at = 0; at < found->size(); ++at)
    {
        const std::string field = reader.Field(Keys::Sources) + "[" + std::to_string(at) + "]";
        if (!(*found)[at].is_object())
        {
            return reader.Fail(field, "must be an object");
        }
        EntryReader sourceReader((*found)[at], field, reader.Source(), reader.Issues());
        if (!ReadSource(sourceReader, recipe.m_MixSources[at]))
        {
            return false;
        }
    }
    recipe.m_iNumMixSoruces = static_cast<int>(found->size());
    return true;
}

bool ReadRecipe(EntryReader& reader, int& mixType, MIX_RECIPE& recipe)
{
    reader.WarnAboutUnknownKeys(RecipeKeys);
    return ReadMixType(reader, mixType) && reader.Whole(Keys::Id, 0, INT_MAX, recipe.m_iMixID, true) &&
           reader.Texts(Keys::Name, recipe.m_iMixName, MAX_MIX_NAMES) &&
           reader.Texts(Keys::Description, recipe.m_iMixDesc, MAX_MIX_DESCRIPTIONS) &&
           reader.Texts(Keys::Advice, recipe.m_iMixAdvice, MAX_MIX_DESCRIPTIONS) &&
           reader.Whole(Keys::Width, INT_MIN, INT_MAX, recipe.m_iWidth) &&
           reader.Whole(Keys::Height, INT_MIN, INT_MAX, recipe.m_iHeight) &&
           reader.Whole(Keys::RequiredLevel, INT_MIN, INT_MAX, recipe.m_iRequiredLevel) &&
           reader.Letter(Keys::ZenType, recipe.m_bRequiredZenType) && reader.Zen(recipe.m_dwRequiredZen) &&
           ReadSuccessRate(reader, recipe) &&
           reader.Whole(Keys::MaxSuccessRate, INT_MIN, INT_MAX, recipe.m_iSuccessRate) &&
           reader.Letter(Keys::MixOption, recipe.m_bMixOption) &&
           reader.Letter(Keys::CharmOption, recipe.m_bCharmOption) &&
           reader.Letter(Keys::ChaosCharmOption, recipe.m_bChaosCharmOption) && ReadSources(reader, recipe);
}
} // namespace

void ReadMixRecipesJson(std::string_view text, const std::string& source, SEASON3A::MixRecipeTable& recipes,
                        std::vector<ItemDataIssue>& issues)
{
    OrderedJson root;
    if (!Items::Json::ReadFileVersion(text, source, MixRecipesFormatVersion, root, issues))
    {
        return;
    }
    Items::Json::WarnAboutUnknownKeys(root, {Items::Json::Keys::FormatVersion, Keys::Recipes}, "",
                                      [&](const std::string& field, const std::string& message)
                                      {
                                          issues.push_back({ItemDataIssueSeverity::Warning, source,
                                                            ItemDataIssue::NoItem, ItemDataIssue::NoItem, field,
                                                            message});
                                      });
    const auto entries = root.find(Keys::Recipes);
    if (entries == root.end() || !entries->is_array())
    {
        issues.push_back({ItemDataIssueSeverity::Fatal, source, ItemDataIssue::NoItem, ItemDataIssue::NoItem,
                          Keys::Recipes, "missing or not a list"});
        return;
    }
    for (size_t at = 0; at < entries->size(); ++at)
    {
        const std::string field = std::string(Keys::Recipes) + "[" + std::to_string(at) + "]";
        EntryReader reader((*entries)[at], field, source, issues);
        if (!(*entries)[at].is_object())
        {
            reader.Fail(field, "must be an object");
            continue;
        }
        MIX_RECIPE recipe{};
        int mixType = 0;
        if (ReadRecipe(reader, mixType, recipe))
        {
            // The mix window finds a recipe by its place in the list of its mix type.
            recipe.m_iMixIndex = static_cast<int>(recipes[mixType].size());
            recipes[mixType].push_back(recipe);
        }
    }
}
} // namespace Data::Mix
