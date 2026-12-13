#pragma once

#include "Core/Platform/WinCompat.h"

#include <array>
#include <vector>

// A chaos-mix recipe as the mix window checks it: the items it takes, its success rate formula and its cost. The
// recipes come from Data/Mix/MixRecipes.json.
namespace SEASON3A
{
enum _SPECIAL_ITEM_RECIPE_
{
    RCP_SP_EXCELLENT = 1,
    RCP_SP_ADD380ITEM = 2,
    RCP_SP_SETITEM = 4,
    RCP_SP_HARMONY = 8,
    RCP_SP_SOCKETITEM = 16,
};

typedef struct _MIX_RECIPE_ITEM
{
    short m_sTypeMin;
    short m_sTypeMax;
    int m_iLevelMin;
    int m_iLevelMax;
    int m_iOptionMin;
    int m_iOptionMax;
    int m_iDurabilityMin;
    int m_iDurabilityMax;
    int m_iCountMin;
    int m_iCountMax;
    DWORD m_dwSpecialItem;
} MIX_RECIPE_ITEM;

enum _MIX_TYPES_
{
    MIXTYPE_GOBLIN_NORMAL,
    MIXTYPE_GOBLIN_CHAOSITEM,
    MIXTYPE_GOBLIN_ADD380,
    MIXTYPE_CASTLE_SENIOR,
    MIXTYPE_TRAINER,
    MIXTYPE_OSBOURNE,
    MIXTYPE_JERRIDON,
    MIXTYPE_ELPIS,
    MIXTYPE_CHAOS_CARD,
    MIXTYPE_CHERRYBLOSSOM,
    MIXTYPE_EXTRACT_SEED,
    MIXTYPE_SEED_SPHERE,
    MIXTYPE_ATTACH_SOCKET,
    MIXTYPE_DETACH_SOCKET,
    MAX_MIX_TYPES
};
#define MAX_MIX_SOURCES 8
#define MAX_MIX_NAMES 3
#define MAX_MIX_DESCRIPTIONS 3
#define MAX_MIX_RATE_TOKEN 32

enum _MIXRATE_OPS
{
    MRCP_NUMBER = 0,
    MRCP_ADD, // +
    MRCP_SUB, // -
    MRCP_MUL, // *
    MRCP_DIV, // /
    MRCP_LP,  // (
    MRCP_RP,  // )
    MRCP_INT, // INT()
    MRCP_MAXRATE = 32,
    MRCP_ITEM,
    MRCP_WING,
    MRCP_EXCELLENT,
    MRCP_EQUIP,
    MRCP_SET,
    MRCP_LEVEL1,
    MRCP_NONJEWELITEM,
    MRCP_LUCKOPT = 64
};

typedef struct _MIXRATE_TOKEN
{
    enum _MIXRATE_OPS op;
    float value;
} MIXRATE_TOKEN;

typedef struct _MIX_RECIPE
{
    int m_iMixIndex;
    int m_iMixID;
    int m_iMixName[MAX_MIX_NAMES];
    int m_iMixDesc[MAX_MIX_DESCRIPTIONS];
    int m_iMixAdvice[MAX_MIX_DESCRIPTIONS];
    int m_iWidth;
    int m_iHeight;
    int m_iRequiredLevel;
    BYTE m_bRequiredZenType;
    DWORD m_dwRequiredZen;
    int m_iNumRateData;
    MIXRATE_TOKEN m_RateToken[MAX_MIX_RATE_TOKEN];
    int m_iSuccessRate;
    BYTE m_bMixOption;
    BYTE m_bCharmOption;
    BYTE m_bChaosCharmOption;
    MIX_RECIPE_ITEM m_MixSources[MAX_MIX_SOURCES];
    int m_iNumMixSoruces;
} MIX_RECIPE;

// Every recipe, by mix type (MIXTYPE_*), in the order the mix window checks them.
using MixRecipeTable = std::array<std::vector<MIX_RECIPE>, MAX_MIX_TYPES>;
} // namespace SEASON3A
