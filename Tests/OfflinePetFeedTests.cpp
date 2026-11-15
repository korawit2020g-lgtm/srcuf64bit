#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include "OfflinePetItemEnums.h"
#include "PetFeedRules.h"

struct SNATIVEID
{
    DWORD dwID;
    explicit SNATIVEID(DWORD id=0) : dwID(id) {}
};
struct SITEM
{
    struct Basic {EMITEM_TYPE emItemType;SNATIVEID sNativeID;} sBasicOp;
    struct Drug {EMITEM_DRUG emDrug;WORD wCureVolume;BOOL bRatio,bInstance;} sDrugOp;
    SITEM()
    {sBasicOp.emItemType=ITEM_PET_FOOD;sDrugOp.emDrug=ITEM_DRUG_HP;
     sDrugOp.wCureVolume=30;sDrugOp.bRatio=sDrugOp.bInstance=TRUE;}
};
struct SINVENITEM
{
    WORD wPosX,wPosY;
    struct Custom {SNATIVEID sNativeID;WORD wTurnNum;} sItemCustom;
};
struct Inventory
{
    SINVENITEM item;
    bool present;
    unsigned searches;
    Inventory() : present(true),searches(0)
    {item.wPosX=3;item.wPosY=7;item.sItemCustom.wTurnNum=12;}
    SINVENITEM* FindItem(SNATIVEID id)
    {++searches;return present && item.sItemCustom.sNativeID.dwID==id.dwID?&item:NULL;}
};
struct GLItemMan
{
    SITEM* item;
    GLItemMan() : item(NULL) {}
    static GLItemMan& GetInstance() {static GLItemMan instance;return instance;}
    SITEM* GetItem(SNATIVEID id)
    {return item && item->sBasicOp.sNativeID.dwID==id.dwID?item:NULL;}
};
struct MapID {DWORD dwID;MapID() : dwID(27) {}};
struct GLChar
{
    DWORD m_dwGaeaID,m_dwPetGUID,user,character;
    MapID m_sMapID;
    Inventory m_cInventory;
    bool eligible,cool,rejectConsumption;
    unsigned eligibilityChecks,cooldownChecks,consumes,dirtyWrites;
    WORD requestedX,requestedY;
    GLChar() : m_dwGaeaID(7),m_dwPetGUID(31),user(152),character(2),
        eligible(true),cool(false),rejectConsumption(false),eligibilityChecks(0),
        cooldownChecks(0),consumes(0),dirtyWrites(0),requestedX(0xffff),requestedY(0xffff) {}
    DWORD GetUserID() const {return user;}
    DWORD GetCharID() const {return character;}
    bool SIMPLE_CHECK_ITEM(SNATIVEID id)
    {++eligibilityChecks;return eligible && id.dwID==m_cInventory.item.sItemCustom.sNativeID.dwID;}
    bool IsCoolTime(SNATIVEID) {++cooldownChecks;return cool;}
    bool DoDrugInvenItem(WORD x,WORD y)
    {
        ++consumes;requestedX=x;requestedY=y;
        if(rejectConsumption || !m_cInventory.present || !m_cInventory.item.sItemCustom.wTurnNum ||
            x!=m_cInventory.item.wPosX || y!=m_cInventory.item.wPosY) return false;
        --m_cInventory.item.sItemCustom.wTurnNum;
        if(!m_cInventory.item.sItemCustom.wTurnNum)m_cInventory.present=false;
        ++dirtyWrites;cool=true;return true;
    }
};
struct GLPetField
{
    GLChar* m_pOwner;
    DWORD m_dwOwner,m_dwOwnerCharID,m_dwGUID,id;
    MapID m_sMapID;
    int m_nFull;
    float m_fTIMER;
    bool valid,rejectIncrease,noIncrease;
    unsigned increaseCalls;
    GLPetField() : m_pOwner(NULL),m_dwOwner(7),m_dwOwnerCharID(2),m_dwGUID(31),id(219),
        m_nFull(10),m_fTIMER(19.0f),valid(true),rejectIncrease(false),noIncrease(false),increaseCalls(0) {}
    bool IsValid() const {return valid;}
    DWORD GetPetID() const {return id;}
    bool IncreaseFull(WORD volume,BOOL ratio)
    {
        ++increaseCalls;
        if(rejectIncrease)return false;
        if(noIncrease)return true;
        m_nFull+=ratio?(1000*volume)/100:volume;
        if(m_nFull>1000)m_nFull=1000;
        return true;
    }
};
struct CDebugSet
{
    static unsigned calls;
    static void ToFileWithTime(const char*,const char*,...) {++calls;}
};
unsigned CDebugSet::calls=0;

#include "OfflinePetFeed.inl"

struct Fixture
{
    SITEM item;
    GLChar owner,other;
    GLPetField pet;
    Fixture()
    {
        item.sBasicOp.sNativeID=SNATIVEID(0x00990007);
        owner.m_cInventory.item.sItemCustom.sNativeID=item.sBasicOp.sNativeID;
        pet.m_pOwner=&owner;GLItemMan::GetInstance().item=&item;CDebugSet::calls=0;
    }
    OfflinePlayer::PetFeedResult Feed()
    {return OfflinePlayer::FeedHumanPet(owner,pet,item.sBasicOp.sNativeID.dwID);}
};
static unsigned checks=0;
static void Check(bool value,const char* text)
{++checks;if(!value){fprintf(stderr,"FAIL: %s\n",text);exit(1);}}
static void Unchanged(const Fixture& f,const char* text)
{Check(f.pet.m_nFull==10 && f.pet.m_fTIMER==19.0f &&
    f.owner.m_cInventory.item.sItemCustom.wTurnNum==12 && !f.owner.dirtyWrites,text);}

int main()
{
    using namespace OfflinePlayer;
    Check(!PetFeedRules::ShouldFeed(-1),"negative fullness is invalid");
    Check(PetFeedRules::ShouldFeed(0) && PetFeedRules::ShouldFeed(1) &&
        PetFeedRules::ShouldFeed(9) && PetFeedRules::ShouldFeed(10),"zero through exact native one percent feeds");
    Check(!PetFeedRules::ShouldFeed(11) && !PetFeedRules::ShouldFeed(999) &&
        !PetFeedRules::ShouldFeed(1000),"above one percent never feeds");
    {Fixture f;Check(f.Feed()==PET_FEED_OK,"selected pet food succeeds");
        Check(f.pet.m_nFull==310 && f.pet.m_fTIMER==0.0f,"canonical pet IncreaseFull recovers and resets hunger timer");
        Check(f.owner.consumes==1 && f.owner.dirtyWrites==1 &&
            f.owner.m_cInventory.item.sItemCustom.wTurnNum==11,"canonical inventory consumer owns exactly one charge and dirty write");
        Check(f.owner.requestedX==3 && f.owner.requestedY==7,"canonical consume uses actual inventory coordinates");
        Check(f.owner.eligibilityChecks==1 && f.owner.cooldownChecks==1,"existing item eligibility and cooldown checked");
        Check(CDebugSet::calls==1,"successful feed logged");
        Check(f.Feed()==PET_FEED_IDLE && f.owner.consumes==1,"repeated pet frame above threshold cannot consume again");}
    {Fixture f;f.pet.valid=false;Check(f.Feed()==PET_FEED_IDLE,"invalid pet ignored");Unchanged(f,"invalid pet unchanged");}
    {Fixture f;f.pet.m_pOwner=&f.other;Check(f.Feed()==PET_FEED_IDLE,"different owner pointer rejected");Unchanged(f,"foreign owner unchanged");}
    {Fixture f;++f.pet.m_dwOwner;Check(f.Feed()==PET_FEED_IDLE,"recycled Gaea owner rejected");}
    {Fixture f;++f.pet.m_dwOwnerCharID;Check(f.Feed()==PET_FEED_IDLE,"different character owner rejected");}
    {Fixture f;++f.owner.m_dwPetGUID;Check(f.Feed()==PET_FEED_IDLE,"different active pet GUID rejected");}
    {Fixture f;++f.pet.m_sMapID.dwID;Check(f.Feed()==PET_FEED_IDLE,"different pet map rejected");}
    {Fixture f;f.pet.m_nFull=11;Check(f.Feed()==PET_FEED_IDLE && !f.owner.m_cInventory.searches,
        "above threshold bypasses all inventory work");}
    {Fixture f;f.pet.m_nFull=-1;Check(f.Feed()==PET_FEED_IDLE && !f.pet.increaseCalls,"invalid hunger cannot be repaired by feeding");}
    {Fixture f;f.owner.m_cInventory.present=false;Check(f.Feed()==PET_FEED_NO_FOOD,"missing selected food reported");
        Check(!f.pet.increaseCalls && !f.owner.consumes,"missing food grants no fullness and no charge");}
    {Fixture f;f.owner.m_cInventory.item.sItemCustom.wTurnNum=0;
        Check(f.Feed()==PET_FEED_NO_FOOD && !f.pet.increaseCalls && !f.owner.consumes,
            "empty consumable stack cannot grant fullness");}
    {Fixture f;Check(FeedHumanPet(f.owner,f.pet,0x00110002)==PET_FEED_NO_FOOD,
        "different inventory food cannot silently replace configured ID");Unchanged(f,"selected ID mismatch unchanged");}
    {Fixture f;GLItemMan::GetInstance().item=NULL;Check(f.Feed()==PET_FEED_NO_FOOD,"unknown item definition rejected");Unchanged(f,"unknown item unchanged");}
    {Fixture f;f.item.sBasicOp.emItemType=ITEM_CURE;Check(f.Feed()==PET_FEED_NO_FOOD,"human potion never feeds pet");Unchanged(f,"human potion unchanged");}
    {Fixture f;f.item.sDrugOp.emDrug=ITEM_DRUG_MP;Check(f.Feed()==PET_FEED_NO_FOOD,"non-fullness pet food rejected");Unchanged(f,"wrong food effect unchanged");}
    {Fixture f;f.owner.eligible=false;Check(f.Feed()==PET_FEED_NO_FOOD,"normal item eligibility enforced");Unchanged(f,"ineligible item unchanged");}
    {Fixture f;f.owner.cool=true;Check(f.Feed()==PET_FEED_COOLDOWN,"normal selected item cooldown enforced");Unchanged(f,"cooldown unchanged");}
    {Fixture f;f.pet.rejectIncrease=true;Check(f.Feed()==PET_FEED_FAILED,"canonical fullness refusal reported");
        Check(!f.owner.consumes && !CDebugSet::calls,"no charge or success log after increase refusal");Unchanged(f,"increase failure unchanged");}
    {Fixture f;f.pet.noIncrease=true;Check(f.Feed()==PET_FEED_FAILED,"no recovery cannot consume food");Unchanged(f,"zero recovery unchanged");}
    {Fixture f;f.owner.rejectConsumption=true;Check(f.Feed()==PET_FEED_FAILED,"inventory consumer failure reported for coordinator stop");
        Check(f.pet.increaseCalls==1 && f.owner.consumes==1,"one increase and one canonical consumption attempt");
        Unchanged(f,"failed canonical charge restores fullness and leaves timer untouched");
        Check(!CDebugSet::calls,"failed consumption cannot report feed success");}
    {Fixture f;f.item.sDrugOp.bRatio=FALSE;f.item.sDrugOp.wCureVolume=17;
        Check(f.Feed()==PET_FEED_OK && f.pet.m_nFull==27,"absolute food recovery uses canonical volume mode");}
    {Fixture f;f.owner.m_cInventory.item.sItemCustom.wTurnNum=1;
        Check(f.Feed()==PET_FEED_OK && !f.owner.m_cInventory.present,"last food removal remains safe");
        Check(f.owner.dirtyWrites==1 && CDebugSet::calls==1,"last food charge and trace recorded exactly once");}
    {Fixture f;f.pet.m_nFull=0;Check(f.Feed()==PET_FEED_OK && f.pet.m_nFull==300,"empty pet can be fed before hunger removal frame");}
    printf("Actual offline pet feed include: %u behavior checks passed; mocked canonical pet/inventory handlers\n",checks);
    return 0;
}
