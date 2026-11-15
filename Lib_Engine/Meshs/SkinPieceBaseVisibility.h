#ifndef RAN_REFRESH_SKIN_PIECE_BASE_VISIBILITY_H
#define RAN_REFRESH_SKIN_PIECE_BASE_VISIBILITY_H

// Saved DxSkinPiece::m_dwFlag: bit 0 is the existing shadow option.
// Bit 1 explicitly hides only the base mesh, not its linked effects/traces.
// Do not confuse this with the separately accumulated effect m_dwFlags.
namespace SkinPieceBaseVisibility
{
    const unsigned long HIDDEN_BASE = 0x00002;
    inline bool SameName(const char* name, const char* expected)
    {
        while (*name && *expected)
        {
            char value = *name++;
            if (value >= 'A' && value <= 'Z') value += 'a' - 'A';
            if (value != *expected++) return false;
        }
        return !*name && !*expected;
    }

    inline bool Hidden(unsigned long savedPieceFlags, const char* pieceFile)
    {
        if (!(savedPieceFlags & HIDDEN_BASE) || !pieceFile) return false;
        // Scope the option to inspected aura bases; foreign/legacy assets
        // may already contain unrecognized flag bits and must stay unchanged.
        const char* name = pieceFile;
        for (const char* p = pieceFile; *p; ++p)
            if (*p == '\\' || *p == '/') name = p + 1;
        return SameName(name, "jv_ran_aura53.aps") ||
               SameName(name, "ryg_eff_zgmhq.aps");
    }
}

#endif
