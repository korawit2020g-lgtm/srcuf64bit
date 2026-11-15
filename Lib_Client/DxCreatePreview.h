#ifndef DXCREATEPREVIEW_H_
#define DXCREATEPREVIEW_H_

#include "./G-Logic/GLCharDefine.h"
#include "../Lib_Engine/DxOctree/DxLandMan.h"
#include <string.h>

// The school WLDs contain four display actors, not eight playable classes.
// Both genders share a station; the live actor supplies the actual selected class.
namespace CREATE_PREVIEW
{
    inline int Station( EMCHARINDEX emClass )
    {
        switch ( emClass )
        {
        case GLCI_SWORDSMAN_M: case GLCI_SWORDSMAN_W: return 1;
        case GLCI_ARCHER_M:    case GLCI_ARCHER_W:    return 2;
        case GLCI_SHAMAN_M:    case GLCI_SHAMAN_W:    return 3;
        case GLCI_BRAWLER_M:   case GLCI_BRAWLER_W:   return 4;
        default: return 0;
        }
    }

    inline char* Camera( EMCHARINDEX emClass )
    {
        switch ( Station(emClass) )
        {
        case 1: return "01";
        case 2: return "02";
        case 3: return "03";
        case 4: return "04";
        default: return "01";
        }
    }

    inline const char* ActorFile( WORD wSchool, int nStation )
    {
        static const char* files[3][4] = {
            { "s01_01.chf", "s01_02.chf", "s01_03.chf", "s01_04.chf" },
            { "s02_01.chf", "s02_02.chf", "s02_03.chf", "s02_04.chf" },
            { "s03_01.chf", "s03_02.chf", "s03_03.chf", "s03_04.chf" }
        };
        if ( wSchool >= 3 || nStation < 1 || nStation > 4 ) return NULL;
        return files[wSchool][nStation-1];
    }

    inline PLANDSKINOBJ FindActor( DxLandMan& land, WORD wSchool, int nStation )
    {
        const char* expected = ActorFile( wSchool, nStation );
        if ( !expected ) return NULL;
        for ( PLANDSKINOBJ actor = land.GetLandSkinObjList(); actor; actor = actor->m_pNext )
        {
            const char* name = actor->m_szFileName;
            const char* slash = strrchr( name, '\\' );
            if ( slash ) name = slash + 1;
            slash = strrchr( name, '/' );
            if ( slash ) name = slash + 1;
            if ( !_stricmp(name, expected) ) return actor;
        }
        return NULL;
    }

    // Rendering only: restore exact original flags, including on an early return.
    // No WLD edits, deleted actors, engine-wide flags, or scene shadow filtering.
    class ScopedHideAuthoredActors
    {
        PLANDSKINOBJ m_Actors[4];
        BOOL m_WasVisible[4];
        ScopedHideAuthoredActors( const ScopedHideAuthoredActors& );
        ScopedHideAuthoredActors& operator=( const ScopedHideAuthoredActors& );
    public:
        ScopedHideAuthoredActors( DxLandMan& land, WORD wSchool, bool bHide )
        {
            for ( int i=0; i<4; ++i )
            {
                m_Actors[i] = bHide ? FindActor(land, wSchool, i+1) : NULL;
                m_WasVisible[i] = FALSE;
                if ( m_Actors[i] )
                {
                    m_WasVisible[i] = m_Actors[i]->m_bRender;
                    m_Actors[i]->m_bRender = FALSE;
                }
            }
        }
        ~ScopedHideAuthoredActors()
        {
            for ( int i=0; i<4; ++i )
                if ( m_Actors[i] ) m_Actors[i]->m_bRender = m_WasVisible[i];
        }
    };
}

#endif
