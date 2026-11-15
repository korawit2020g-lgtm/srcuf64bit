#ifndef OFFLINE_PLAYER_PET_SAVE_RUNTIME
#define OFFLINE_PLAYER_PET_SAVE_RUNTIME

// Included once by the Field coordinator. This message is in-process only:
// never dispatch it from a socket or use it as a network acknowledgement.
#include <limits.h>

namespace OfflinePetSaveDetail
{
    static const EMNET_MSG NET_MSG_OFFLINE_PET_SAVE_LOCAL=EMNET_MSG(NET_MSG_BASE+3995);

    struct Snapshot
    {
        DWORD user,character,actor,map,pet;
        int full;
        CByteStream equipment;
        SNATIVEID skillA,skillB,skillC;

        Snapshot() : user(0),character(0),actor(GAEAID_NULL),map(DWORD(-1)),pet(0),full(0),
            skillA(NATIVEID_NULL()),skillB(NATIVEID_NULL()),skillC(NATIVEID_NULL()) {}

        bool Capture(GLChar& owner)
        {
            // Failed capture must not leave a previous pet eligible for saving.
            *this=Snapshot();
            GLGaeaServer& world=GLGaeaServer::GetInstance();
            if (!owner.GetUserID() || !owner.m_dwCharID ||
                owner.m_dwCharID>DWORD(INT_MAX) || owner.IsServerAI() ||
                owner.IsRanLifePersistent() || !owner.m_pLandMan ||
                world.GetChar(owner.m_dwGaeaID)!=&owner ||
                world.GetCharID(owner.m_dwCharID)!=&owner || owner.m_bGetPetFromDB)
                return false;
            if (owner.m_dwPetGUID==GAEAID_NULL) return true;

            PGLPETFIELD current=world.GetPET(owner.m_dwPetGUID);
            if (!current || current->m_dwGUID!=owner.m_dwPetGUID ||
                current->m_pOwner!=&owner || current->m_dwOwner!=owner.m_dwGaeaID ||
                current->m_dwOwnerCharID!=owner.m_dwCharID ||
                current->m_sMapID.dwID!=owner.m_sMapID.dwID ||
                (current->IsValid() && current->m_pLandMan!=owner.m_pLandMan) ||
                !current->GetPetID() || current->GetPetID()>DWORD(INT_MAX) || current->m_nFull<0)
                return false;

            // Hunger dismissal keeps a resident, invalid pet until logout. It
            // must still be saved, even though initial admission requires an
            // active pet. Never keep that actor/pet pointer in the DB job.
            Snapshot captured;
            captured.user=owner.GetUserID();captured.character=owner.m_dwCharID;
            captured.actor=owner.m_dwGaeaID;captured.map=owner.m_sMapID.dwID;
            captured.pet=current->GetPetID();captured.full=current->m_nFull;
            captured.skillA=current->m_sActiveSkillID_A;
            captured.skillB=current->m_sActiveSkillID_B;
            captured.skillC=current->m_sActiveSkillID_C;
            if (!current->GETPUTONITEMS_BYBUF(captured.equipment) || captured.equipment.IsEmpty())
                return false;
            *this=captured;
            return true;
        }
    };

    struct Result
    {
        NET_MSG_GENERIC nmg;
        OfflinePlayer::Control owner;
        DWORD sequence;
        bool success;
        Result() : sequence(0),success(false)
        { nmg.dwSize=sizeof(*this);nmg.nType=NET_MSG_OFFLINE_PET_SAVE_LOCAL; }
    };

    class Save : public CDbAction
    {
        CFieldServer* field;
        Snapshot snapshot;
        Result result;
    public:
        Save(CFieldServer* target,const OfflinePlayer::Control& owner,
            const Snapshot& captured,DWORD sequence) : field(target),snapshot(captured)
        { result.owner=owner;result.sequence=sequence; }

        virtual int Execute(CServer* server)
        {
            // The executor's target must still be this owning Field. A DB
            // error is reported to its coordinator, never treated as a drain.
            if (!field || server!=field) return NET_ERROR;
            bool saved=false;
            if (m_pDbManager)
            {
                saved=m_pDbManager->SetPetFull(snapshot.character,snapshot.pet,snapshot.full)==DB_OK;
                if (saved) saved=m_pDbManager->SetPetInven(snapshot.character,snapshot.pet,snapshot.equipment)==DB_OK;
                if (saved && snapshot.skillA!=NATIVEID_NULL())
                    saved=m_pDbManager->SetPetSkill(snapshot.character,snapshot.pet,3,
                        snapshot.skillA.wMainID,snapshot.skillA.wSubID,0,0,1)==DB_OK;
                if (saved && snapshot.skillB!=NATIVEID_NULL())
                    saved=m_pDbManager->SetPetSkill(snapshot.character,snapshot.pet,3,
                        snapshot.skillB.wMainID,snapshot.skillB.wSubID,0,0,2)==DB_OK;
                if (saved && snapshot.skillC!=NATIVEID_NULL())
                    saved=m_pDbManager->SetPetSkill_C(snapshot.character,snapshot.pet,
                        snapshot.skillC.wMainID,snapshot.skillC.wSubID,true)==DB_OK;
            }
            result.success=saved;
            return field->InsertMsg(0,&result);
        }
    };

    bool Queue(CFieldServer* field,const OfflinePlayer::Control& owner,
        const Snapshot& snapshot,DWORD sequence)
    {
        if (!field || !sequence || !snapshot.pet || snapshot.pet>DWORD(INT_MAX) ||
            !snapshot.character || snapshot.character>DWORD(INT_MAX) || snapshot.full<0 ||
            snapshot.user!=owner.user || snapshot.character!=owner.character ||
            snapshot.actor!=owner.fieldActor ||
            (owner.mode!=OfflinePlayer::WIRE_BOT && owner.mode!=OfflinePlayer::WIRE_AFK)) return false;
        // Legacy CByteStream::IsEmpty is not const; inspect a detached copy.
        CByteStream equipment(snapshot.equipment);
        if (equipment.IsEmpty()) return false;
        GLDBMan* database=GLGaeaServer::GetInstance().GetDBMan();
        if (!database) return false;
        // AddJob supplies the DB-manager context and uses the canonical FIFO.
        database->AddJob(new Save(field,owner,snapshot,sequence));
        return true;
    }
}

#endif
