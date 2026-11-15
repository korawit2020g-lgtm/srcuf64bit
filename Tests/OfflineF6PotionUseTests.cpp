#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include "PotionDrugEnum.h"
#include "F6PotionRules.h"

enum {EMACTIONQUICK_SIZE = 11, EMACT_SLOT_DRUG = 1, ITEM_CURE = 2};
namespace RANPARAM {static bool bUseAutoPotion = true;}
struct SNATIVEID
{
    DWORD dwID;
    explicit SNATIVEID(DWORD id = 0) : dwID(id) {}
};
struct SACTION_SLOT
{
    SNATIVEID sNID;
    WORD wACT;
    bool valid;
    SACTION_SLOT() : wACT(EMACT_SLOT_DRUG), valid(false) {}
    bool VALID() const { return valid; }
};
struct SITEM
{
    struct Basic {int emItemType; SNATIVEID sNativeID;} sBasicOp;
    struct Drug {EMITEM_DRUG emDrug;} sDrugOp;
    SITEM() {sBasicOp.emItemType = ITEM_CURE; sDrugOp.emDrug = ITEM_DRUG_HP;}
};
struct SINVENITEM
{
    WORD wPosX, wPosY;
    struct Custom {SNATIVEID sNativeID; WORD wTurnNum;} sItemCustom;
};
struct GLItemMan
{
    SITEM* item;
    GLItemMan() : item(NULL) {}
    static GLItemMan& GetInstance() {static GLItemMan instance; return instance;}
    SITEM* GetItem(SNATIVEID id)
    {return item && item->sBasicOp.sNativeID.dwID == id.dwID ? item : NULL;}
};
struct Inventory
{
    SINVENITEM item;
    bool present;
    unsigned positionLookups;
    Inventory() : present(true), positionLookups(0)
    {item.wPosX = 3; item.wPosY = 7; item.sItemCustom.wTurnNum = 12;}
    SINVENITEM* FindItem(SNATIVEID id)
    {return present && item.sItemCustom.sNativeID.dwID == id.dwID ? &item : NULL;}
    SINVENITEM* FindPosItem(WORD x, WORD y)
    {++positionLookups;return present && item.wPosX == x && item.wPosY == y ? &item : NULL;}
};
struct NET_MSG_GENERIC {DWORD size;};
namespace GLMSG
{
    struct SNETPC_REQ_INVENDRUG
    {
        NET_MSG_GENERIC nmg;
        WORD wPosX, wPosY;
        SNETPC_REQ_INVENDRUG() : wPosX(0xffff), wPosY(0xffff) {nmg.size = sizeof(*this);}
    };
}
struct Land {bool m_bPVPTyrannyMap, blockHP; Land() : m_bPVPTyrannyMap(false), blockHP(false) {}};
struct GLChar;
namespace OfflinePlayer
{
    static bool trace = false;
    bool HumanPotionTraceDue(GLChar&, DWORD) {return trace;}
}
struct CDebugSet
{
    static unsigned calls;
    static void ToFileWithTime(const char*, const char*, ...) {++calls;}
};
unsigned CDebugSet::calls = 0;

struct GLChar
{
    struct Resource {int wNow, wMax; Resource() : wNow(40), wMax(100) {}};
    Resource m_sHP, m_sMP, m_sSP;
    struct Settings {int m_nHPSet, m_nMPSet, m_nSPSet;} m_pAutoPotion;
    SACTION_SLOT m_sACTIONQUICK[EMACTIONQUICK_SIZE];
    Land land;
    Land* m_pLandMan;
    Inventory m_cInventory;
    DWORD m_dwCharID;
    bool body, m_bProhibitPotion, eligible, cool, denyRequest;
    unsigned calls, successes, eligibilityChecks;
    WORD requestedX, requestedY;
    GLChar() : m_pLandMan(&land), m_dwCharID(2), body(true), m_bProhibitPotion(false),
        eligible(true), cool(false), denyRequest(false), calls(0), successes(0),
        eligibilityChecks(0), requestedX(0xffff), requestedY(0xffff)
    {m_pAutoPotion.m_nHPSet = m_pAutoPotion.m_nMPSet = m_pAutoPotion.m_nSPSet = 50;}
    bool IsValidBody() const {return body;}
    bool SIMPLE_CHECK_ITEM(SNATIVEID id)
    {++eligibilityChecks;return eligible && id.dwID == m_sACTIONQUICK[0].sNID.dwID;}
    bool IsCoolTime(SNATIVEID) const {return cool;}
    DWORD GetUserID() const {return 152;}
    HRESULT MsgReqInvenDrug(NET_MSG_GENERIC* nmg)
    {
        ++calls;
        GLMSG::SNETPC_REQ_INVENDRUG* request = reinterpret_cast<GLMSG::SNETPC_REQ_INVENDRUG*>(nmg);
        requestedX = request->wPosX;requestedY = request->wPosY;
        if (nmg->size != sizeof(*request)) return E_FAIL;
        SINVENITEM* item = m_cInventory.FindPosItem(requestedX, requestedY);
        if (!item || denyRequest || cool) return E_FAIL;
        SITEM* definition = GLItemMan::GetInstance().GetItem(item->sItemCustom.sNativeID);
        if (!definition) return E_FAIL;
        const EMITEM_DRUG drug = definition->sDrugOp.emDrug;
        const bool hp = drug == ITEM_DRUG_HP || drug == ITEM_DRUG_HP_MP || drug == ITEM_DRUG_HP_MP_SP;
        const bool mp = drug == ITEM_DRUG_MP || drug == ITEM_DRUG_HP_MP || drug == ITEM_DRUG_MP_SP || drug == ITEM_DRUG_HP_MP_SP;
        const bool sp = drug == ITEM_DRUG_SP || drug == ITEM_DRUG_MP_SP || drug == ITEM_DRUG_HP_MP_SP;
        if (hp && land.blockHP) return E_FAIL;
        if (hp) m_sHP.wNow = m_sHP.wMax;
        if (mp) m_sMP.wNow = m_sMP.wMax;
        if (sp) m_sSP.wNow = m_sSP.wMax;
        --item->sItemCustom.wTurnNum;
        if (!item->sItemCustom.wTurnNum) m_cInventory.present = false;
        cool = true;++successes;
        return S_OK;
    }
    void Use(int nIndex)
    {
#include "OfflineF6PotionUse.inl"
    }
};

struct Fixture
{
    SITEM item;
    GLChar actor;
    Fixture()
    {
        RANPARAM::bUseAutoPotion = true;OfflinePlayer::trace = false;CDebugSet::calls = 0;
        item.sBasicOp.sNativeID = SNATIVEID(0x00990007);
        GLItemMan::GetInstance().item = &item;
        actor.m_sACTIONQUICK[0].valid = true;
        actor.m_sACTIONQUICK[0].sNID = item.sBasicOp.sNativeID;
        actor.m_cInventory.item.sItemCustom.sNativeID = item.sBasicOp.sNativeID;
    }
};
static unsigned g_checks = 0;
static void Check(bool value, const char* label)
{
    ++g_checks;
    if (!value) {fprintf(stderr, "FAIL: %s\n", label);exit(1);}
}
static void Unchanged(const Fixture& f, const char* label)
{Check(f.actor.m_sHP.wNow == 40 && f.actor.m_sMP.wNow == 40 &&
    f.actor.m_sSP.wNow == 40 && f.actor.m_cInventory.item.sItemCustom.wTurnNum == 12, label);}

int main()
{
    {Fixture f;f.actor.Use(0);
        Check(f.actor.calls == 1 && f.actor.successes == 1, "one canonical inventory request");
        Check(f.actor.requestedX == 3 && f.actor.requestedY == 7, "request uses actual inventory coordinates");
        Check(f.actor.eligibilityChecks == 1, "normal F6 item eligibility is checked");
        Check(f.actor.m_sHP.wNow == 100 && f.actor.m_cInventory.item.sItemCustom.wTurnNum == 11,
            "canonical handler owns recovery and exactly one consumption");
        f.actor.Use(0);Check(f.actor.calls == 1, "canonical cooldown prevents repeat consumption");}
    {Fixture f;RANPARAM::bUseAutoPotion = false;f.actor.Use(0);
        Check(f.actor.calls == 0, "global F6 potion switch respected");Unchanged(f, "disabled causes no mutations");}
    {Fixture f;f.actor.Use(-1);f.actor.Use(EMACTIONQUICK_SIZE);
        Check(f.actor.calls == 0, "slot bounds checked before reading slot");}
    {Fixture f;f.actor.body = false;f.actor.Use(0);Check(!f.actor.calls, "invalid body blocked");}
    {Fixture f;f.actor.m_sHP.wNow = 0;f.actor.Use(0);Check(!f.actor.calls, "dead body cannot consume");}
    {Fixture f;f.actor.m_bProhibitPotion = true;f.actor.Use(0);Check(!f.actor.calls, "prohibit-potion debuff respected");}
    {Fixture f;f.actor.m_sACTIONQUICK[0].valid = false;f.actor.Use(0);Check(!f.actor.calls, "empty quick slot blocked");}
    {Fixture f;f.actor.m_sACTIONQUICK[0].wACT = 7;f.actor.Use(0);Check(!f.actor.calls, "non-drug action blocked");}
    {Fixture f;GLItemMan::GetInstance().item = NULL;f.actor.Use(0);Check(!f.actor.calls, "unknown item blocked");}
    {Fixture f;f.item.sBasicOp.emItemType = 99;f.actor.Use(0);Check(!f.actor.calls, "non-cure item blocked");}
    {Fixture f;f.actor.eligible = false;f.actor.Use(0);Check(!f.actor.calls, "canonical F6 item eligibility enforced");}
    {Fixture f;f.actor.m_cInventory.present = false;f.actor.Use(0);
        Check(!f.actor.calls, "configured but absent item cannot be fabricated");}
    {Fixture f;f.actor.cool = true;f.actor.Use(0);Check(!f.actor.calls, "existing item cooldown respected");}
    {Fixture f;f.actor.m_sHP.wNow = 51;f.actor.Use(0);Check(!f.actor.calls, "above threshold does not consume");}
    {Fixture f;f.actor.denyRequest = true;f.actor.Use(0);
        Check(f.actor.calls == 1 && f.actor.successes == 0, "canonical failure propagates without fabricated success");
        Unchanged(f, "request failure leaves recovery and stack untouched");}
    {Fixture f;f.actor.land.blockHP = true;f.actor.Use(0);
        Check(f.actor.calls == 1 && !f.actor.successes, "canonical handler retains map HP restriction");
        Unchanged(f, "map rejection cannot be bypassed by direct recovery");}
    {Fixture f;f.actor.land.m_bPVPTyrannyMap = true;f.actor.Use(0);
        Check(!f.actor.calls, "F6 HP trigger suppressed on Tyranny map");}
    {Fixture f;f.actor.m_pLandMan = NULL;f.actor.Use(0);Check(!f.actor.calls, "missing land cannot trigger HP potion");}
    {Fixture f;f.item.sDrugOp.emDrug = ITEM_DRUG_HP_MP;f.actor.m_sHP.wNow = 100;f.actor.Use(0);
        Check(f.actor.calls == 1 && f.actor.successes == 1, "combined drug responds to MP with HP full");
        Check(f.actor.m_sHP.wNow == 100 && f.actor.m_sMP.wNow == 100 &&
            f.actor.m_cInventory.item.sItemCustom.wTurnNum == 11, "one combined drug recovers through one canonical call");}
    {Fixture f;f.item.sDrugOp.emDrug = ITEM_DRUG_HP_MP;f.actor.land.m_bPVPTyrannyMap = true;
        f.actor.m_sHP.wNow = 100;f.actor.Use(0);
        Check(f.actor.calls == 1, "HP-disabled map leaves F6 combined MP trigger eligible for canonical validation");}
    {Fixture f;f.item.sDrugOp.emDrug = ITEM_DRUG_MP_SP;f.actor.m_sMP.wNow = 100;f.actor.Use(0);
        Check(f.actor.calls == 1 && f.actor.m_sSP.wNow == 100, "MP/SP drug responds to SP independently");}
    {Fixture f;f.item.sDrugOp.emDrug = ITEM_DRUG_HP_MP_SP;f.actor.m_sHP.wNow = 100;
        f.actor.m_sMP.wNow = 100;f.actor.Use(0);Check(f.actor.calls == 1, "triple drug responds to SP independently");}
    {Fixture f;f.item.sDrugOp.emDrug = ITEM_DRUG_HP_CURE;f.actor.Use(0);
        Check(!f.actor.calls, "new offline path does not silently add F6-unsupported drug categories");}
    {Fixture f;OfflinePlayer::trace = true;f.actor.m_cInventory.item.sItemCustom.wTurnNum = 1;
        f.actor.Use(0);Check(f.actor.successes == 1 && !f.actor.m_cInventory.present,
            "last item may be removed by handler safely");
        Check(CDebugSet::calls == 1 && f.actor.m_cInventory.positionLookups == 2,
            "post-use trace resolves coordinates again after removal");}
    printf("Actual offline F6 production include: %u behavior checks passed\n", g_checks);
    return 0;
}
