#ifndef _MIX_MGR_H_
#define _MIX_MGR_H_

#pragma once
#include "GameLogic/Items/MixPreview.h"

#include "Data/GameData/MixData/MixRecipe.h"
#include "Data/GameData/MixData/MixRecipeTexts.h"

namespace SEASON3A
{
    class CMixItem
    {
    public:
        CMixItem() { Reset(); }
        virtual ~CMixItem() { }
        CMixItem(ITEM* pItem, int iMixValue) { SetItem(pItem, iMixValue); }

        void Reset();
        void SetItem(ITEM* pItem, DWORD dwMixValue);

        bool IsSameItem(const CMixItem& rhs) const
        {
            return (m_sType == rhs.m_sType && m_iLevel == rhs.m_iLevel &&
                (m_bCanStack || m_iDurability == rhs.m_iDurability) && m_iOption == rhs.m_iOption &&
                m_dwSpecialItem == rhs.m_dwSpecialItem);
        }

        bool operator==(ITEM* rhs) const
        {
            return IsSameItem(CMixItem(rhs, 0));
        }

        short m_sType;
        int m_iLevel;
        int m_iOption;
        int m_iDurability;
        DWORD m_dwSpecialItem;
        int m_iCount;
        int m_iTestCount;
        BOOL m_bMixLuck;
        BOOL m_bIsEquipment;
        BOOL m_bCanStack;
        BOOL m_bIsWing;
        BOOL m_bIsUpgradedWing;
        BOOL m_bIs3rdUpgradedWing;
        DWORD m_dwMixValue;
        BOOL m_bIsCharmItem;
        BOOL m_bIsChaosCharmItem;
        BOOL m_bIsJewelItem;
        BOOL m_b380AddedItem;
        BOOL m_bFenrirAddedItem;
        WORD m_wHarmonyOption;
        WORD m_wHarmonyOptionLevel;
        BYTE m_bySocketCount;
        BYTE m_bySocketSeedID[MAX_SOCKETS];
        BYTE m_bySocketSphereLv[MAX_SOCKETS];
        BYTE m_bySeedSphereID;

    private:
        // The three wing flags from the item's wing tier; a wing does not count as an excellent
        // item in the recipes.
        void SetWingFlags(int itemType);
    };

    class CMixItemInventory
    {
    public:
        CMixItemInventory() { Reset(); }
        virtual ~CMixItemInventory() { Reset(); }
        void Reset() { m_iNumMixItems = 0; }

        int AddItem(ITEM* pItem);
        int GetNumMixItems() { return m_iNumMixItems; }
        CMixItem* GetMixItems() { return m_MixItems; }

    protected:
        DWORD EvaluateMixItemValue(ITEM* pItem);

    protected:
        CMixItem m_MixItems[32];
        int m_iNumMixItems;
    };

    enum _MIX_SOURCE_STATUS { MIX_SOURCE_ERROR, MIX_SOURCE_NO, MIX_SOURCE_PARTIALLY, MIX_SOURCE_YES };

    // The zen of a mix with the chaos tax of taxRate percent on top.
    int WithChaosTax(DWORD zen, int taxRate);

    class CMixRecipes
    {
    public:
        CMixRecipes() { Reset(); }
        virtual ~CMixRecipes() { Reset(); }

        void Reset();
        void AddRecipe(MIX_RECIPE* pMixRecipe);
        void ClearCheckRecipeResult();
        int CheckRecipe(int iNumMixItems, CMixItem* pMixItems);
        int CheckRecipeSimilarity(int iNumMixItems, CMixItem* pMixItems);

        BOOL IsMixSource(ITEM* pItem);
        MIX_RECIPE* GetCurRecipe();
        int GetCurMixID();
        BOOL GetCurRecipeName(wchar_t* pszNameOut, int iNameLine);
        BOOL GetCurRecipeDesc(wchar_t* pszDescOut, int iDescLine);
        MIX_RECIPE* GetMostSimilarRecipe();
        BOOL GetMostSimilarRecipeName(wchar_t* pszNameOut, int iNameLine);
        BOOL GetRecipeAdvice(wchar_t* pszAdviceOut, int iAdivceLine);
        int GetSourceName(int iItemNum, wchar_t* pszNameOut, int iNumMixItems, CMixItem* pMixItems);
        BOOL IsReadyToMix() { return (m_iCurMixIndex > 0); }
        int GetSuccessRate() { return m_iSuccessRate; }
        DWORD GetReqiredZen() { return m_dwRequiredZen; }
        int GetFirstItemSocketCount() { return m_byFirstItemSocketCount; }
        int GetFirstItemSocketSeedID(int iIndex) { if (iIndex >= m_byFirstItemSocketCount) return SOCKET_EMPTY; else return m_byFirstItemSocketSeedID[iIndex]; }
        int GetFirstItemSocketShpereLv(int iIndex) { if (iIndex >= m_byFirstItemSocketCount) return 0; else return m_byFirstItemSocketSphereLv[iIndex]; }
        void CalcCharmBonusRate(int iNumMixItems, CMixItem* pMixItems);
        void CalcChaosCharmCount(int iNumMixItems, CMixItem* pMixItems);

#ifdef LJH_MOD_CANNOT_USE_CHARMITEM_AND_CHAOSCHARMITEM_SIMULTANEOUSLY
        WORD GetTotalChaosCharmCount() { return m_wTotalChaosCharmCount; }
        WORD GetTotalCharmCount() { return m_wTotalCharmBonus; }
#endif //LJH_MOD_CANNOT_USE_CHARMITEM_AND_CHAOSCHARMITEM_SIMULTANEOUSLY

    protected:
        bool IsOptionItem(MIX_RECIPE_ITEM& rItem) { return (rItem.m_iCountMin == 0); }	// 옵션(안넣어도 되는) 아이템인가
        BOOL CheckRecipeSub(std::vector<MIX_RECIPE*>::iterator iter, int iNumMixItems, CMixItem* pMixItems);
        int CheckRecipeSimilaritySub(std::vector<MIX_RECIPE*>::iterator iter, int iNumMixItems, CMixItem* pMixItems);	// 유사도 비교
        bool CheckItem(MIX_RECIPE_ITEM& rItem, CMixItem& rSource);	// 같은 아이템인지 비교
        void EvaluateMixItems(int iNumMixItems, CMixItem* pMixItems);
        void CalcMixRate(int iNumMixItems, CMixItem* pMixItems);
        void CalcMixReqZen(int iNumMixItems, CMixItem* pMixItems);
        BOOL GetRecipeName(MIX_RECIPE* pRecipe, wchar_t* pszNameOut, int iNameLine, BOOL bSimilarRecipe);	// 주어진 조합법의 이름 얻기
        BOOL IsChaosItem(CMixItem& rSource);
        BOOL IsChaosJewel(CMixItem& rSource);
        BOOL Is380AddedItem(CMixItem& rSource);
        BOOL IsFenrirAddedItem(CMixItem& rSource);
        BOOL IsUpgradableItem(CMixItem& rSource);
        BOOL IsSourceOfRefiningStone(CMixItem& rSource);
        BOOL IsCharmItem(CMixItem& rSource);
        BOOL IsChaosCharmItem(CMixItem& rSource);
        BOOL IsJewelItem(CMixItem& rSource);
        BOOL IsSourceOfAttachSeedSphereToWeapon(CMixItem& rSource);
        BOOL IsSourceOfAttachSeedSphereToArmor(CMixItem& rSource);

        float MixrateAddSub();
        float MixrateMulDiv();
        float MixrateFactor();
    protected:
        std::vector<MIX_RECIPE*> m_Recipes;
        int m_iCurMixIndex;
        int m_iMostSimilarMixIndex;
        int m_iSuccessRate;
        DWORD m_dwRequiredZen;
        BOOL m_bFindMixLuckItem;
        DWORD m_dwTotalItemValue;
        DWORD m_dwExcellentItemValue;
        DWORD m_dwEquipmentItemValue;
        DWORD m_dwWingItemValue;
        DWORD m_dwSetItemValue;
        DWORD m_iFirstItemLevel;
        int m_iFirstItemType;
        DWORD m_dwTotalNonJewelItemValue;
        BYTE m_byFirstItemSocketCount;
        BYTE m_byFirstItemSocketSeedID[MAX_SOCKETS];
        BYTE m_byFirstItemSocketSphereLv[MAX_SOCKETS];
        WORD m_wTotalCharmBonus;
        WORD m_wTotalChaosCharmCount;
        int m_iMixSourceTest[MAX_MIX_SOURCES];
        int m_iMostSimilarMixSourceTest[MAX_MIX_SOURCES];
        int m_iMixRateIter;
        MIXRATE_TOKEN* m_pMixRates;
    };

    class CMixRecipeMgr
    {
    public:
        CMixRecipeMgr() :m_iMixType(0), m_bIsMixInit(TRUE)
        {
            m_iMixSubType = 0;
            m_btPlusChaosRate = 0;
        }
        virtual ~CMixRecipeMgr() {}

        // Replaces every recipe with `recipes`.
        void SetRecipes(const MixRecipeTable& recipes);
        void SetMixType(int iMixType) { this->m_iMixType = iMixType; }
        int GetMixInventoryType();
        STORAGE_TYPE GetMixInventoryEquipmentIndex();
        void ResetMixItemInventory();
        void AddItemToMixItemInventory(ITEM* pItem);
        void CheckMixInventory();
        void SetMixSubType(int iMixSubType) { this->m_iMixSubType = iMixSubType; }
        int GetMixSubType() { return this->m_iMixSubType; }

        BOOL IsMixSource(ITEM* pItem)
        {
            m_MixRecipe[GetMixInventoryType()].CalcCharmBonusRate(m_MixItemInventory.GetNumMixItems(), m_MixItemInventory.GetMixItems());
            m_MixRecipe[GetMixInventoryType()].CalcChaosCharmCount(m_MixItemInventory.GetNumMixItems(), m_MixItemInventory.GetMixItems());
            return m_MixRecipe[GetMixInventoryType()].IsMixSource(pItem);
        }
        int CheckRecipe(int iNumMixItems, CMixItem* pMixItems)
        {
            return m_MixRecipe[GetMixInventoryType()].CheckRecipe(iNumMixItems, pMixItems);
        }
        int CheckRecipeSimilarity(int iNumMixItems, CMixItem* pMixItems)
        {
            return m_MixRecipe[GetMixInventoryType()].CheckRecipeSimilarity(iNumMixItems, pMixItems);
        }
        // Readiness, mix, rate and price come from the server's preview once it sent one (MixPreview).
        BOOL IsReadyToMix()
        {
            return GetMixOutcome().ready ? TRUE : FALSE;
        }
        // The client's recipe for the box, only while it is the mix the window confirms.
        MIX_RECIPE* GetCurRecipe();
        int GetSuccessRate()
        {
            return GetMixOutcome().successRate;
        }
        int GetReqiredZen()
        {
            return static_cast<int>(GetMixOutcome().price);
        }
        int GetCurMixID()
        {
            return GetMixOutcome().mixId;
        }
        BOOL GetCurRecipeName(wchar_t* pszNameOut, int iNameLine);
        BOOL GetCurRecipeDesc(wchar_t* pszDescOut, int iDescLine)
        {
            if (GetCurRecipe() == nullptr)
                return FALSE;
            return m_MixRecipe[GetMixInventoryType()].GetCurRecipeDesc(pszDescOut, iDescLine);
        }
        GameLogic::Items::MixPreview& GetPreview()
        {
            return m_Preview;
        }
        GameLogic::Items::MixOutcome GetMixOutcome();
        MIX_RECIPE* GetMostSimilarRecipe()
        {
            return m_MixRecipe[GetMixInventoryType()].GetMostSimilarRecipe();
        }
        BOOL GetMostSimilarRecipeName(wchar_t* pszNameOut, int iNameLine)
        {
            return m_MixRecipe[GetMixInventoryType()].GetMostSimilarRecipeName(pszNameOut, iNameLine);
        }
        BOOL GetRecipeAdvice(wchar_t* pszAdviceOut, int iAdivceLine)
        {
            return m_MixRecipe[GetMixInventoryType()].GetRecipeAdvice(pszAdviceOut, iAdivceLine);
        }
        int GetSourceName(int iItemNum, wchar_t* pszNameOut)
        {
            return m_MixRecipe[GetMixInventoryType()].GetSourceName(iItemNum, pszNameOut, m_MixItemInventory.GetNumMixItems(),
                m_MixItemInventory.GetMixItems());
        }
        void ClearCheckRecipeResult()
        {
            m_MixRecipe[GetMixInventoryType()].ClearCheckRecipeResult();
            SetMixType(0);
        }
        BOOL IsMixInit() { return m_bIsMixInit; }

        void SetPlusChaosRate(BYTE btPlusChaosRate) { m_btPlusChaosRate = btPlusChaosRate; }
        BYTE GetPlusChaosRate() { return m_btPlusChaosRate; }
        int GetFirstItemSocketCount() { return m_MixRecipe[GetMixInventoryType()].GetFirstItemSocketCount(); }
        int GetFirstItemSocketSeedID(int iIndex) { if (iIndex >= GetFirstItemSocketCount()) return SOCKET_EMPTY; else return m_MixRecipe[GetMixInventoryType()].GetFirstItemSocketSeedID(iIndex); }
        int GetFirstItemSocketShpereLv(int iIndex) { if (iIndex >= GetFirstItemSocketCount()) return 0; else return m_MixRecipe[GetMixInventoryType()].GetFirstItemSocketShpereLv(iIndex); }
        int GetSeedSphereID(int iOrder);

#ifdef LJH_MOD_CANNOT_USE_CHARMITEM_AND_CHAOSCHARMITEM_SIMULTANEOUSLY
        WORD GetTotalChaosCharmCount()
        {
            m_MixRecipe[GetMixInventoryType()].CalcChaosCharmCount(m_MixItemInventory.GetNumMixItems(), m_MixItemInventory.GetMixItems());
            return m_MixRecipe[GetMixInventoryType()].GetTotalChaosCharmCount();
        }
        WORD GetTotalCharmCount()
        {
            m_MixRecipe[GetMixInventoryType()].CalcCharmBonusRate(m_MixItemInventory.GetNumMixItems(), m_MixItemInventory.GetMixItems());
            return m_MixRecipe[GetMixInventoryType()].GetTotalCharmCount();
        }
#endif //LJH_MOD_CANNOT_USE_CHARMITEM_AND_CHAOSCHARMITEM_SIMULTANEOUSLY

    protected:
        CMixRecipes m_MixRecipe[MAX_MIX_TYPES];
        CMixItemInventory m_MixItemInventory;
        int m_iMixType;
        int m_iMixSubType;
        BOOL m_bIsMixInit;
        BYTE m_btPlusChaosRate;
        GameLogic::Items::MixPreview m_Preview;
    };
}

extern SEASON3A::CMixRecipeMgr g_MixRecipeMgr;

#endif	// _MIX_MGR_H_
