#ifndef DXCREATEPREVIEWCOSTUME_H_
#define DXCREATEPREVIEWCOSTUME_H_

#include "./DxCreatePreview.h"
#include "./G-Logic/GLItemDef.h"

namespace CREATE_PREVIEW
{
    // Classic school scenes have male swordsman/brawler and female archer/shaman.
    // Borrow only from the selected sex, not necessarily its class station.
    inline PLANDSKINOBJ FindCostumeActor( DxLandMan& land, WORD school, EMCHARINDEX index )
    {
        int primary = 0, fallback = 0;
        switch ( index )
        {
        case GLCI_BRAWLER_M: case GLCI_SWORDSMAN_M:
        case GLCI_ARCHER_M: case GLCI_SHAMAN_M:
            primary = 1; fallback = 4; break;
        case GLCI_BRAWLER_W: case GLCI_SWORDSMAN_W:
        case GLCI_ARCHER_W: case GLCI_SHAMAN_W:
            primary = 2; fallback = 3; break;
        default: return NULL; // Preserve other classes' existing outfits.
        }
        PLANDSKINOBJ actor = FindActor(land, school, primary);
        if ( actor && actor->m_pSkinCharData ) return actor;
        actor = FindActor(land, school, fallback);
        return (actor && actor->m_pSkinCharData) ? actor : NULL;
    }

    inline bool IsCostumeSlot( EMSLOT slot )
    {
        return slot == SLOT_UPPER || slot == SLOT_LOWER ||
            slot == SLOT_HAND || slot == SLOT_FOOT;
    }

    // Rendering only: never modify item IDs, shared CHF data, face, hair or weapons.
    // A false result lets the caller keep its normal starter-equipment fallback.
    inline bool ApplyCostumePiece( DxSkinChar& skin, DxSkinCharData* costume,
        EMSLOT slot, LPDIRECT3DDEVICEQ device )
    {
        if ( !costume || !device || !IsCostumeSlot(slot) ) return false;
        const EMPIECECHAR type = SLOT_2_PIECE(slot);
        PDXSKINPIECE piece = costume->GetPiece(type);
        if ( !piece || piece->m_emType != type || !piece->m_szFileName ||
            !piece->m_szFileName[0] || !piece->m_szSkeleton ||
            !piece->m_szSkeleton[0] || !skin.GetSkeletonName() ||
            !skin.GetSkeletonName()[0] ||
            _stricmp(piece->m_szSkeleton, skin.GetSkeletonName()) ) return false;

        PDXCHARPART current = skin.GetPiece(type);
        const char* currentFile = current ? current->GetFileName() : NULL;
        // Starter gear can reference the same CPS but carry item dye/effects.
        // Normal item rendering sets both dye flags; reset it once, not each frame.
        const bool customized = current && (current->GetUseColor1() ||
            current->GetUseColor2() || current->GetGrindLevel() != 0);
        if ( !currentFile || _stricmp(currentFile, piece->m_szFileName) || customized )
        {
            // Bone names above are checked case-insensitively: shipped CPS uses
            // b_m.X/b_w.X while CHF uses b_m.x/b_w.x. Do not use FG_BONEFILE_CHECK.
            if ( skin.SetPiece(piece->m_szFileName, device) != S_OK ) return false;
        }

        // The scene outfit has no starter-item dye, enhancement or item self effect.
        const EMPIECECHAR upgrade = SLOT_2_UPGRADEPIECE(slot);
        if ( upgrade != PIECE_SIZE ) skin.ResetPiece(upgrade);
        return true;
    }
}

#endif
