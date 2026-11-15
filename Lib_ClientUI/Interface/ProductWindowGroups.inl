#include "ProductWindowCategoryFilter.h"

// Presentation-only groups. Recipe keys and server-side crafting remain unchanged.
// Group membership comes exclusively from ITEM_MIX::wCategory in ItemMix.ims.
void CProductWindowList::LoadData(WORD category, WORD filter)
{
    m_groupCategory=category;
    DWORD previous=m_dwSelectedData;
    ClearData();
    ITEMMIX_VEC recipes;
    ITEMMIX_KEYMAP& source=GLItemMixMan::GetInstance().m_mapKeyProduct;
    for(ITEMMIX_KEYMAP_ITER it=source.begin();it!=source.end();++it)
        if(ProductWindowCategoryFilter::Matches(category,it->second.wCategory)) recipes.push_back(it->second);
    std::sort(recipes.begin(),recipes.end());
    std::map<int,ITEMMIX_VEC> groups;
    for(size_t i=0;i<recipes.size();++i) {
        if(!GLItemMan::GetInstance().GetItem(recipes[i].sResultItem.sNID)) continue;
        int group=recipes[i].wCategory<PRODUCT_TYPE_SIZE ? recipes[i].wCategory : PRODUCT_TYPE_ETC;
        groups[group].push_back(recipes[i]);
    }
    int first=-1;
    for(std::map<int,ITEMMIX_VEC>::iterator g=groups.begin();g!=groups.end();++g) {
        CString name=g->first<PRODUCT_TYPE_SIZE ? COMMENT::PRODUCT_TYPE_NAME[g->first].c_str() : "Other";
        name.Replace("\r"," "); name.Replace("\n"," ");
        if(name.GetLength()>32) name=name.Left(32);
        CString title; title.Format("%s (%u)",name.GetString(),(UINT)g->second.size());
        int row=m_pListTextBox->AddText(title,NS_UITEXTCOLOR::WHITE);
        // Reuse the existing tree-node textures instead of font-dependent glyphs.
        m_pListTextBox->SetTextImage(row,m_closedGroups[g->first]
            ? "BASIC_TREE_LABEL_BUTTON" : "BASIC_TREE_LABEL_BUTTON_F");
        m_headerRows[row]=g->first;
        if(m_closedGroups[g->first]) continue;
        for(size_t j=0;j<g->second.size();++j) {
            const ITEM_MIX& recipe=g->second[j];
            SITEM* item=GLItemMan::GetInstance().GetItem(recipe.sResultItem.sNID);
            int line=m_pListTextBox->AddText(item->GetName(),COMMENT::ITEMCOLOR[item->sBasicOp.emLevel]);
            m_pListTextBox->SetTextImage(line,"RAN_PRODUCT_WINDOW_TYPE_STATUS_NOTHING");
            m_pListTextBox->SetTextData(line,recipe.dwKey);
            if(first<0) first=line;
            if(recipe.dwKey==previous) m_nSelectIndex=line;
        }
    }
    if(m_nSelectIndex<0) m_nSelectIndex=first;
    if(m_nSelectIndex>=0) {
        m_pListTextBox->SetSelectPos(m_nSelectIndex);
        m_dwSelectedData=m_pListTextBox->GetTextData(m_nSelectIndex);
        m_strSelectedText=m_pListTextBox->GetText(m_nSelectIndex);
    }
    m_pListScrollBar->GetThumbFrame()->SetPercent(0.0f);
    m_pListTextBox->SetCurLine(0);
}
