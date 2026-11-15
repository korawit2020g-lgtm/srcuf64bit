#ifndef EDITOR_ITEM_MIX_KEY_POLICY_H_
#define EDITOR_ITEM_MIX_KEY_POLICY_H_

#include "../Lib_Client/G-Logic/Global260CraftPolicy.h"

// Keep generic Add/Copy recipes outside the server's reserved Global260 keys.
namespace EditorItemMixKeyPolicy
{
    inline bool IsReserved(DWORD key)
    {
        return key>=Global260Craft::FIRST_RECIPE_KEY &&
            key<Global260Craft::FIRST_RECIPE_KEY+Global260Craft::RECIPE_COUNT;
    }

    inline bool MatchesResultKey(const ITEM_MIX& recipe,DWORD limit)
    {
        if(recipe.dwKey>=limit) return false;
        if(recipe.sResultItem.sNID.wMainID!=2800) return !IsReserved(recipe.dwKey);
        const WORD sub=recipe.sResultItem.sNID.wSubID;
        return sub<Global260Craft::RECIPE_COUNT && Global260Craft::IsCuratedSub(sub) &&
            recipe.dwKey==Global260Craft::FIRST_RECIPE_KEY+sub;
    }

    template <typename RecipeMap>
    DWORD FindFreeKey(const RecipeMap& recipes, DWORD limit)
    {
        for(DWORD key=0;key<limit;++key)
        {
            if(IsReserved(key)) continue;
            if(recipes.find(key)==recipes.end()) return key;
        }
        return UINT_MAX;
    }
}

#endif
