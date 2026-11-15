#ifndef PRODUCT_WINDOW_CATEGORY_FILTER_H_
#define PRODUCT_WINDOW_CATEGORY_FILTER_H_

// The selected tab is zero for All, otherwise one plus the base PRODUCT_TYPE.
// Existing weapon subcategories in comment.ini: 12 sword, 13 bow, 14 wand,
// 15 gauntlets and 20 Gunner. Category 16 remains pets and must not enter the weapon tab.
namespace ProductWindowCategoryFilter
{
    inline bool Matches(unsigned selectedTab, unsigned recipeCategory)
    {
        if(selectedTab==0) return true;
        if(selectedTab==6)
            return recipeCategory==5 || (recipeCategory>=12 && recipeCategory<=15) || recipeCategory==20;
        return recipeCategory==selectedTab-1;
    }
}

#endif
