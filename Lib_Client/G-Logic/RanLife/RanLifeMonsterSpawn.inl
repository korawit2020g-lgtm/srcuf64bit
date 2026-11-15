// Included once by RanLifePopulationField.cpp after the server and mode headers.
// Only authoritative live monsters seed hunting deployments. Never advances a
// monster schedule, uses an NPC, or silently falls back to an entrance gate.
namespace RanLife
{
    bool IsMonsterSpawnMap(GLLandMan* land)
    {
        return land && land->GetNavi() && !land->IsInstantMap() &&
            !land->IsClubBattleZone() && !land->m_bGuidBattleMap &&
            !land->m_bClubDeathMatchMap && !land->m_bPVPFreePKMap &&
            !land->m_bPVPTyrannyMap && !land->m_bPVPSchoolWarsMap &&
            !land->m_bPVPCaptureTheFlagMap && !land->m_bPVPEmperiumMap;
    }

    namespace
    {
        bool MonsterSpawnEligible(PGLCROW mob, GLLandMan* land)
        {
            if (!mob || mob->m_pLandMan != land || !mob->m_dwRanLifeSerial ||
                !mob->m_pCrowData || mob->GetCrow() != CROW_MOB ||
                IsTrainingDummyNative(mob->m_pCrowData->sNativeID.wMainID,mob->m_pCrowData->sNativeID.wSubID) ||
                !mob->IsValidBody() || !mob->GetNowHP() || mob->IsIgnoreDamage() ||
                mob->m_pCrowData->m_emNPCType != EMNPC_TYPE_NORMAL ||
                (mob->m_pCrowData->m_sAction.m_dwActFlag & EMCROWACT_BOSS) ||
                mob->m_bNpcRecall) return false;
            const D3DXVECTOR3& at = mob->GetPosition();
            return Point(at.x,at.y,at.z).IsValid();
        }

        struct MonsterSpawnAnchor
        {
            DWORD id, serial;
            MonsterSpawnAnchor() : id(0), serial(0) {}
        };
    }

    bool ReadMonsterLevelProfile(GLLandMan* land, UInt32& minimum,
        UInt32& maximum, UInt32& average, UInt32& count)
    {
        minimum=maximum=average=count=0;
        if (!IsMonsterSpawnMap(land)) return false;
        UInt32 total=0;
        for (DWORD id=0; id<MAXCROW; ++id)
        {
            PGLCROW mob=land->GetCrow(id);
            if (!MonsterSpawnEligible(mob,land)) continue;
            const UInt32 level=mob->GetLevel();
            if (!level) continue;
            if (!count || level<minimum) minimum=level;
            if (!count || level>maximum) maximum=level;
            if (total <= 0xffffffffU-level) total+=level;
            ++count;
        }
        if (!count) return false;
        average=total/count;
        return true;
    }

    bool ResolveMonsterSpawn(GLGaeaServer& field, UInt32 mapID, UInt32 user,
        UInt32 radius, UInt32& seed, Point& position)
    {
        SNATIVEID requested;
        requested.dwID = mapID;
        GLLandMan* land = field.GetByMapID(requested);
        if (!ValidModeMap(mapID) || radius < 50 || radius > 300 ||
            !IsMonsterSpawnMap(land))
        {
            CConsoleMessage::GetInstance()->Write(
                "RanLife monster spawn denied: user=%u map=%u/%u reason=map-or-navmesh-unavailable-or-disallowed",
                user,requested.wMainID,requested.wSubID);
            return false;
        }

        // A bounded uniform reservoir scans the WHOLE map, not just the first
        // 64 nearby crows. Keep no raw pointers across placement callbacks.
        const UInt32 limit = 128;
        MonsterSpawnAnchor choices[limit];
        UInt32 count=0, seen=0;
        // Advance before combining identity: callers may already have XORed
        // the same identity into their seed, which must not cancel back out.
        NextSpawnRandom(seed);
        seed ^= user * 2654435761U ^ mapID;
        for (DWORD id=0; id<MAXCROW; ++id)
        {
            PGLCROW mob=land->GetCrow(id);
            if (!MonsterSpawnEligible(mob,land)) continue;
            ++seen;
            UInt32 slot = count < limit ? count++ : NextSpawnRandom(seed) % seen;
            if (slot >= limit) continue;
            choices[slot].id=id;
            choices[slot].serial=mob->m_dwRanLifeSerial;
        }
        if (!count)
        {
            CConsoleMessage::GetInstance()->Write(
                "RanLife monster spawn denied: user=%u map=%u/%u reason=no-live-monsters",
                user,requested.wMainID,requested.wSubID);
            return false;
        }
        for (UInt32 remaining=count; remaining>1; --remaining)
        {
            const UInt32 selected=NextSpawnRandom(seed) % remaining;
            const MonsterSpawnAnchor saved=choices[remaining-1];
            choices[remaining-1]=choices[selected]; choices[selected]=saved;
        }

        NavigationMesh* mesh=land->GetNavi();
        const float actorBody=float(GLCONST_CHAR::wBODYRADIUS);
        const float separation=actorBody*2.0f+2.0f > 12.0f ? actorBody*2.0f+2.0f : 12.0f;
        for (UInt32 attempt=0; attempt<limit; ++attempt)
        {
            const MonsterSpawnAnchor& selected=choices[attempt % count];
            PGLCROW mob=land->GetCrow(selected.id);
            if (!MonsterSpawnEligible(mob,land) ||
                mob->m_dwRanLifeSerial != selected.serial) continue;
            const D3DXVECTOR3 anchor=mob->GetPosition();
            const DWORD anchorCell=mesh->FindClosestCell(anchor);
            if (!mesh->GetCell(anchorCell)) continue;
            const float inner=float(mob->GetBodyRadius())+actorBody+8.0f;
            const float outer=float(radius)*0.6f < 80.0f ? float(radius)*0.6f : 80.0f;
            if (inner > outer) continue;
            const float angle=float(NextSpawnRandom(seed) >> 16) * (6.28318530718f/65536.0f);
            const float distance=inner+(outer-inner)*float(NextSpawnRandom(seed) >> 16)/65536.0f;
            const D3DXVECTOR3 candidate(anchor.x+float(cos(angle))*distance,
                anchor.y,anchor.z+float(sin(angle))*distance);
            if (!Point(candidate.x,candidate.y,candidate.z).IsValid()) continue;
            D3DXVECTOR3 ground(0,0,0);
            D3DXVECTOR3 upper=candidate+D3DXVECTOR3(0,15,0);
            D3DXVECTOR3 lower=candidate-D3DXVECTOR3(0,15,0);
            DWORD cell=0;
            BOOL hit=FALSE;
            mesh->IsCollision(upper,lower,ground,cell,hit);
            if (!hit || !mesh->GetCell(cell) ||
                !Point(ground.x,ground.y,ground.z).IsValid() ||
                fabs(ground.y-anchor.y)>8.0f ||
                !mesh->LineOfSightTest(anchorCell,anchor,cell,ground) ||
                land->IsLayerSimpleCollision(anchor,ground)) continue;
            // Collision projection must remain near the selected living mob,
            // not snap to another floor or a distant disconnected cell.
            const D3DXVECTOR3 fromMob=ground-anchor;
            const float horizontal=fromMob.x*fromMob.x+fromMob.z*fromMob.z;
            if (D3DXVec3LengthSq(&fromMob) > float(radius)*float(radius) ||
                horizontal < inner*inner) continue;
            bool occupied=false;
            for (DWORD slot=0; slot<field.GetMaxClient(); ++slot)
            {
                PGLCHAR other=field.GetChar(slot);
                if (!other || other->m_sMapID != requested ||
                    (other->IsRanLifePersistent() && other->m_dwCharID == user)) continue;
                const D3DXVECTOR3 delta=other->GetPosition()-ground;
                if (D3DXVec3LengthSq(&delta) < separation*separation) { occupied=true; break; }
            }
            if (occupied) continue;
            mob=land->GetCrow(selected.id);
            if (!MonsterSpawnEligible(mob,land) ||
                mob->m_dwRanLifeSerial != selected.serial) continue;
            position=Point(ground.x,ground.y,ground.z);
            int mapX=0,mapY=0;
            land->GetMapAxisInfo().Convert2MapPos(ground.x,ground.z,mapX,mapY);
            CConsoleMessage::GetInstance()->Write(
                "RanLife monster placement: user=%u map=%u/%u mob=%u serial=%u minimap=%d/%d pos=(%.1f,%.1f,%.1f) attempt=%u",
                user,requested.wMainID,requested.wSubID,selected.id,selected.serial,
                mapX,mapY,ground.x,ground.y,ground.z,attempt);
            return true;
        }
        CConsoleMessage::GetInstance()->Write(
            "RanLife monster spawn denied: user=%u map=%u/%u reason=no-free-monster-position attempts=%u live=%u",
            user,requested.wMainID,requested.wSubID,limit,seen);
        return false;
    }
}
