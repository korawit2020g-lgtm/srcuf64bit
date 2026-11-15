#include "stdafx.h"
#include <vector>
#include "../GLGaeaServer.h"
#include "RanLifeTownField.h"
#include "RanLifeGMEvent.h"
#include "RanLifeHunterProgression.h"
#include "../GLContrlCharJoinMsg.h"
#include "../GLContrlPcMsg.h"
#include "../GLContrlInvenMsg.h"
#include "../GLContrlSkillMsg.h"
#include "../GLContrlQuestMsg.h"
#include "../GLContrlNpcMsg.h"
#include "../GLContrlPrivateMarket.h"
#include "../GLQuest.h"
#include "../GLQuestMan.h"
#include "../stl_Func.h"
#include "../../NpcTalk/NpcTalk.h"
#include "RanLifeCommerceField.inl"
// Private AI state version 1 requires the matching Agent/Field server pair.
#include "RanLifeHunterStateField.inl"
#include "RanLifeSupplyField.inl"
#include "RanLifeHunterBuildField.inl"
#include "RanLifeConsumableField.inl"
#include "RanLifePotionServiceField.inl"
#include "RanLifePartyBuffField.h"
#include "RanLifeMobSkillCastField.h"
#include "RanLifeHunterLootField.inl"
#include "RanLifeSupplySaleField.inl"

namespace
{
    const DWORD RANLIFE_MAINTENANCE_INTERVAL = 100;
    const DWORD RANLIFE_MAINTENANCE_ACTOR_BUDGET = 16;
    const DWORD RANLIFE_MAINTENANCE_SLOT_BUDGET = 128;
    const DWORD RANLIFE_MAINTENANCE_IDLE_DELAY = 500;
    const DWORD RANLIFE_MAINTENANCE_ACTION_DELAY = 250;
    const DWORD RANLIFE_MAINTENANCE_REVIVE_DELAY = 1000;
    const DWORD RANLIFE_QUEST_RETRY_DELAY = 30000;
    const DWORD RANLIFE_MARKET_RETRY_DELAY = 600000;
    const DWORD RANLIFE_MARKET_OPEN_TIME = 120000;
    const DWORD RANLIFE_PICKUP_NODE_BUDGET = 16;
    const DWORD RANLIFE_PICKUP_CANDIDATE_BUDGET = 32;
    const DWORD RANLIFE_NEARBY_NPC_BUDGET = 16;
    const DWORD RANLIFE_NPC_TALK_BUDGET = 256;
    const DWORD RANLIFE_POTION_RESERVE = 10;
    const DWORD RANLIFE_TACTICAL_CYCLE = 10000;
    const DWORD RANLIFE_TACTICAL_REACTION_MIN = 220;
    const DWORD RANLIFE_TACTICAL_REACTION_SPAN = 280;
    const float RANLIFE_TACTICAL_SIGHT_SQ = 700.0f * 700.0f;
    const float RANLIFE_TACTICAL_FORCE_SQ = 500.0f * 500.0f;

    enum ERANLIFE_MAINTENANCE_PHASE
    {
        RANLIFE_PHASE_LEVEL_UP = 0,
        RANLIFE_PHASE_ALLOCATE_STATS,
        RANLIFE_PHASE_AUTO_LEARN_SKILL,
        RANLIFE_PHASE_PICKUP_MONEY,
        RANLIFE_PHASE_PICKUP_ITEM,
        RANLIFE_PHASE_LEARN_SKILL,
        RANLIFE_PHASE_UPGRADE_SKILL,
        RANLIFE_PHASE_OPEN_BOX,
        RANLIFE_PHASE_EQUIP_UPGRADE,
        RANLIFE_PHASE_ACCEPT_QUEST,
        RANLIFE_PHASE_PROGRESS_QUEST,
        RANLIFE_PHASE_COMPLETE_QUEST,
        RANLIFE_PHASE_BUY_POTION,
        RANLIFE_PHASE_SELL_JUNK,
        RANLIFE_PHASE_PRIVATE_MARKET,
        RANLIFE_PHASE_SIZE
    };

    struct SRANLIFE_MAINTENANCE_STATE
    {
        DWORD charID;
        DWORD nextActionTick;
        DWORD nextQuestTick;
        DWORD nextMarketTick;
        DWORD marketUntilTick;
        DWORD huntRadius;
        DWORD tacticalTarget;
        DWORD enemySkillSeenTick;
        DWORD tacticalActions;
        BYTE phase;

        SRANLIFE_MAINTENANCE_STATE ()
            : charID(0)
            , nextActionTick(0)
            , nextQuestTick(0)
            , nextMarketTick(0)
            , marketUntilTick(0)
            , huntRadius(150)
            , tacticalTarget(GAEAID_NULL)
            , enemySkillSeenTick(0)
            , tacticalActions(0)
            , phase(RANLIFE_PHASE_PICKUP_MONEY)
        {
        }

        void Reset ( DWORD value )
        {
            charID = value;
            nextActionTick = 0;
            nextQuestTick = GetTickCount() + (value % RANLIFE_QUEST_RETRY_DELAY);
            nextMarketTick = GetTickCount() + (value % 60000);
            marketUntilTick = 0;
            huntRadius = 150;
            tacticalTarget = GAEAID_NULL;
            enemySkillSeenTick = 0;
            tacticalActions = 0;
            phase = RANLIFE_PHASE_PICKUP_MONEY;
        }
    };

    bool IsTickReady ( DWORD now, DWORD deadline )
    {
        return (LONG)(now - deadline) >= 0;
    }

    bool IsBelowPercent ( WORD current, WORD maximum, DWORD percent )
    {
        if (!maximum || current >= maximum) return false;
        return DWORD(current) * 100 <= DWORD(maximum) * percent;
    }

    bool DrugRestoresHP ( EMITEM_DRUG drug )
    {
        return drug == ITEM_DRUG_HP || drug == ITEM_DRUG_HP_MP ||
            drug == ITEM_DRUG_HP_MP_SP || drug == ITEM_DRUG_HP_CURE ||
            drug == ITEM_DRUG_HP_MP_SP_CURE;
    }

    void AddStarterBox ( std::vector<SNATIVEID>& boxes, const SNATIVEID& id )
    {
        if (id == SNATIVEID(false) || boxes.size() >= 128) return;
        for (size_t i=0; i<boxes.size(); ++i) if (boxes[i] == id) return;
        SITEM* item = GLItemMan::GetInstance().GetItem(id);
        if (item && (item->sBasicOp.emItemType == ITEM_BOX ||
            item->sBasicOp.emItemType == ITEM_RANDOMITEM)) boxes.push_back(id);
    }

    bool IsStarterBox ( const SNATIVEID& id )
    {
        static std::vector<SNATIVEID> boxes;
        static bool built = false;
        if (!built)
        {
            built = true;
            AddStarterBox(boxes, SNATIVEID(110,80));
            AddStarterBox(boxes, SNATIVEID(119,46));
            // Explicit job-box grants may also come from a separate reward system.
            // Job compatibility is read from their contents, not from ID order.
            AddStarterBox(boxes, SNATIVEID(110,101));
            AddStarterBox(boxes, SNATIVEID(110,102));
            AddStarterBox(boxes, SNATIVEID(110,103));
            AddStarterBox(boxes, SNATIVEID(110,104));
            // Job boxes may be granted separately by the class/school creator
            // rather than nested inside either supplied root. Read that same
            // starter inventory, not arbitrary boxes from a player's bag.
            const EMCHARINDEX profiles[] = { GLCI_BRAWLER_M, GLCI_BRAWLER_W,
                GLCI_SWORDSMAN_M, GLCI_SWORDSMAN_W, GLCI_ARCHER_M, GLCI_ARCHER_W,
                GLCI_SHAMAN_M, GLCI_SHAMAN_W };
            for (WORD school=0; school<GLSCHOOL_NUM; ++school)
            for (int profile=0; profile<8; ++profile)
            {
                if (!GLCONST_CHAR::VAID_CHAR_DATA2(school, profiles[profile])) continue;
                SCHARDATA2& defaults = GLCONST_CHAR::GET_CHAR_DATA2(school, profiles[profile]);
                GLInventory::CELL_MAP* items = defaults.m_cInventory.GetItemList();
                for (GLInventory::CELL_MAP_ITER it=items->begin(); it!=items->end(); ++it)
                    if (it->second) AddStarterBox(boxes, it->second->sItemCustom.sNativeID);
            }
            // Discover nested job boxes from the loaded item data. Deduplication
            // and a hard cap also stop cyclic or malformed reward graphs.
            for (size_t index=0; index<boxes.size(); ++index)
            {
                SITEM* item = GLItemMan::GetInstance().GetItem(boxes[index]);
                if (!item) continue;
                if (item->sBasicOp.emItemType == ITEM_BOX)
                    for (int i=0; i<ITEM::SBOX::ITEM_SIZE; ++i)
                        AddStarterBox(boxes, item->sBox.sITEMS[i].nidITEM);
                else
                    for (size_t i=0; i<item->sRandomBox.vecBOX.size(); ++i)
                        AddStarterBox(boxes, item->sRandomBox.vecBOX[i].nidITEM);
            }
            CConsoleMessage::GetInstance()->Write(
                "RanLife starter boxes: roots=110_80,119_46,110_101,110_102,110_103,110_104 class-defaults=1 discovered=%u",
                (DWORD)boxes.size());
        }
        for (size_t i=0; i<boxes.size(); ++i) if (boxes[i] == id) return true;
        return false;
    }

    int StarterRewardScore ( GLChar& actor, const SNATIVEID& id, DWORD& budget, DWORD depth )
    {
        if (!budget || depth >= 8) return 0;
        --budget;
        SITEM* item = GLItemMan::GetInstance().GetItem(id);
        if (!item) return 0;
        const bool equipment = item->sBasicOp.emItemType == ITEM_SUIT;
        if (!actor.SIMPLE_CHECK_ITEM(id)) return equipment ? -1 : 0;
        if (equipment) return item->sSuitOp.emSuit == SUIT_HANDHELD ? 100 : 50;
        if (item->sBasicOp.emItemType != ITEM_BOX &&
            item->sBasicOp.emItemType != ITEM_RANDOMITEM) return 1;

        int best = 0;
        bool hasEquipment = false;
        const size_t count = item->sBasicOp.emItemType == ITEM_BOX ?
            ITEM::SBOX::ITEM_SIZE : item->sRandomBox.vecBOX.size();
        for (size_t i=0; i<count && budget; ++i)
        {
            const SNATIVEID reward = item->sBasicOp.emItemType == ITEM_BOX ?
                item->sBox.sITEMS[i].nidITEM : item->sRandomBox.vecBOX[i].nidITEM;
            const int score = StarterRewardScore(actor, reward, budget, depth+1);
            if (score < 0 || score >= 50) hasEquipment = true;
            if (score > best) best = score;
        }
        // Job boxes sometimes have unrestricted container metadata. Inspect
        // the actual equipment inside instead of selecting the first box.
        return hasEquipment && best < 50 ? -1 : best;
    }

    bool TryOpenInventoryBox ( GLChar& actor )
    {
        if (actor.VALID_HOLD_ITEM() || actor.m_sCONFTING.IsCONFRONTING() ||
            actor.m_actorMove.PathIsActive() || actor.IsACTION(GLAT_ATTACK) ||
            actor.IsACTION(GLAT_SKILL) || !actor.IsACTION(GLAT_IDLE))
            return false;

        GLInventory::CELL_MAP* items = actor.m_cInventory.GetItemList();
        GLInventory::CELL_MAP_ITER current = items->begin();
        const GLInventory::CELL_MAP_ITER end = items->end();
        for (; current != end; ++current)
        {
            SINVENITEM* inventoryItem = current->second;
            if (!inventoryItem) continue;
            SITEM* item = GLItemMan::GetInstance().GetItem(
                inventoryItem->sItemCustom.sNativeID);
            if (!item || !IsStarterBox(inventoryItem->sItemCustom.sNativeID) ||
                !actor.SIMPLE_CHECK_ITEM(item->sBasicOp.sNativeID))
                continue;
            DWORD boxBudget = 64;
            if (StarterRewardScore(actor, item->sBasicOp.sNativeID, boxBudget, 0) <= 0)
                continue;

            if (item->sBasicOp.emItemType == ITEM_RANDOMITEM)
            {
                if (!item->sRandomBox.VALID() || !inventoryItem->sItemCustom.wTurnNum) continue;
                GLMSG::SNET_INVEN_RANDOMBOXOPEN randomRequest;
                randomRequest.wPosX = inventoryItem->wPosX;
                randomRequest.wPosY = inventoryItem->wPosY;
                const WORD count = inventoryItem->sItemCustom.wTurnNum;
                const SNATIVEID id = inventoryItem->sItemCustom.sNativeID;
                actor.MsgProcess((NET_MSG_GENERIC*)&randomRequest);
                SINVENITEM* after = actor.m_cInventory.FindPosItem(
                    randomRequest.wPosX, randomRequest.wPosY);
                return !after || after->sItemCustom.sNativeID != id ||
                    after->sItemCustom.wTurnNum < count;
            }
            if (!item->sBox.VALID()) continue;

            GLMSG::SNET_INVEN_BOXOPEN request;
            request.wPosX = inventoryItem->wPosX;
            request.wPosY = inventoryItem->wPosY;
            if (item->sBox.m_bSelect)
            {
                WORD selected = 0;
                while (selected < item->sBox.m_nMaxSelect)
                {
                    int bestIndex = -1, bestScore = 0;
                    for (int i=0; i<ITEM::SBOX::ITEM_SIZE; ++i)
                    {
                        if (request.bSelect[i]) continue;
                        DWORD budget = 64;
                        const int score = StarterRewardScore(actor,
                            item->sBox.sITEMS[i].nidITEM, budget, 0);
                        if (score <= bestScore) continue;
                        bestIndex = i; bestScore = score;
                    }
                    if (bestIndex < 0) break;
                    request.bSelect[bestIndex] = TRUE;
                    ++selected;
                }
                if (selected != item->sBox.m_nMaxSelect) continue;
            }

            const WORD oldX = inventoryItem->wPosX;
            const WORD oldY = inventoryItem->wPosY;
            const SNATIVEID oldID = inventoryItem->sItemCustom.sNativeID;
            const WORD oldCount = inventoryItem->sItemCustom.wTurnNum;
            actor.MsgProcess((NET_MSG_GENERIC*)&request);
            SINVENITEM* after = actor.m_cInventory.FindPosItem(oldX, oldY);
            return !after || after->sItemCustom.sNativeID != oldID ||
                after->sItemCustom.wTurnNum < oldCount;
        }
        return false;
    }

    float DistanceSquared ( const D3DXVECTOR3& lhs, const D3DXVECTOR3& rhs )
    {
        const float x = lhs.x - rhs.x;
        const float y = lhs.y - rhs.y;
        const float z = lhs.z - rhs.z;
        return x*x + y*y + z*z;
    }

    enum ERANLIFE_TACTICAL_ROLE
    {
        RANLIFE_ROLE_LEADER = 0,
        RANLIFE_ROLE_VANGUARD,
        RANLIFE_ROLE_CONTROLLER,
        RANLIFE_ROLE_STRIKER,
        RANLIFE_ROLE_SUPPORT,
        RANLIFE_ROLE_BAIT
    };

    enum ERANLIFE_TACTICAL_PHASE
    {
        RANLIFE_TACTICAL_REGROUP = 0,
        RANLIFE_TACTICAL_FEINT,
        RANLIFE_TACTICAL_COMMIT,
        RANLIFE_TACTICAL_DISENGAGE
    };

    bool IsTacticalEventMap ( const GLChar& actor )
    {
        return actor.m_pLandMan &&
            (actor.m_pLandMan->m_bPVPTyrannyMap ||
             actor.m_pLandMan->m_bPVPSchoolWarsMap ||
             actor.m_pLandMan->m_bPVPCaptureTheFlagMap ||
             actor.m_pLandMan->m_bPVPEmperiumMap);
    }

    bool IsSameTacticalTeam ( const GLChar& lhs, const GLChar& rhs )
    {
        if (!lhs.m_pLandMan || lhs.m_pLandMan != rhs.m_pLandMan) return false;
        if (lhs.m_pLandMan->m_bPVPSchoolWarsMap)
            return lhs.m_wSchool == rhs.m_wSchool;
        if (lhs.m_pLandMan->m_bPVPCaptureTheFlagMap)
            return lhs.m_wCaptureTheFlagTeam == rhs.m_wCaptureTheFlagTeam;
        if (lhs.m_pLandMan->m_bPVPTyrannyMap ||
            lhs.m_pLandMan->m_bPVPEmperiumMap)
            return lhs.m_dwGuild != CLUB_NULL && lhs.m_dwGuild == rhs.m_dwGuild;
        return false;
    }

    bool IsReadyTacticalCharacter ( const GLChar& actor )
    {
        return actor.m_pLandMan && actor.IsSTATE(EM_GETVA_AFTER) &&
            !actor.IsSTATE(EM_REQ_LOGOUT) && !actor.IsSTATE(EM_ACT_DIE) &&
            actor.IsValidBody() && actor.m_sHP.wNow > 0;
    }

    PGLCHAR FindTacticalLeader ( GLGaeaServer& field, GLChar& actor )
    {
        PGLCHAR leader = &actor;
        for (DWORD slot=0; slot<field.GetMaxClient(); ++slot)
        {
            PGLCHAR candidate = field.GetChar(slot);
            if (!candidate || !candidate->IsRanLifePersistent() ||
                !IsReadyTacticalCharacter(*candidate) ||
                !IsSameTacticalTeam(actor, *candidate)) continue;
            if (candidate->m_wLevel > leader->m_wLevel ||
                (candidate->m_wLevel == leader->m_wLevel &&
                 candidate->m_sHP.wMax > leader->m_sHP.wMax) ||
                (candidate->m_wLevel == leader->m_wLevel &&
                 candidate->m_sHP.wMax == leader->m_sHP.wMax &&
                 candidate->m_ExpSkills.size() > leader->m_ExpSkills.size()) ||
                (candidate->m_wLevel == leader->m_wLevel &&
                 candidate->m_sHP.wMax == leader->m_sHP.wMax &&
                 candidate->m_ExpSkills.size() == leader->m_ExpSkills.size() &&
                 candidate->m_dwCharID < leader->m_dwCharID))
                leader = candidate;
        }
        return leader;
    }

    PGLCHAR FindTacticalTarget ( GLGaeaServer& field, GLChar& leader )
    {
        PGLCHAR selected = NULL;
        float selectedScore = 3.4e38f;
        for (DWORD slot=0; slot<field.GetMaxClient(); ++slot)
        {
            PGLCHAR candidate = field.GetChar(slot);
            if (!candidate || candidate == &leader ||
                candidate->m_pLandMan != leader.m_pLandMan ||
                !IsReadyTacticalCharacter(*candidate) ||
                !leader.IsReActionable(candidate, true)) continue;
            const float distance = DistanceSquared(leader.m_vPos, candidate->m_vPos);
            if (distance > RANLIFE_TACTICAL_SIGHT_SQ) continue;
            const float hpRatio = candidate->m_sHP.wMax ?
                float(candidate->m_sHP.wNow) / candidate->m_sHP.wMax : 1.0f;
            // A shared target is chosen from the leader's view. Low-health
            // opponents are focused, but extreme travel still loses priority.
            const float score = distance + hpRatio * 9000.0f +
                float(candidate->m_wLevel) * 3.0f;
            if (!selected || score < selectedScore ||
                (score == selectedScore && candidate->m_dwCharID < selected->m_dwCharID))
            {
                selected = candidate;
                selectedScore = score;
            }
        }
        return selected;
    }

    void ReadTacticalForce ( GLGaeaServer& field, GLChar& leader,
        DWORD& allies, DWORD& enemies, DWORD& allyHealth, DWORD& enemyHealth )
    {
        allies = enemies = allyHealth = enemyHealth = 0;
        for (DWORD slot=0; slot<field.GetMaxClient(); ++slot)
        {
            PGLCHAR candidate = field.GetChar(slot);
            if (!candidate || candidate->m_pLandMan != leader.m_pLandMan ||
                !IsReadyTacticalCharacter(*candidate) ||
                DistanceSquared(leader.m_vPos, candidate->m_vPos) >
                    RANLIFE_TACTICAL_FORCE_SQ) continue;
            const DWORD health = candidate->m_sHP.wMax ?
                DWORD(candidate->m_sHP.wNow) * 100 / candidate->m_sHP.wMax : 0;
            if (candidate == &leader || IsSameTacticalTeam(leader, *candidate))
            { ++allies; allyHealth += health; }
            else if (leader.IsReActionable(candidate, true))
            { ++enemies; enemyHealth += health; }
        }
    }

    ERANLIFE_TACTICAL_ROLE TacticalRole ( const GLChar& actor, const GLChar& leader )
    {
        if (&actor == &leader) return RANLIFE_ROLE_LEADER;
        return (ERANLIFE_TACTICAL_ROLE)(1 +
            (RanLife::StableMix(actor.m_dwCharID) % 5));
    }

    ERANLIFE_TACTICAL_PHASE TacticalPhase ( DWORD now, DWORD leaderCharID )
    {
        const DWORD offset = RanLife::StableMix(leaderCharID) % RANLIFE_TACTICAL_CYCLE;
        const DWORD point = (now + offset) % RANLIFE_TACTICAL_CYCLE;
        if (point < 1800) return RANLIFE_TACTICAL_REGROUP;
        if (point < 3500) return RANLIFE_TACTICAL_FEINT;
        if (point < 7600) return RANLIFE_TACTICAL_COMMIT;
        return RANLIFE_TACTICAL_DISENGAGE;
    }

    D3DXVECTOR3 TacticalDirection ( const D3DXVECTOR3& from,
        const D3DXVECTOR3& to )
    {
        D3DXVECTOR3 direction = to - from;
        direction.y = 0.0f;
        const float length = D3DXVec3Length(&direction);
        if (length < 0.01f) return D3DXVECTOR3(1.0f, 0.0f, 0.0f);
        return direction / length;
    }

    D3DXVECTOR3 FormationPoint ( const GLChar& actor, const GLChar& leader,
        ERANLIFE_TACTICAL_ROLE role )
    {
        static const float offsets[6][2] =
        {
            { 0.0f, 0.0f }, { 28.0f, 18.0f }, { 18.0f, -32.0f },
            { -24.0f, 24.0f }, { -42.0f, -18.0f }, { 48.0f, -8.0f }
        };
        const DWORD variant = RanLife::StableMix(actor.m_dwCharID) % 3;
        return leader.m_vPos + D3DXVECTOR3(
            offsets[role][0] + float(variant * 7), 0.0f,
            offsets[role][1] - float(variant * 5));
    }

    bool MoveTacticalActor ( GLChar& actor, const D3DXVECTOR3& destination,
        float arrivalDistance )
    {
        if (DistanceSquared(actor.m_vPos, destination) <=
            arrivalDistance * arrivalDistance) return true;
        if (actor.m_actorMove.PathIsActive()) return true;
        return actor.BeginRanLifeTacticalMove(destination, TRUE) != FALSE;
    }

    void MaintainTacticalActor ( GLGaeaServer& field, GLChar& actor,
        SRANLIFE_MAINTENANCE_STATE& state, DWORD now )
    {
        field.ForgetRanLifeHunt(actor.m_dwCharID);
        if (!actor.CanRunRanLifeTactical())
        {
            if (actor.IsACTION(GLAT_ATTACK) || actor.IsACTION(GLAT_SKILL))
                actor.StopRanLifeCombat();
            else if (actor.m_actorMove.PathIsActive())
                actor.StopRanLifeMove();
            state.nextActionTick = now + RANLIFE_MAINTENANCE_IDLE_DELAY;
            return;
        }

        PGLCHAR leader = FindTacticalLeader(field, actor);
        PGLCHAR target = leader ? FindTacticalTarget(field, *leader) : NULL;
        if (!leader || !target)
        {
            state.tacticalTarget = GAEAID_NULL;
            if (actor.IsACTION(GLAT_ATTACK) || actor.IsACTION(GLAT_SKILL))
                actor.StopRanLifeCombat();
            if (leader && leader != &actor)
                MoveTacticalActor(actor, FormationPoint(actor, *leader,
                    TacticalRole(actor, *leader)), 24.0f);
            state.nextActionTick = now + 700;
            return;
        }

        state.tacticalTarget = target->m_dwGaeaID;
        const ERANLIFE_TACTICAL_ROLE role = TacticalRole(actor, *leader);
        ERANLIFE_TACTICAL_PHASE phase = TacticalPhase(now, leader->m_dwCharID);
        if (target->IsACTION(GLAT_SKILL)) state.enemySkillSeenTick = now;

        DWORD allies=0, enemies=0, allyHealth=0, enemyHealth=0;
        ReadTacticalForce(field, *leader, allies, enemies, allyHealth, enemyHealth);
        const bool outnumbered = enemies > allies + 1;
        const bool losingHealth = enemies && allyHealth * 100 < enemyHealth * 78;
        const DWORD healthPercent = actor.m_sHP.wMax ?
            DWORD(actor.m_sHP.wNow) * 100 / actor.m_sHP.wMax : 0;
        DWORD retreatHealth = 34;
        const RanLife::Personality personality =
            RanLife::PersonalityFor(actor.m_dwCharID);
        if (personality == RanLife::PERSONALITY_CAUTIOUS) retreatHealth = 52;
        else if (personality == RanLife::PERSONALITY_AGGRESSIVE) retreatHealth = 24;

        if (outnumbered || losingHealth || healthPercent <= retreatHealth)
            phase = RANLIFE_TACTICAL_DISENGAGE;
        else if (!target->IsACTION(GLAT_SKILL) && state.enemySkillSeenTick &&
            now - state.enemySkillSeenTick < 1800)
            phase = RANLIFE_TACTICAL_COMMIT; // punish the observed recovery window

        // Leaving commit cancels the old strike once. Existing movement paths
        // are then allowed to complete instead of being rebuilt every reaction.
        if (phase != RANLIFE_TACTICAL_COMMIT &&
            (actor.IsACTION(GLAT_ATTACK) || actor.IsACTION(GLAT_SKILL)))
            actor.StopRanLifeCombat();

        if (phase == RANLIFE_TACTICAL_DISENGAGE)
        {
            const D3DXVECTOR3 away = TacticalDirection(target->m_vPos, actor.m_vPos);
            MoveTacticalActor(actor, actor.m_vPos + away *
                (120.0f + float(role) * 12.0f), 20.0f);
        }
        else if (phase == RANLIFE_TACTICAL_REGROUP)
        {
            if (&actor == leader)
            {
                const D3DXVECTOR3 toward = TacticalDirection(
                    leader->m_vPos, target->m_vPos);
                if (DistanceSquared(leader->m_vPos, target->m_vPos) > 220.0f*220.0f)
                    MoveTacticalActor(actor, leader->m_vPos + toward * 110.0f, 22.0f);
            }
            else
                MoveTacticalActor(actor, FormationPoint(actor, *leader, role), 24.0f);
        }
        else if (phase == RANLIFE_TACTICAL_FEINT)
        {
            if (role == RANLIFE_ROLE_BAIT)
            {
                if (target->IsACTION(GLAT_SKILL))
                {
                    const D3DXVECTOR3 away = TacticalDirection(target->m_vPos, actor.m_vPos);
                    MoveTacticalActor(actor, actor.m_vPos + away * 95.0f, 18.0f);
                }
                else
                {
                    const D3DXVECTOR3 toward = TacticalDirection(actor.m_vPos, target->m_vPos);
                    MoveTacticalActor(actor, target->m_vPos - toward * 75.0f, 30.0f);
                }
            }
            else
                MoveTacticalActor(actor, FormationPoint(actor, *leader, role), 28.0f);
        }
        else
        {
            if (!(actor.IsACTION(GLAT_ATTACK) || actor.IsACTION(GLAT_SKILL)))
            {
                if (actor.BeginRanLifePvpAttack(target->m_dwGaeaID,
                    state.tacticalActions))
                    ++state.tacticalActions;
                else if (actor.IsACTION(GLAT_IDLE) && !actor.m_actorMove.PathIsActive())
                    MoveTacticalActor(actor, target->m_vPos,
                        role == RANLIFE_ROLE_SUPPORT ? 95.0f : 35.0f);
            }
        }

        const DWORD reaction = RANLIFE_TACTICAL_REACTION_MIN +
            (RanLife::StableMix(actor.m_dwCharID + state.tacticalActions + now/250) %
             RANLIFE_TACTICAL_REACTION_SPAN);
        state.nextActionTick = now + reaction;
    }

    bool TryPickup ( GLChar& actor, EMCROW crow )
    {
        if (!actor.m_pLandMan || !actor.m_pLandMan->GetLandTree()) return false;

        const int reach = int(actor.GetBodyRadius()) + 21;
        const float reachSquared = float(reach * reach);
        const int x = int(actor.m_vPos.x);
        const int z = int(actor.m_vPos.z);
        BOUDRECT rect(x + reach, z + reach, x - reach, z - reach);
        LANDQUADNODE* head = NULL;
        actor.m_pLandMan->GetLandTree()->FindNodes(rect,
            actor.m_pLandMan->GetLandTree()->GetRootNode(), &head);

        DWORD selectedID = GAEAID_NULL;
        DWORD nodes = 0;
        DWORD candidates = 0;
        LANDQUADNODE* node = head;
        for (; node && nodes < RANLIFE_PICKUP_NODE_BUDGET &&
            candidates < RANLIFE_PICKUP_CANDIDATE_BUDGET; node = node->pFindNext, ++nodes)
        {
            if (!node->pData) continue;
            if (crow == CROW_MONEY)
            {
                MONEYDROPNODE* moneyNode = node->pData->m_MoneyList.m_pHead;
                for (; moneyNode && candidates < RANLIFE_PICKUP_CANDIDATE_BUDGET;
                    moneyNode = moneyNode->pNext, ++candidates)
                {
                    PMONEYDROP drop = moneyNode->Data;
                    if (!drop || drop->sMapID != actor.m_sMapID ||
                        !drop->IsTakeItem(actor.m_dwPartyID, actor.m_dwGaeaID) ||
                        DistanceSquared(actor.m_vPos, drop->vPos) > reachSquared)
                        continue;
                    selectedID = drop->dwGlobID;
                    break;
                }
            }
            else
            {
                ITEMDROPNODE* itemNode = node->pData->m_ItemList.m_pHead;
                for (; itemNode && candidates < RANLIFE_PICKUP_CANDIDATE_BUDGET;
                    itemNode = itemNode->pNext, ++candidates)
                {
                    PITEMDROP drop = itemNode->Data;
                    if (!drop || drop->sMapID != actor.m_sMapID ||
                        !drop->IsTakeItem(actor.m_dwPartyID, actor.m_dwGaeaID) ||
                        DistanceSquared(actor.m_vPos, drop->vPos) > reachSquared)
                        continue;
                    SITEM* item = GLItemMan::GetInstance().GetItem(
                        drop->sItemCustom.sNativeID);
                    if (!item || (item->sBasicOp.emItemType != ITEM_QITEM &&
                        !actor.IsInsertToInven(drop)))
                        continue;
                    selectedID = drop->dwGlobID;
                    break;
                }
            }
            if (selectedID != GAEAID_NULL) break;
        }
        if (selectedID == GAEAID_NULL) return false;

        // The normal handler can remove the drop. Dispatch only after leaving
        // the land-tree iterator so no invalid node is dereferenced.
        GLMSG::SNETPC_REQ_FIELD_TO_INVEN request;
        request.emCrow = crow;
        request.dwID = selectedID;
        request.bPet = false;
        actor.MsgProcess((NET_MSG_GENERIC*)&request);
        return true;
    }

    bool TryLearnSkill ( GLChar& actor )
    {
        GLInventory::CELL_MAP* items = actor.m_cInventory.GetItemList();
        GLInventory::CELL_MAP_ITER current = items->begin();
        const GLInventory::CELL_MAP_ITER end = items->end();
        for (; current != end; ++current)
        {
            SINVENITEM* inventoryItem = current->second;
            if (!inventoryItem) continue;
            SITEM* item = GLItemMan::GetInstance().GetItem(
                inventoryItem->sItemCustom.sNativeID);
            if (!item || item->sBasicOp.emItemType != ITEM_SKILL) continue;
            const SNATIVEID skillID = item->sSkillBookOp.sSkill_ID;
            if (!RanLife::HunterSkillBranchAllowed(actor,GLSkillMan::GetInstance().GetData(skillID)))
                continue;
            if (actor.ISLEARNED_SKILL(skillID) ||
                actor.CHECKLEARNABLE_SKILL(skillID) != EMSKILL_LEARN_OK)
                continue;

            GLMSG::SNETPC_REQ_LEARNSKILL request;
            request.wPosX = inventoryItem->wPosX;
            request.wPosY = inventoryItem->wPosY;
            actor.MsgProcess((NET_MSG_GENERIC*)&request);
            return true;
        }
        return false;
    }

    bool TryLevelUp ( GLChar& actor )
    {
        if (RanLife::HunterProgressionIdentity(actor.IsRanLifePersistent(),
            actor.GetRanLifeUserNum(),actor.m_dwCharID) &&
            !RanLife::HunterLevelUpAllowed(RanLife::IsConfiguredPvPGuildHunter(actor),actor.m_wLevel))
            return false;
        if (!actor.VALID_LEVELUP()) return false;
        const WORD before = actor.m_wLevel;
        GLMSG::SNETPC_REQ_LEVELUP request;
        actor.MsgProcess((NET_MSG_GENERIC*)&request);
        return actor.m_wLevel > before;
    }

    DWORD StatDeficit ( WORD current, WORD required )
    {
        return current < required ? DWORD(required - current) : 0;
    }

    EMSTATS LargestRequiredStat ( const GLChar& actor, const SCHARSTATS& required )
    {
        const DWORD deficits[] = {
            StatDeficit(actor.m_sSUMSTATS.wPow, required.wPow),
            StatDeficit(actor.m_sSUMSTATS.wStr, required.wStr),
            StatDeficit(actor.m_sSUMSTATS.wSpi, required.wSpi),
            StatDeficit(actor.m_sSUMSTATS.wDex, required.wDex),
            StatDeficit(actor.m_sSUMSTATS.wInt, required.wInt),
            StatDeficit(actor.m_sSUMSTATS.wSta, required.wSta)
        };
        EMSTATS selected = EMSIZE;
        DWORD largest = 0;
        for (DWORD stat=0; stat<EMSIZE; ++stat)
        {
            if (deficits[stat] > largest)
            {
                largest = deficits[stat];
                selected = (EMSTATS)stat;
            }
        }
        return selected;
    }

    EMSTATS FallbackStat ( const GLChar& actor )
    {
        const RanLife::Personality personality =
            RanLife::PersonalityFor(actor.m_dwCharID);
        if (personality == RanLife::PERSONALITY_CAUTIOUS) return EMSTA;
        if (personality == RanLife::PERSONALITY_EXPLORER)
            return (EMSTATS)(actor.m_wLevel % EMSIZE);

        switch (CharClassToClassIndex(actor.m_emClass))
        {
        case GLCL_ARCHER:
        case GLCL_GUNNER:
        case GLCL_ASSASSIN: return EMDEX;
        case GLCL_SHAMAN: return EMSPI;
        case GLCL_TRICKER: return EMINT;
        case GLCL_EXTREME: return personality == RanLife::PERSONALITY_AGGRESSIVE ? EMPOW : EMDEX;
        default: return EMPOW;
        }
    }

    bool IsStatBelowLimit ( const GLChar& actor, EMSTATS stat )
    {
        switch (stat)
        {
        case EMPOW: return actor.m_sStats.wPow < GLCONST_CHAR::dwPowMax;
        case EMSTR: return actor.m_sStats.wStr < GLCONST_CHAR::dwStrMax;
        case EMSPI: return actor.m_sStats.wSpi < GLCONST_CHAR::dwSpiMax;
        case EMDEX: return actor.m_sStats.wDex < GLCONST_CHAR::dwDexMax;
        case EMINT: return actor.m_sStats.wInt < GLCONST_CHAR::dwIntMax;
        case EMSTA: return actor.m_sStats.wSta < GLCONST_CHAR::dwStaMax;
        default: return false;
        }
    }

    bool TryAllocateStats ( GLChar& actor )
    {
        if (RanLife::HunterProgressionIdentity(actor.IsRanLifePersistent(),
            actor.GetRanLifeUserNum(),actor.m_dwCharID))
            return RanLife::TryAllocateHunterBuildStat(actor,false);
        if (!actor.m_wStatsPoint) return false;

        EMSTATS selected = EMSIZE;
        DWORD bestDeficit = 0xFFFFFFFFU;
        for (WORD main=0; main<EMSKILLCLASS_NSIZE; ++main)
        for (WORD sub=0; sub<GLSkillMan::MAX_CLASSSKILL; ++sub)
        {
            PGLSKILL skill = GLSkillMan::GetInstance().GetData(main, sub);
            if (!skill || !(actor.m_emClass & skill->m_sLEARN.dwCLASS)) continue;
            SCHARSKILL* learned = actor.GETLEARNED_SKILL(skill->m_sBASIC.sNATIVEID);
            const WORD next = learned ? WORD(learned->wLevel + 1) : 0;
            if (next >= SKILL::MAX_LEVEL || next >= skill->m_sBASIC.dwMAXLEVEL) continue;
            const SKILL::SLEARN_LVL& step = skill->m_sLEARN.sLVL_STEP[next];
            if (actor.m_wLevel < step.dwLEVEL || actor.m_dwSkillPoint < step.dwSKP) continue;
            if (skill->m_sLEARN.emBRIGHT != BRIGHT_BOTH &&
                actor.GETBRIGHT() != skill->m_sLEARN.emBRIGHT) continue;
            if (skill->m_sLEARN.sSKILL != NATIVEID_NULL() &&
                !actor.ISLEARNED_SKILL(skill->m_sLEARN.sSKILL,
                    WORD(step.dwSKILL_LVL))) continue;

            const DWORD deficit =
                StatDeficit(actor.m_sSUMSTATS.wPow, step.sSTATS.wPow) +
                StatDeficit(actor.m_sSUMSTATS.wStr, step.sSTATS.wStr) +
                StatDeficit(actor.m_sSUMSTATS.wSpi, step.sSTATS.wSpi) +
                StatDeficit(actor.m_sSUMSTATS.wDex, step.sSTATS.wDex) +
                StatDeficit(actor.m_sSUMSTATS.wInt, step.sSTATS.wInt) +
                StatDeficit(actor.m_sSUMSTATS.wSta, step.sSTATS.wSta);
            if (deficit && deficit < bestDeficit)
            {
                selected = LargestRequiredStat(actor, step.sSTATS);
                bestDeficit = deficit;
            }
        }

        if (selected == EMSIZE) selected = FallbackStat(actor);
        if (!IsStatBelowLimit(actor, selected)) return false;

        GLMSG::SNETPC_REQ_STATSUP request;
        request.sStats.GET(selected) = 1;
        const WORD before = actor.m_wStatsPoint;
        actor.MsgProcess((NET_MSG_GENERIC*)&request);
        return actor.m_wStatsPoint < before;
    }

    bool TryAutoLearnSkill ( GLChar& actor )
    {
        if (!actor.m_dwSkillPoint) return false;
        const DWORD total = EMSKILLCLASS_NSIZE * GLSkillMan::MAX_CLASSSKILL;
        const DWORD start = RanLife::StableMix(actor.m_dwCharID) % total;
        for (DWORD offset=0; offset<total; ++offset)
        {
            const DWORD flat = (start + offset) % total;
            PGLSKILL skill = GLSkillMan::GetInstance().GetData(
                WORD(flat / GLSkillMan::MAX_CLASSSKILL),
                WORD(flat % GLSkillMan::MAX_CLASSSKILL));
            if (!skill || !RanLife::HunterSkillBranchAllowed(actor,skill) ||
                actor.ISLEARNED_SKILL(skill->m_sBASIC.sNATIVEID) ||
                actor.CHECKLEARNABLE_SKILL(skill->m_sBASIC.sNATIVEID) != EMSKILL_LEARN_OK)
                continue;

            return actor.TryRanLifeAutoLearnSkill(
                skill->m_sBASIC.sNATIVEID) != FALSE;
        }
        return false;
    }

    bool TryUpgradeSkill ( GLChar& actor )
    {
        SCHARDATA2::SKILL_MAP_ITER current = actor.m_ExpSkills.begin();
        const SCHARDATA2::SKILL_MAP_ITER end = actor.m_ExpSkills.end();
        for (; current != end; ++current)
        {
            const SNATIVEID skillID = current->second.sNativeID;
            if (!RanLife::HunterSkillBranchAllowed(actor,GLSkillMan::GetInstance().GetData(skillID)))
                continue;
            if (actor.CHECKLEARNABLE_SKILL(skillID) != EMSKILL_LEARN_OK)
                continue;

            GLMSG::SNETPC_REQ_SKILLUP request;
            request.skill_id = skillID;
            actor.MsgProcess((NET_MSG_GENERIC*)&request);
            return true;
        }
        return false;
    }

    #include "RanLifeHunterProgression.inl"

    EMSLOT ResolveWearSlot ( GLChar& actor, const SITEM& item )
    {
        if (item.sBasicOp.emItemType == ITEM_ARROW ||
            item.sBasicOp.emItemType == ITEM_BULLET) return actor.GetCurLHand();
        switch (item.sSuitOp.emSuit)
        {
        case SUIT_HEADGEAR: return SLOT_HEADGEAR;
        case SUIT_UPPER: return SLOT_UPPER;
        case SUIT_LOWER: return SLOT_LOWER;
        case SUIT_HAND: return SLOT_HAND;
        case SUIT_FOOT: return SLOT_FOOT;
        case SUIT_VEHICLE: return SLOT_VEHICLE;
        case SUIT_HANDHELD:
            return item.sBasicOp.emItemType == ITEM_SUIT ?
                actor.GetCurRHand() : actor.GetCurLHand();
        case SUIT_NECK: return SLOT_NECK;
        case SUIT_WRIST: return SLOT_WRIST;
        case SUIT_WING: return SLOT_WING;
        case SUIT_BELT: return SLOT_BELT;
        case SUIT_ACCESSORY: return SLOT_ACCESSORY;
        case SUIT_GLASSES: return SLOT_GLASSES;
        case SUIT_ARMOR: return SLOT_ARMOR;
        case SUIT_CARD: return SLOT_CARD;
        case SUIT_EARRING:
            return EMSLOT(RanLife::HunterJewelrySlot(actor,false));
        case SUIT_FINGER:
            return EMSLOT(RanLife::HunterJewelrySlot(actor,true));
        default: return SLOT_TSIZE;
        }
    }

    LONGLONG EquipmentScore ( const SITEMCUSTOM& custom, const SITEM& item )
    {
        return RanLife::HunterEquipmentScore(custom,item);
    }

    bool CanEquipInventoryItem(GLChar& actor)
    {
        return !actor.VALID_HOLD_ITEM() && !actor.m_sCONFTING.IsCONFRONTING() &&
            !actor.m_actorMove.PathIsActive() && actor.IsACTION(GLAT_IDLE);
    }

    bool CanSwapInventoryItem(GLChar& actor,const SINVENITEM& inventoryItem,EMSLOT slot)
    {
        if (!actor.VALID_SLOT_ITEM(slot)) return true;
        SITEM* previous=actor.GET_SLOT_ITEMDATA(slot);
        if (!previous) return false;
        // A native swap can return the old (larger) item on the cursor.
        GLInventory space;space.Assign(actor.m_cInventory);
        space.DeleteItem(inventoryItem.wPosX,inventoryItem.wPosY);
        WORD x=0,y=0;
        return space.FindInsrtable(previous->sBasicOp.wInvenSizeX,previous->sBasicOp.wInvenSizeY,x,y);
    }

    bool EquipInventoryItem(GLChar& actor,const SINVENITEM& inventoryItem,EMSLOT slot)
    {
        GLMSG::SNETPC_REQ_INVEN_TO_WEAR request;
        request.wPosX = inventoryItem.wPosX;
        request.wPosY = inventoryItem.wPosY;
        request.emSlot = slot;
        const SITEMCUSTOM candidate = inventoryItem.sItemCustom;
        actor.MsgProcess((NET_MSG_GENERIC*)&request);
        // A failed wear can leave the item on the cursor. Restore it before
        // the next maintenance pass so one rejected item cannot block all
        // later box, potion and equipment actions.
        if (actor.VALID_HOLD_ITEM())
        {
            SITEM* held=actor.GET_SLOT_ITEMDATA(SLOT_HOLD);
            WORD x=request.wPosX,y=request.wPosY;
            if (held && (actor.m_cInventory.IsInsertable(held->sBasicOp.wInvenSizeX,
                held->sBasicOp.wInvenSizeY,x,y) || actor.m_cInventory.FindInsrtable(
                held->sBasicOp.wInvenSizeX,held->sBasicOp.wInvenSizeY,x,y)))
            {
                GLMSG::SNETPC_REQ_HOLD_TO_INVEN restore;
                restore.wPosX=x;restore.wPosY=y;
                actor.MsgProcess((NET_MSG_GENERIC*)&restore);
            }
        }
        return actor.VALID_SLOT_ITEM(slot) &&
            !memcmp(&actor.GET_SLOT_ITEM(slot),&candidate,sizeof(candidate));
    }

    #include "RanLifePvPGuildGearField.inl"

    bool TryEquipUpgrade ( GLChar& actor )
    {
        if (!CanEquipInventoryItem(actor)) return false;
        SNATIVEID guildKit[PvPGuildGear::KitSize];
        const bool preserveGuildKit=RanLife::ConfiguredPvPGuildLeader(actor,true) &&
            PvPGuildGear::Choose(actor,guildKit);

        GLInventory::CELL_MAP* items = actor.m_cInventory.GetItemList();
        GLInventory::CELL_MAP_ITER current = items->begin();
        const GLInventory::CELL_MAP_ITER end = items->end();
        for (; current != end; ++current)
        {
            SINVENITEM* inventoryItem = current->second;
            if (!inventoryItem) continue;
            SITEM* item = GLItemMan::GetInstance().GetItem(
                inventoryItem->sItemCustom.sNativeID);
            if (!item) continue;

            // Ranged supplies reload through their dedicated idle adapter,
            // never through price/grade equipment upgrades.
            if (item->sBasicOp.emItemType == ITEM_ARROW ||
                item->sBasicOp.emItemType == ITEM_CHARM ||
                item->sBasicOp.emItemType == ITEM_BULLET) continue;

            const EMSLOT slot = ResolveWearSlot(actor, *item);
            if (slot >= SLOT_TSIZE ||
                !actor.CHECKSLOT_ITEM(item->sBasicOp.sNativeID, slot)) continue;
            if (inventoryItem->sItemCustom.nidDISGUISE != SNATIVEID(false))
            {
                if (!actor.ACCEPT_ITEM(inventoryItem->sItemCustom.sNativeID,
                    inventoryItem->sItemCustom.nidDISGUISE)) continue;
            }
            else if (!actor.ACCEPT_ITEM(inventoryItem->sItemCustom.sNativeID))
                continue;

            if (actor.VALID_SLOT_ITEM(slot))
            {
                const SITEMCUSTOM& equipped = actor.GET_SLOT_ITEM(slot);
                if (preserveGuildKit && std::find(guildKit,guildKit+PvPGuildGear::KitSize,
                    equipped.sNativeID)!=guildKit+PvPGuildGear::KitSize) continue;
                SITEM* equippedItem = GLItemMan::GetInstance().GetItem(
                    equipped.sNativeID);
                if (equippedItem)
                {
                    const DWORD candidateTier=slot==actor.GetCurRHand() ?
                        RanLife::HunterWeaponSupportTier(actor,int(item->sSuitOp.emAttack)) : 0;
                    const DWORD equippedTier=slot==actor.GetCurRHand() ?
                        RanLife::HunterWeaponSupportTier(actor,int(equippedItem->sSuitOp.emAttack)) : 0;
                    if (equippedTier>candidateTier || (equippedTier==candidateTier &&
                        EquipmentScore(equipped,*equippedItem)>=EquipmentScore(inventoryItem->sItemCustom,*item)))
                        continue;
                }
            }

            if (!CanSwapInventoryItem(actor,*inventoryItem,slot)) continue;
            return EquipInventoryItem(actor,*inventoryItem,slot);
        }
        return false;
    }

    PGLCROW FindNearbyNpc ( GLChar& actor, bool marketOnly )
    {
        if (!actor.m_pLandMan) return NULL;
        ARRAY_CROW* nearby = actor.m_pLandMan->DetectCROW(
            actor.m_vPos, 100, RANLIFE_NEARBY_NPC_BUDGET);
        if (!nearby) return NULL;
        for (size_t index=0; index<nearby->size(); ++index)
        {
            PGLCROW npc = (*nearby)[index].pCrow;
            if (!npc || npc->GetCrow() != CROW_NPC || !npc->m_pCrowData)
                continue;
            if (marketOnly && !npc->m_pCrowData->m_sNpcTalkDlg.IsMARKET())
                continue;
            return npc;
        }
        return NULL;
    }

    bool TryAcceptQuest ( GLChar& actor )
    {
        if (!actor.m_pLandMan) return false;
        ARRAY_CROW* nearby = actor.m_pLandMan->DetectCROW(
            actor.m_vPos, 100, RANLIFE_NEARBY_NPC_BUDGET);
        if (!nearby) return false;

        for (size_t npcIndex=0; npcIndex<nearby->size(); ++npcIndex)
        {
            PGLCROW npc = (*nearby)[npcIndex].pCrow;
            if (!npc || npc->GetCrow() != CROW_NPC || !npc->m_pCrowData)
                continue;
            for (DWORD talkID=0; talkID<RANLIFE_NPC_TALK_BUDGET; ++talkID)
            {
                SNpcTalk* talk = npc->m_pCrowData->m_sNpcTalkDlg.GetTalk(talkID);
                if (!talk || talk->m_nACTION != SNpcTalk::EM_QUEST_START)
                    continue;
                for (DWORD questIndex=0; questIndex<MAX_QUEST_START; ++questIndex)
                {
                    const DWORD questID = talk->m_dwQuestStartID[questIndex];
                    if (!questID || actor.m_cQuestPlay.FindProc(questID)) continue;
                    GLQUEST* quest = GLQuestMan::GetInstance().Find(questID);
                    if (!quest || !talk->DoTEST(&actor, questIndex) ||
                        actor.m_lnMoney < quest->m_dwBeginMoney) continue;

                    GLMSG::SNETPC_REQ_QUEST_START request;
                    request.dwNpcID = npc->m_dwGlobID;
                    request.dwTalkID = talkID;
                    request.dwQuestID = questID;
                    actor.MsgProcess((NET_MSG_GENERIC*)&request);
                    return actor.m_cQuestPlay.FindProc(questID) != NULL;
                }
            }
        }
        return false;
    }

    bool TryProgressQuestTalk ( GLChar& actor )
    {
        if (!actor.m_pLandMan) return false;
        ARRAY_CROW* nearby = actor.m_pLandMan->DetectCROW(
            actor.m_vPos, 100, RANLIFE_NEARBY_NPC_BUDGET);
        if (!nearby) return false;

        for (size_t npcIndex=0; npcIndex<nearby->size(); ++npcIndex)
        {
            PGLCROW npc = (*nearby)[npcIndex].pCrow;
            if (!npc || npc->GetCrow() != CROW_NPC || !npc->m_pCrowData)
                continue;
            for (DWORD talkID=0; talkID<RANLIFE_NPC_TALK_BUDGET; ++talkID)
            {
                SNpcTalk* talk = npc->m_pCrowData->m_sNpcTalkDlg.GetTalk(talkID);
                if (!talk || talk->m_nACTION != SNpcTalk::EM_QUEST_STEP ||
                    !talk->DoTEST(&actor)) continue;
                GLQUESTPROG* progress = actor.m_cQuestPlay.FindProc(
                    talk->m_dwACTION_PARAM1);
                if (!progress || progress->m_dwSTEP != talk->m_dwACTION_PARAM2 ||
                    progress->m_sSTEP_PROG.m_bTALK) continue;

                GLMSG::SNET_QUEST_STEP_NPC_TALK request;
                request.dwNpcID = npc->m_dwGlobID;
                request.dwTalkID = talkID;
                request.dwQUESTID = talk->m_dwACTION_PARAM1;
                actor.MsgProcess((NET_MSG_GENERIC*)&request);
                return true;
            }
        }
        return false;
    }

    DWORD CountHPPotions ( GLChar& actor )
    {
        DWORD total = 0;
        GLInventory::CELL_MAP* items = actor.m_cInventory.GetItemList();
        GLInventory::CELL_MAP_ITER current = items->begin();
        const GLInventory::CELL_MAP_ITER end = items->end();
        for (; current != end; ++current)
        {
            SINVENITEM* inventoryItem = current->second;
            if (!inventoryItem) continue;
            SITEM* item = GLItemMan::GetInstance().GetItem(
                inventoryItem->sItemCustom.sNativeID);
            if (item && DrugRestoresHP(item->sDrugOp.emDrug))
                total += inventoryItem->sItemCustom.wTurnNum;
        }
        return total;
    }

    bool TryBuyPotion ( GLChar& actor )
    {
        const DWORD before = CountHPPotions(actor);
        if (before >= RANLIFE_POTION_RESERVE) return false;
        PGLCROW npc = FindNearbyNpc(actor, true);
        if (!npc) return false;

        for (DWORD channel=0; channel<npc->m_pCrowData->GetSaleNum(); ++channel)
        {
            GLInventory* sale = npc->m_pCrowData->GetSaleInven(channel);
            if (!sale) continue;
            GLInventory::CELL_MAP* items = sale->GetItemList();
            GLInventory::CELL_MAP_ITER current = items->begin();
            const GLInventory::CELL_MAP_ITER end = items->end();
            for (; current != end; ++current)
            {
                SINVENITEM* saleItem = current->second;
                if (!saleItem) continue;
                SITEM* item = GLItemMan::GetInstance().GetItem(
                    saleItem->sItemCustom.sNativeID);
                if (!item || !DrugRestoresHP(item->sDrugOp.emDrug)) continue;

                GLMSG::SNETPC_REQ_BUY_FROM_NPC request;
                request.sNID = npc->m_sNativeID;
                request.dwChannel = channel;
                request.dwNPCID = npc->m_dwGlobID;
                request.wPosX = saleItem->wPosX;
                request.wPosY = saleItem->wPosY;
                request.wBuyNum = 1;
                actor.MsgProcess((NET_MSG_GENERIC*)&request);
                return CountHPPotions(actor) > before;
            }
        }
        return false;
    }

    bool InventoryNeedsService ( GLChar& actor )
    {
        WORD x = 0, y = 0;
        return !actor.m_cInventory.FindInsrtable(2, 2, x, y, true);
    }

    bool IsRanLifeSaleCandidate ( SITEM& item )
    {
        if (!item.sBasicOp.IsSALE()) return false;
        if (item.sDrugOp.emDrug != ITEM_DRUG_NONE) return false;
        switch (item.sBasicOp.emItemType)
        {
        case ITEM_SUIT:
        case ITEM_SKILL:
        case ITEM_RECALL:
        case ITEM_QITEM:
        case ITEM_PRIVATEMARKET:
        case ITEM_ARROW:
        case ITEM_BULLET:
        case ITEM_VEHICLE:
        case ITEM_PET_CARD:
            return false;
        default:
            return true;
        }
    }

    bool TrySellJunk ( GLChar& actor )
    {
        if (!InventoryNeedsService(actor) || actor.VALID_HOLD_ITEM()) return false;
        PGLCROW npc = FindNearbyNpc(actor, true);
        if (!npc) return false;

        GLInventory::CELL_MAP* items = actor.m_cInventory.GetItemList();
        GLInventory::CELL_MAP_ITER current = items->begin();
        const GLInventory::CELL_MAP_ITER end = items->end();
        for (; current != end; ++current)
        {
            SINVENITEM* inventoryItem = current->second;
            if (!inventoryItem) continue;
            SITEM* item = GLItemMan::GetInstance().GetItem(
                inventoryItem->sItemCustom.sNativeID);
            if (!item || !IsRanLifeSaleCandidate(*item) ||
                RanLife::HunterKeepLoot(actor,inventoryItem->sItemCustom)) continue;

            const WORD oldX = inventoryItem->wPosX;
            const WORD oldY = inventoryItem->wPosY;
            GLMSG::SNETPC_REQ_INVEN_TO_HOLD hold;
            hold.wPosX = oldX;
            hold.wPosY = oldY;
            actor.MsgProcess((NET_MSG_GENERIC*)&hold);
            if (!actor.VALID_HOLD_ITEM()) return false;

            GLMSG::SNETPC_REQ_SALE_TO_NPC sale;
            sale.sNID = npc->m_sNativeID;
            sale.dwNPCID = npc->m_dwGlobID;
            actor.MsgProcess((NET_MSG_GENERIC*)&sale);
            if (!actor.VALID_HOLD_ITEM()) return true;

            GLMSG::SNETPC_REQ_HOLD_TO_INVEN restore;
            restore.wPosX = oldX;
            restore.wPosY = oldY;
            actor.MsgProcess((NET_MSG_GENERIC*)&restore);
            return false;
        }
        return false;
    }

    bool TryOpenPrivateMarket ( GLGaeaServer& field, GLChar& actor,
        SRANLIFE_MAINTENANCE_STATE& state, DWORD now )
    {
        if (!InventoryNeedsService(actor) || actor.m_sPMarket.IsOpen() ||
            !field.m_bAllowPrivateMarket) return false;
        SMAPNODE* map = field.FindMapNode(actor.m_sMapID);
        if (!map || !map->bOpenPrivateMarket) return false;

        SINVENITEM* permit = NULL;
        SINVENITEM* candidate = NULL;
        SITEM* candidateData = NULL;
        GLInventory::CELL_MAP* items = actor.m_cInventory.GetItemList();
        GLInventory::CELL_MAP_ITER current = items->begin();
        const GLInventory::CELL_MAP_ITER end = items->end();
        for (; current != end; ++current)
        {
            SINVENITEM* inventoryItem = current->second;
            if (!inventoryItem) continue;
            SITEM* item = GLItemMan::GetInstance().GetItem(
                inventoryItem->sItemCustom.sNativeID);
            if (!item) continue;
            if (item->sBasicOp.emItemType == ITEM_PRIVATEMARKET)
                permit = inventoryItem;
            else if (!candidate && IsRanLifeSaleCandidate(*item) &&
                item->sBasicOp.IsEXCHANGE())
            {
                candidate = inventoryItem;
                candidateData = item;
            }
        }
        if (!permit || !candidate || !candidateData) return false;
		const WORD permitX = permit->wPosX;
		const WORD permitY = permit->wPosY;
		const WORD candidateX = candidate->wPosX;
		const WORD candidateY = candidate->wPosY;
		const DWORD candidateCount = candidate->sItemCustom.wTurnNum ?
			candidate->sItemCustom.wTurnNum : 1;

        state.huntRadius = field.GetRanLifeHuntRadius(actor.m_dwCharID);
        field.StopRanLifeHunt(actor.m_dwCharID);
        actor.StopRanLifeCombat();

        GLMSG::SNETPC_PMARKET_TITLE title;
        _snprintf(title.szPMarketTitle, CHAT_MSG_SIZE, "RanLife %s", actor.m_szName);
        title.szPMarketTitle[CHAT_MSG_SIZE] = 0;
        actor.MsgProcess((NET_MSG_GENERIC*)&title);

        GLMSG::SNETPC_PMARKET_REGITEM item;
        item.wPosX = candidateX;
        item.wPosY = candidateY;
        item.dwNum = candidateCount;
        item.llMoney = candidateData->GETSELLPRICE(item.dwNum) * 2;
        if (item.llMoney < 1) item.llMoney = 1;
        actor.MsgProcess((NET_MSG_GENERIC*)&item);

        GLMSG::SNETPC_PMARKET_OPEN open;
        open.wPosX = permitX;
        open.wPosY = permitY;
        actor.MsgProcess((NET_MSG_GENERIC*)&open);
        state.nextMarketTick = now + RANLIFE_MARKET_RETRY_DELAY;
        if (actor.m_sPMarket.IsOpen())
        {
            state.marketUntilTick = now + RANLIFE_MARKET_OPEN_TIME;
            return true;
        }

        field.StopRanLifeHunt(actor.m_dwCharID);
        field.StartRanLifeHunt(actor.m_dwCharID, state.huntRadius);
        return false;
    }

    bool MaintainPrivateMarket ( GLGaeaServer& field, GLChar& actor,
        SRANLIFE_MAINTENANCE_STATE& state, DWORD now )
    {
        if (!actor.m_sPMarket.IsOpen()) return false;
        if (!state.marketUntilTick)
            state.marketUntilTick = now + RANLIFE_MARKET_OPEN_TIME;
        if (!IsTickReady(now, state.marketUntilTick))
        {
            state.nextActionTick = now + 1000;
            return true;
        }

        GLMSG::SNETPC_PMARKET_CLOSE close;
        actor.MsgProcess((NET_MSG_GENERIC*)&close);
        state.marketUntilTick = 0;
        field.StopRanLifeHunt(actor.m_dwCharID);
        field.StartRanLifeHunt(actor.m_dwCharID, state.huntRadius);
        state.nextActionTick = now + RANLIFE_MAINTENANCE_ACTION_DELAY;
        return true;
    }

    bool TryCompleteQuest ( GLChar& actor )
    {
        GLQuestPlay::MAPQUEST& quests = actor.m_cQuestPlay.GetQuestProc();
        GLQuestPlay::MAPQUEST_ITER current = quests.begin();
        const GLQuestPlay::MAPQUEST_ITER end = quests.end();
        for (; current != end; ++current)
        {
            GLQUESTPROG* progress = current->second;
            if (!progress || !progress->CheckCOMPLETE()) continue;

            GLMSG::SNETPC_REQ_QUEST_COMPLETE request;
            request.dwQID = current->first;
            actor.MsgProcess((NET_MSG_GENERIC*)&request);
            return true;
        }
        return false;
    }

    bool TryCompleteClientlessFieldEntry ( GLChar& actor )
    {
        if (!actor.IsRanLifePersistent() || actor.IsSTATE(EM_ACT_DIE) ||
            actor.IsSTATE(EM_GETVA_AFTER) || !actor.m_pLandMan)
            return false;

        // RequestReBirth resets the spatial view and sets EM_ACT_WAITING.
        // A normal client completes this transition with its map-ready packet;
        // RanLife has no client, so rebuild the authoritative Field view here.
        // Reset first as a failed registration may have populated view arrays.
        actor.ResetViewAround();
        const HRESULT result = actor.GetViewAround();
        if (result != S_OK || !actor.IsSTATE(EM_GETVA_AFTER)) return false;
        actor.ReSetSTATE(EM_ACT_WAITING);
        return true;
    }

    bool TryRevive ( GLGaeaServer& field, GLChar& actor )
    {
        if (!actor.IsSTATE(EM_ACT_DIE) || !actor.m_pLandMan) return false;

        // A real client asks Agent to route rebirth to its saved map. Virtual
        // sessions have no client packet, and the saved map may belong to a
        // different Field. In that case use one real gate on the current map
        // as a temporary checkpoint; restore the persistent start-call after
        // MsgReqReBirth so this fallback never rewrites character progression.
        const SNATIVEID originalMap = actor.m_sStartMapID;
        const DWORD originalGate = actor.m_dwStartGate;
        const D3DXVECTOR3 originalPosition = actor.m_vStartPos;
        const RanLife::TownSettings& town = RanLife::GetTownSettings();
        const bool townRole = RanLife::GetTownRole(actor) != RanLife::TOWN_HUNTER;
        const RanLife::HuntDeployment* deployment=field.GetRanLifeDeployment(actor.GetRanLifeUserNum());
        bool localFallback = actor.CheckStartMap() == FALSE;
        if (deployment)
        {
            // RequestReBirth resolves a fresh monster-area point on this exact
            // deployment map. Do not send a dead hunter back to an NPC gate.
            actor.m_sStartMapID.dwID=deployment->map;
            actor.m_dwStartGate=UINT_MAX;
            actor.m_vStartPos=actor.m_vPos;
        }
        else if (townRole)
        {
            RanLife::Point destination;
            RanLife::UInt32 gate = 0;
            if (!RanLife::ResolveTownSpawn(field, actor.GetUserID(),
                actor.m_dwCharID, destination, gate)) return false;
            actor.m_sStartMapID = SNATIVEID(WORD(town.mapMain), WORD(town.mapSub));
            actor.m_dwStartGate = gate;
            actor.m_vStartPos = D3DXVECTOR3(destination.x, destination.y, destination.z);
        }
        else if (localFallback)
        {
            PDXLANDGATE first = actor.m_pLandMan->GetLandGateMan().GetListLandGate();
            if (!first) return false;
            DWORD gateCount = 0;
            for (PDXLANDGATE gate=first; gate; gate=gate->m_pNext) ++gateCount;
            PDXLANDGATE selected = first;
            DWORD offset = gateCount ? actor.m_dwCharID % gateCount : 0;
            while (offset-- && selected->m_pNext) selected = selected->m_pNext;
            actor.m_sStartMapID = actor.m_sMapID;
            actor.m_dwStartGate = selected->GetGateID();
            actor.m_vStartPos = actor.m_vPos;
        }
        actor.StopRanLifeCombat();
        GLMSG::SNETPC_REQ_REBIRTH request;
        request.bRegenEntryFailed = false;
        actor.MsgProcess((NET_MSG_GENERIC*)&request);
        const bool revived = !actor.IsSTATE(EM_ACT_DIE);
        if (localFallback || townRole || deployment)
        {
            actor.m_sStartMapID = originalMap;
            actor.m_dwStartGate = originalGate;
            actor.m_vStartPos = originalPosition;
        }
        if (revived) TryCompleteClientlessFieldEntry(actor);
        return revived;
    }

    bool TryPhase ( GLGaeaServer& field, GLChar& actor,
        SRANLIFE_MAINTENANCE_STATE& state, BYTE phase, DWORD now )
    {
        switch (phase)
        {
        case RANLIFE_PHASE_LEVEL_UP:
            return TryLevelUp(actor);
        case RANLIFE_PHASE_ALLOCATE_STATS:
            return TryAllocateStats(actor);
        case RANLIFE_PHASE_AUTO_LEARN_SKILL:
            return TryAutoLearnSkill(actor);
        case RANLIFE_PHASE_PICKUP_MONEY:
            return TryPickup(actor, CROW_MONEY);
        case RANLIFE_PHASE_PICKUP_ITEM:
            return TryPickup(actor, CROW_ITEM);
        case RANLIFE_PHASE_LEARN_SKILL:
            return TryLearnSkill(actor);
        case RANLIFE_PHASE_UPGRADE_SKILL:
            return TryUpgradeSkill(actor);
        case RANLIFE_PHASE_OPEN_BOX:
            return TryOpenInventoryBox(actor);
        case RANLIFE_PHASE_EQUIP_UPGRADE:
            return TryEquipUpgrade(actor);
        case RANLIFE_PHASE_ACCEPT_QUEST:
            if (!IsTickReady(now, state.nextQuestTick)) return false;
            state.nextQuestTick = now + RANLIFE_QUEST_RETRY_DELAY;
            return TryAcceptQuest(actor);
        case RANLIFE_PHASE_PROGRESS_QUEST:
            return TryProgressQuestTalk(actor);
        case RANLIFE_PHASE_COMPLETE_QUEST:
            return TryCompleteQuest(actor);
        case RANLIFE_PHASE_BUY_POTION:
            return RanLife::PotionServiceDetail::Enabled() ? false : TryBuyPotion(actor);
        case RANLIFE_PHASE_SELL_JUNK:
            return TrySellJunk(actor);
        case RANLIFE_PHASE_PRIVATE_MARKET:
            // Explicit hunting deployments must not switch themselves into
            // the legacy temporary sell-junk shop personality.
            if (field.GetRanLifeDeployment(actor.GetRanLifeUserNum())) return false;
            if (!IsTickReady(now, state.nextMarketTick)) return false;
            state.nextMarketTick = now + RANLIFE_MARKET_RETRY_DELAY;
            return TryOpenPrivateMarket(field, actor, state, now);
        default:
            return false;
        }
    }

    bool TryHunterSupplyBeforeSupport(GLGaeaServer& field,GLChar& actor,DWORD now)
    {
        // A self-heal needs no charm, but the Shaman's buffs do. Refill must
        // get an idle opportunity before another heal takes this whole slice.
        // Native effects and an active animation keep their existing owner.
        return actor.IsACTION(GLAT_IDLE) && !actor.m_actorMove.PathIsActive() &&
            !RanLife::HasHunterPartySupportPending(field,actor) &&
            RanLife::HunterSupplyRefillDue(actor,now) && !RanLife::HasHunterEmergencyHealReady(field,actor) &&
            RanLife::MaintainHunterSupply(field,actor,now);
    }

    void MaintainActor ( GLGaeaServer& field, GLChar& actor,
        SRANLIFE_MAINTENANCE_STATE& state, DWORD now )
    {
        if (!actor.IsRanLifePersistent() || !actor.m_pLandMan ||
            field.IsReserveServerStop() || actor.IsSTATE(EM_REQ_LOGOUT))
            return;

        RanLife::PublishHunterFieldState(field,actor,now);
        if (RanLife::GMEventOwnsActor(actor) && !actor.IsSTATE(EM_ACT_DIE) && !actor.IsSTATE(EM_GETVA_AFTER))
            TryCompleteClientlessFieldEntry(actor);
        if (RanLife::GMEventFrameActor(field,actor,now))
        { state.nextActionTick=now+RANLIFE_MAINTENANCE_ACTION_DELAY; return; }

        if (RanLife::IsCommerceBusy(actor))
        { state.nextActionTick=now+RANLIFE_MAINTENANCE_ACTION_DELAY; return; }

        const RanLife::TownRole townRole = RanLife::GetTownRole(actor);
        if (townRole==RanLife::TOWN_SHOP && RanLife::IsCommerceShop(actor))
        {
            field.StopRanLifeHunt(actor.m_dwCharID);
            if (actor.IsSTATE(EM_ACT_DIE)) TryRevive(field,actor);
            else if (!actor.IsSTATE(EM_GETVA_AFTER)) TryCompleteClientlessFieldEntry(actor);
            else if (!actor.m_sPMarket.IsOpen()) actor.StopRanLifeCombat();
            state.nextActionTick=now+1000;
            return; // Canonical commerce owns listings/open/close; AFK stays independent.
        }
        if (townRole != RanLife::TOWN_HUNTER)
        {
            // AFK and misplaced town roles never run hunter economy phases.
            if (actor.m_sPMarket.IsOpen())
            {
                GLMSG::SNETPC_PMARKET_CLOSE close;
                actor.MsgProcess((NET_MSG_GENERIC*)&close);
            }
            if (field.IsRanLifeHuntRegistered(actor.m_dwCharID))
                field.StopRanLifeHunt(actor.m_dwCharID);
            if (actor.IsSTATE(EM_ACT_DIE)) TryRevive(field, actor);
            else
            {
                if (!actor.IsSTATE(EM_GETVA_AFTER)) TryCompleteClientlessFieldEntry(actor);
                if (actor.IsSTATE(EM_GETVA_AFTER))
                {
                    if (actor.m_actorMove.PathIsActive() || actor.IsACTION(GLAT_MOVE) ||
                        actor.IsACTION(GLAT_ATTACK) || actor.IsACTION(GLAT_SKILL))
                        actor.StopRanLifeCombat();
                    if (townRole == RanLife::TOWN_AFK && !actor.IsServerAFK())
                    {
                        GLMSG::SNETPC_REQ_START_AFK_C2F start;
                        const HRESULT result = actor.MsgReqStartAFK((NET_MSG_GENERIC*)&start);
                        CConsoleMessage::GetInstance()->Write(
                            "RanLife town AFK start: user=%u char=%u map=%u/%u result=%s",
                            actor.GetRanLifeUserNum(), actor.m_dwCharID,
                            actor.m_sMapID.wMainID, actor.m_sMapID.wSubID,
                            SUCCEEDED(result) ? "ok" : "failed");
                    }
                }
            }
            state.nextActionTick = now + 1000;
            return;
        }

        if (MaintainPrivateMarket(field, actor, state, now)) return;

        if (TryRevive(field, actor))
        {
            state.nextActionTick = now + RANLIFE_MAINTENANCE_REVIVE_DELAY;
            return;
        }
        if (!actor.IsSTATE(EM_ACT_DIE) &&
            !actor.IsSTATE(EM_GETVA_AFTER) &&
            TryCompleteClientlessFieldEntry(actor))
        {
            state.nextActionTick = now + RANLIFE_MAINTENANCE_ACTION_DELAY;
            return;
        }
        if (actor.IsSTATE(EM_ACT_DIE) || !actor.IsSTATE(EM_GETVA_AFTER) ||
            !actor.IsValidBody())
        {
            state.nextActionTick = now + RANLIFE_MAINTENANCE_IDLE_DELAY;
            return;
        }
        // F6 recovery runs per actor frame; service handles the durable kit
        // and native paid restock before optional hunter economy work.
        // Native delayed damage retains the caster until its short delivery
        // window ends. Optional services must not Stop that queued cast.
        if (RanLife::HasHunterMobSkillPendingEffects(field,actor))
        { state.nextActionTick=now+RANLIFE_MAINTENANCE_ACTION_DELAY; return; }
                if (RanLife::MaintainActiveHunterSupply(field,actor,now))
        { state.nextActionTick=now+RANLIFE_MAINTENANCE_ACTION_DELAY; return; }
        // Give leveling priority over starting gear, medicine, or loot work.
        const bool trainFirst=RanLife::HunterLevelUpAllowed(true,actor.m_wLevel);
        if (trainFirst && !RanLife::IsHunterSupplyBusy(actor) &&
            !actor.m_sTrade.Valid() && !actor.m_sCONFTING.IsCONFRONTING() &&
            MaintainHunterProgression(field,actor))
        {
            if (actor.m_wLevel==RanLifeGm::EVENT_MAX_LEVEL)
                CConsoleMessage::GetInstance()->Write("RanLife hunter level: user=%u school=%u level=%u",
                    actor.GetRanLifeUserNum(),actor.m_wSchool,actor.m_wLevel);
            state.nextActionTick=now+RANLIFE_MAINTENANCE_ACTION_DELAY;
            return;
        }
        if (PvPGuildGear::Maintain(field,actor,now))
        { state.nextActionTick=now+RANLIFE_MAINTENANCE_ACTION_DELAY; return; }
if (RanLife::MaintainHunterPotions(field,actor,now))
        {
            // Medicine keeps combat paused, but must not monopolize the work
            // that can free its inventory space. At most one native bootstrap
            // action is attempted; the ordinary hunt-start path stays below
            // this return and cannot run while medicine is blocked.
            if (RanLife::PotionServiceDetail::BootstrapRequested(actor))
            {
                if (!TryOpenInventoryBox(actor)) TryEquipUpgrade(actor);
            }
            state.nextActionTick = now + RANLIFE_MAINTENANCE_ACTION_DELAY;
            return;
        }
        if (TryHunterSupplyBeforeSupport(field,actor,now))
        { state.nextActionTick=now+RANLIFE_MAINTENANCE_ACTION_DELAY; return; }
        if (RanLife::TryHunterPartySupport(field,actor,now) ||
            RanLife::MaintainHunterLoot(field,actor,now))
        {
            state.nextActionTick=now+RANLIFE_MAINTENANCE_ACTION_DELAY;
            return;
        }
        if (!trainFirst && MaintainHunterProgression(field,actor))
        {
            state.nextActionTick=now+RANLIFE_MAINTENANCE_ACTION_DELAY;
            return;
        }
        // Bootstrap the same starter rewards a human opens and equips before
        // entering combat. One action per maintenance slice keeps every
        // inventory mutation on the canonical Field message path.
        if (TryOpenInventoryBox(actor) || TryEquipUpgrade(actor))
        {
            state.nextActionTick = now + RANLIFE_MAINTENANCE_ACTION_DELAY;
            return;
        }
        if (RanLife::MaintainHunterSupply(field,actor,now))
        {
            state.nextActionTick=now+RANLIFE_MAINTENANCE_ACTION_DELAY;
            return;
        }

        // Reuse the bot's missing-buff priority at idle boundaries only. The
        // Field adapter owns classification, costs, targeting and throttling.
        if (RanLife::TryHunterF5BuffItem(actor,now) || actor.TryRanLifeSelfBuff(now))
        {
            state.nextActionTick = now + RANLIFE_MAINTENANCE_ACTION_DELAY;
            return;
        }

        // Level changes and the configured periodic check may choose another
        // local PvE map from the levels of its live normal monsters. The
        // router persists the new desired map before normal maintenance
        // resumes, so restart restores the same assignment.
        if (field.TryRanLifeAutoRoute(&actor,now))
        {
            state.nextActionTick = now + RANLIFE_MAINTENANCE_REVIVE_DELAY;
            return;
        }

        // Event maps are an exclusive tactical mode. Never let the PvE hunt
        // state machine or economy phases issue a second, conflicting action.
        if (IsTacticalEventMap(actor))
        {
            MaintainTacticalActor(field, actor, state, now);
            return;
        }

        // An actor can be online before its PvE brain is ready (revive,
        // temporary action, market close, map arrival). Integrated mode keeps
        // retrying these actors instead of requiring another GM command.
        // Stop retains its population slot but clears the hunt binding, so
        // registration alone cannot prove that the brain is still running.
        // A settled idle actor may retry; Start rejects a still-bound brain.
        if (field.IsRanLifeHuntEnabled(actor.GetRanLifeUserNum()) &&
            (!field.IsRanLifeHuntRegistered(actor.m_dwCharID) ||
                (actor.IsACTION(GLAT_IDLE) && !actor.m_actorMove.PathIsActive())) &&
            !actor.VALID_HOLD_ITEM() &&
            actor.CanRunRanLifeHunt() &&
            field.StartRanLifeHunt(actor.m_dwCharID,
                field.GetRanLifeActorHuntRadius(actor.GetRanLifeUserNum())))
        {
            state.nextActionTick = now + RANLIFE_MAINTENANCE_ACTION_DELAY;
            return;
        }

        const BYTE phase = state.phase;
        state.phase = BYTE((state.phase + 1) % RANLIFE_PHASE_SIZE);
        if (TryPhase(field, actor, state, phase, now))
        {
            state.nextActionTick = now + RANLIFE_MAINTENANCE_ACTION_DELAY;
            return;
        }
        state.nextActionTick = now + RANLIFE_MAINTENANCE_IDLE_DELAY;
    }
}

bool RanLife::IsHunterPvPGuildGearUncertain(const GLChar& actor)
{
    const DWORD user=actor.GetRanLifeUserNum();
    if(user<RanLifeGm::EVENT_AI_FIRST || user>=RanLifeGm::EVENT_AI_FIRST+RanLifeGm::EVENT_AI_COUNT)
        return false;
    const PvPGuildGear::GrantState& state=PvPGuildGear::states[user-RanLifeGm::EVENT_AI_FIRST];
    return state.uncertain && PvPGuildGear::Current(actor,state);
}

BOOL RanLifePrepareStarterEquipment(GLChar& actor)
{
    if (!actor.IsRanLifePersistent()) return TRUE;
    return (TryOpenInventoryBox(actor) || TryEquipUpgrade(actor)) ? FALSE : TRUE;
}

BOOL RanLifePrepareRangedSupply(GLChar& actor)
{
    if (!actor.IsRanLifePersistent()) return TRUE;
    GLGaeaServer& field = GLGaeaServer::GetInstance();
    const DWORD user = actor.GetRanLifeUserNum();
    if (user < 20000 || user > 20499 || user != actor.m_dwCharID ||
        RanLife::GetTownRole(actor) != RanLife::TOWN_HUNTER ||
        !actor.m_pLandMan ||
        field.GetCharID(actor.m_dwCharID) != &actor ||
        field.GetChar(actor.m_dwGaeaID) != &actor ||
        field.GetByMapID(actor.m_sMapID) != actor.m_pLandMan ||
        !field.IsRanLifeHuntEnabled(user) ||
        !actor.CanRunRanLifeHunt() || !actor.IsACTION(GLAT_IDLE) ||
        actor.m_actorMove.PathIsActive() || actor.VALID_HOLD_ITEM() ||
        actor.m_sCONFTING.IsCONFRONTING()) return FALSE;

    SITEM* weapon = actor.GET_SLOT_ITEMDATA(actor.GetCurRHand());
    if (!weapon) return TRUE;
    EMITEM_TYPE supply;
    switch (weapon->sSuitOp.emAttack)
    {
    case ITEMATT_BOW: supply = ITEM_ARROW; break;
    case ITEMATT_SPEAR: supply = ITEM_CHARM; break;
    case ITEMATT_GUN:
    case ITEMATT_RAILGUN:
    case ITEMATT_PORTALGUN: supply = ITEM_BULLET; break;
    default: return TRUE;
    }

    const EMSLOT slot = actor.GetCurLHand();
    if (actor.VALID_SLOT_ITEM(slot))
    {
        SITEM* equipped = actor.GET_SLOT_ITEMDATA(slot);
        // Reload only when missing, depleted or incompatible. Price/grade is
        // irrelevant, and a healthy equipped stack is never churned.
        if (equipped && equipped->sBasicOp.emItemType == supply &&
            actor.GET_SLOT_ITEM(slot).wTurnNum) return TRUE;
        WORD reserveX = 0, reserveY = 0;
        // The canonical swap returns the previous item to the cursor. Reserve
        // an existing empty cell first; never risk dropping it in a full bag.
        if (!equipped || !actor.m_cInventory.FindInsrtable(
            equipped->sBasicOp.wInvenSizeX, equipped->sBasicOp.wInvenSizeY,
            reserveX, reserveY)) return FALSE;
    }

    GLInventory::CELL_MAP* items = actor.m_cInventory.GetItemList();
    GLInventory::CELL_MAP_ITER current = items->begin();
    const GLInventory::CELL_MAP_ITER end = items->end();
    for (; current != end; ++current)
    {
        SINVENITEM* inventoryItem = current->second;
        if (!inventoryItem || !inventoryItem->sItemCustom.wTurnNum) continue;
        const SITEMCUSTOM& custom = inventoryItem->sItemCustom;
        SITEM* item = GLItemMan::GetInstance().GetItem(custom.sNativeID);
        if (!item || item->sBasicOp.emItemType != supply ||
            !actor.CHECKSLOT_ITEM(custom.sNativeID, slot)) continue;
        if (custom.nidDISGUISE != SNATIVEID(false))
        {
            if (!actor.ACCEPT_ITEM(custom.sNativeID, custom.nidDISGUISE)) continue;
        }
        else if (!actor.ACCEPT_ITEM(custom.sNativeID)) continue;

        GLMSG::SNETPC_REQ_INVEN_TO_WEAR request;
        request.wPosX = inventoryItem->wPosX;
        request.wPosY = inventoryItem->wPosY;
        request.emSlot = slot;
        actor.MsgProcess((NET_MSG_GENERIC*)&request);
        // The handler can reject after picking the candidate up. Restore only
        // through its canonical inventory consumer; never discard/mint items.
        if (actor.VALID_HOLD_ITEM())
        {
            SITEM* held = GLItemMan::GetInstance().GetItem(
                actor.GET_HOLD_ITEM().sNativeID);
            WORD restoreX = request.wPosX, restoreY = request.wPosY;
            if (held && (actor.m_cInventory.IsInsertable(
                held->sBasicOp.wInvenSizeX, held->sBasicOp.wInvenSizeY,
                restoreX, restoreY) || actor.m_cInventory.FindInsrtable(
                held->sBasicOp.wInvenSizeX, held->sBasicOp.wInvenSizeY,
                restoreX, restoreY)))
            {
                GLMSG::SNETPC_REQ_HOLD_TO_INVEN restore;
                restore.wPosX = restoreX;
                restore.wPosY = restoreY;
                actor.MsgProcess((NET_MSG_GENERIC*)&restore);
            }
        }
        // One canonical wear attempt per idle slice; even success must defer
        // attack until the next slice observes the new authoritative state.
        return FALSE;
    }
    return FALSE;
}

void GLGaeaServer::FrameMoveRanLifeIntegratedMaintenance ( DWORD now )
{
    static DWORD lastFrameTick = 0;
    static DWORD slotCursor = 0;
    static std::vector<SRANLIFE_MAINTENANCE_STATE> states;

    if (now - lastFrameTick < RANLIFE_MAINTENANCE_INTERVAL) return;
    lastFrameTick = now;

    const DWORD maxClients = GetMaxClient();
    if (!maxClients) return;
    RanLife::MaintainCommerce(*this,now);
    if (states.size() != maxClients) states.resize(maxClients);
    if (slotCursor >= maxClients) slotCursor = 0;

    const DWORD slotBudget = maxClients < RANLIFE_MAINTENANCE_SLOT_BUDGET ?
        maxClients : RANLIFE_MAINTENANCE_SLOT_BUDGET;
    DWORD actors = 0;
    for (DWORD scanned = 0; scanned < slotBudget &&
        actors < RANLIFE_MAINTENANCE_ACTOR_BUDGET; ++scanned)
    {
        const DWORD slot = slotCursor;
        slotCursor = (slotCursor + 1) % maxClients;
        PGLCHAR actor = GetChar(slot);
        if (!actor || !actor->IsRanLifePersistent()) continue;
        ++actors;

        SRANLIFE_MAINTENANCE_STATE& state = states[slot];
        if (state.charID != actor->m_dwCharID) state.Reset(actor->m_dwCharID);
        if (!IsTickReady(now, state.nextActionTick)) continue;
        MaintainActor(*this, *actor, state, now);
    }
}

namespace
{
    bool ReadTownValue(const char* path, const char* key, const char* fallback,
        RanLife::UInt32 minimum, RanLife::UInt32 maximum, RanLife::UInt32& value,
        const char* section="Town")
    {
        char text[64] = {0};
        const DWORD length = GetPrivateProfileStringA(section, key, fallback,
            text, sizeof(text), path);
        return length < sizeof(text)-1 &&
            RanLife::ParseTownNumber(text, minimum, maximum, value);
    }
    bool ReadPlazaSigned(const char* path, const char* key, const char* fallback,
        int minimum, int maximum, int& value)
    {
        char text[64] = {0};
        const DWORD length=GetPrivateProfileStringA("Plaza",key,fallback,text,sizeof(text),path);
        return length < sizeof(text)-1 && RanLife::ParseTownSigned(text,minimum,maximum,value);
    }
}

namespace RanLife
{
    const TownSettings& GetTownSettings()
    {
        static TownSettings settings;
        static bool loaded = false;
        if (loaded) return settings;
        loaded = true;
        char path[MAX_PATH] = {0};
        const DWORD length = GetModuleFileNameA(NULL, path, MAX_PATH);
        if (!length || length >= MAX_PATH) return settings;
        char* file = strrchr(path, '\\');
        if (!file || FAILED(StringCchCopyA(file+1, MAX_PATH-(file+1-path), "RanLifeTown.ini")))
            return settings;
        UInt32 enabled = 0;
        const bool valid = ReadTownValue(path,"Enabled","0",0,1,enabled) &&
            ReadTownValue(path,"FirstIdentity","20000",20000,20499,settings.firstIdentity) &&
            ReadTownValue(path,"Shops","0",0,500,settings.shops) &&
            ReadTownValue(path,"AFK","0",0,500,settings.afk) &&
            ReadTownValue(path,"MapMain","22",0,65534,settings.mapMain) &&
            ReadTownValue(path,"MapSub","0",0,65534,settings.mapSub) &&
            ReadTownValue(path,"Gate","4294967295",0,0xFFFFFFFFU,settings.gate) &&
            ReadTownValue(path,"Spacing","20",10,100,settings.spacing) &&
            ReadTownValue(path,"Layout","0",0,1,settings.layout) &&
            ReadTownValue(path,"Columns","10",2,20,settings.plazaColumns,"Plaza") &&
            ReadTownValue(path,"Rows","10",2,20,settings.plazaRows,"Plaza") &&
            ReadTownValue(path,"ReferenceSlot","45",1,400,settings.referenceSlot,"Plaza") &&
            ReadTownValue(path,"PerimeterMargin","2",1,20,settings.perimeterMargin,"Plaza") &&
            ReadTownValue(path,"CenterInMiniCell","1",0,1,settings.centerInCell,"Plaza") &&
            ReadPlazaSigned(path,"ReferenceX","31",-100000,100000,settings.referenceX) &&
            ReadPlazaSigned(path,"ReferenceY","16",-100000,100000,settings.referenceY) &&
            ReadPlazaSigned(path,"ColumnX","-1",-32,32,settings.columnX) &&
            ReadPlazaSigned(path,"ColumnY","0",-32,32,settings.columnY) &&
            ReadPlazaSigned(path,"RowX","0",-32,32,settings.rowX) &&
            ReadPlazaSigned(path,"RowY","1",-32,32,settings.rowY);
        settings.enabled = enabled != 0;
        if (!valid || !settings.Valid())
        {
            settings = TownSettings();
            CConsoleMessage::GetInstance()->Write("RanLife town config: invalid; town roles disabled path=%s", path);
        }
        else CConsoleMessage::GetInstance()->Write(
            "RanLife town config: enabled=%u first=%u shops=%u afk=%u map=%u/%u spacing=%u sales=canonical-mob-drops layout=%u path=%s",
            settings.enabled ? 1 : 0, settings.firstIdentity, settings.shops,
            settings.afk, settings.mapMain, settings.mapSub, settings.spacing, settings.layout, path);
        return settings;
    }

    TownRole GetTownRole(const GLChar& actor)
    {
        return actor.IsRanLifePersistent() ?
            GetTownSettings().Role(actor.GetRanLifeUserNum(), actor.m_dwCharID) : TOWN_HUNTER;
    }

    bool ResolveTownSpawn(GLGaeaServer& field, UInt32 user, UInt32 character,
        Point& position, UInt32& gateID)
    {
        const TownSettings& settings = GetTownSettings();
        if (settings.Role(user, character) == TOWN_HUNTER) return false;
        const SNATIVEID mapID(WORD(settings.mapMain), WORD(settings.mapSub));
        GLLandMan* land = field.GetByMapID(mapID);
        PDXLANDGATE gate = NULL;
        if (land && settings.gate != 0xFFFFFFFFU)
            gate = land->GetLandGateMan().FindLandGate(settings.gate);
        else if (land)
            for (PDXLANDGATE next=land->GetLandGateMan().GetListLandGate(); next; next=next->m_pNext)
                if (next->GetStartPNum() && next->GetStartPos()) { gate=next; break; }
        NavigationMesh* mesh = land ? land->GetNavi() : NULL;
        if (!gate || !gate->GetStartPNum() || !gate->GetStartPos() || !mesh || land->IsInstantMap())
        {
            CConsoleMessage::GetInstance()->Write(
                "RanLife town spawn denied: char=%u map=%u/%u reason=map-gate-or-navmesh-unavailable",
                character, settings.mapMain, settings.mapSub);
            return false;
        }
        const D3DXVECTOR3 anchor = gate->GetStartPos()[0];
        if (!Point(anchor.x,anchor.y,anchor.z).IsValid()) return false;
        const DWORD anchorCell = mesh->FindClosestCell(anchor);
        if (!mesh->GetCell(anchorCell)) return false;
        float mapOriginX=0, mapOriginZ=0;
        if (settings.layout)
        {
            if (land->GetMapAxisInfo().GetMapSizeX() <= 0 ||
                land->GetMapAxisInfo().GetMapSizeY() <= 0) return false;
            land->GetMapAxisInfo().MapPos2MiniPos(0,0,mapOriginX,mapOriginZ);
        }
        const float separation = float(settings.spacing) * 0.75f;
        const UInt32 ordinal=user-settings.firstIdentity;
        for (UInt32 attempt=0; attempt<settings.SpawnAttempts(ordinal); ++attempt)
        {
            Point candidate;
            if (settings.layout)
            {
                const Point mini=settings.PlazaMapPoint(ordinal,attempt);
                candidate=Point(mapOriginX+mini.x*50.0f,anchor.y,mapOriginZ+mini.z*50.0f);
            }
            else candidate=settings.Candidate(Point(anchor.x,anchor.y,anchor.z),ordinal,attempt);
            if (!candidate.IsValid()) continue;
            D3DXVECTOR3 upper(candidate.x,candidate.y+10,candidate.z);
            D3DXVECTOR3 lower(candidate.x,candidate.y-10,candidate.z), ground(0,0,0);
            DWORD cell = 0;
            BOOL hit = FALSE;
            mesh->IsCollision(upper,lower,ground,cell,hit);
            if (!hit || !mesh->GetCell(cell) || !Point(ground.x,ground.y,ground.z).IsValid() ||
                fabs(ground.y-anchor.y)>8.0f) continue;
            bool reachable=mesh->LineOfSightTest(anchorCell,anchor,cell,ground) &&
                !land->IsLayerSimpleCollision(anchor,ground);
            if (!reachable && settings.layout)
            {
                // Plaza tiles need not have a direct sight-line to the entry gate.
                // Validate the actual navmesh route rather than falling back to it.
                NavigationPath route;
                if (mesh->BuildNavigationPath(route,anchorCell,anchor,cell,ground) &&
                    !route.WaypointList().empty() && route.WaypointList().size() <= 512)
                {
                    reachable=true;
                    D3DXVECTOR3 previous=anchor;
                    NavigationPath::WAYPOINT_LIST::const_iterator it=route.WaypointList().begin();
                    for (; it!=route.WaypointList().end(); ++it)
                    {
                        if (land->IsLayerSimpleCollision(previous,it->Position)) { reachable=false; break; }
                        previous=it->Position;
                    }
                    if (reachable && land->IsLayerSimpleCollision(previous,ground)) reachable=false;
                }
            }
            if (!reachable) continue;
            bool occupied = false;
            for (DWORD slot=0; slot<field.GetMaxClient(); ++slot)
            {
                PGLCHAR other = field.GetChar(slot);
                if (!other || other->m_sMapID != mapID ||
                    (other->IsRanLifePersistent() && other->m_dwCharID == character)) continue;
                const D3DXVECTOR3 delta = other->GetPosition() - ground;
                if (D3DXVec3LengthSq(&delta) < separation*separation) { occupied=true; break; }
            }
            if (occupied) continue;
            position = Point(ground.x,ground.y,ground.z);
            gateID = gate->GetGateID();
            if (settings.layout)
            {
                int mapX=0, mapY=0;
                land->GetMapAxisInfo().Convert2MapPos(ground.x,ground.z,mapX,mapY);
                CConsoleMessage::GetInstance()->Write(
                    "RanLife plaza placement: char=%u role=%s slot=%u minimap=%d/%d attempt=%u",
                    character,ordinal<settings.shops ? "shop" : "afk",
                    settings.PlazaSlot(ordinal,attempt),mapX,mapY,attempt);
            }
            return true;
        }
        CConsoleMessage::GetInstance()->Write(
            "RanLife town spawn denied: char=%u map=%u/%u reason=no-free-walkable-position",
            character, settings.mapMain, settings.mapSub);
        return false;
    }

    void StatusTown(GLGaeaServer& field)
    {
        const TownSettings& settings = GetTownSettings();
        if (!settings.enabled) return;
        DWORD shops=0, afk=0, placed=0, wrongMap=0, open=0, dead=0;
        const SNATIVEID mapID(WORD(settings.mapMain),WORD(settings.mapSub));
        for (DWORD slot=0; slot<field.GetMaxClient(); ++slot)
        {
            PGLCHAR actor = field.GetChar(slot);
            if (!actor) continue;
            const TownRole role = GetTownRole(*actor);
            if (role == TOWN_HUNTER) continue;
            if (role == TOWN_SHOP) { ++shops; if (actor->m_sPMarket.IsOpen()) ++open; }
            else ++afk;
            if (actor->m_sMapID == mapID) ++placed; else ++wrongMap;
            if (actor->IsSTATE(EM_ACT_DIE)) ++dead;
        }
        CConsoleMessage::GetInstance()->Write(
            "RanLife town status: map=%u/%u configured-shop=%u configured-afk=%u loaded-shop=%u loaded-afk=%u placed=%u wrong-map=%u shop-open=%u waiting-stock=%u dead=%u sales=canonical-mob-drops layout=%u",
            settings.mapMain,settings.mapSub,settings.shops,settings.afk,shops,afk,
            placed,wrongMap,open,shops-open,dead,settings.layout);
    }
}
