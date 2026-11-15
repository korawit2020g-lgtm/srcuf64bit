// Extracted production equipment admission/swap. Native messages and inventory
// geometry below are controlled ports; no game, DB or real equipment is used.
#include <map>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned long DWORD;typedef unsigned short WORD;typedef __int64 LONGLONG;
enum EMSLOT{SLOT_HEADGEAR,SLOT_UPPER,SLOT_LOWER,SLOT_HAND,SLOT_FOOT,SLOT_VEHICLE,
 SLOT_RHAND,SLOT_LHAND,SLOT_NECK,SLOT_WRIST,SLOT_WING,SLOT_BELT,SLOT_ACCESSORY,
 SLOT_GLASSES,SLOT_ARMOR,SLOT_CARD,SLOT_REARRING,SLOT_LEARRING,SLOT_RFINGER,SLOT_LFINGER,SLOT_HOLD,SLOT_TSIZE};
enum{ITEM_SUIT=1,ITEM_ARROW,ITEM_CHARM,ITEM_BULLET,GLAT_IDLE,GLAT_ATTACK,GLAT_SKILL};
enum{SUIT_HEADGEAR,SUIT_UPPER,SUIT_LOWER,SUIT_HAND,SUIT_FOOT,SUIT_VEHICLE,SUIT_HANDHELD,
 SUIT_NECK,SUIT_WRIST,SUIT_WING,SUIT_BELT,SUIT_ACCESSORY,SUIT_GLASSES,SUIT_ARMOR,SUIT_CARD,SUIT_EARRING,SUIT_FINGER};
struct SNATIVEID{DWORD dwID;explicit SNATIVEID(DWORD id=0):dwID(id){}explicit SNATIVEID(bool):dwID(0xffffffffUL){}
 bool operator==(const SNATIVEID& b)const{return dwID==b.dwID;}bool operator!=(const SNATIVEID& b)const{return !(*this==b);}};
struct SITEMCUSTOM{SNATIVEID sNativeID,nidDISGUISE;DWORD serial;int score;
 SITEMCUSTOM(DWORD id=0,DWORD n=0,int rank=0):sNativeID(id),nidDISGUISE(false),serial(n),score(rank){}
 bool operator==(const SITEMCUSTOM& b){return sNativeID==b.sNativeID && serial==b.serial && score==b.score;}};
struct SITEM{struct Basic{int emItemType;WORD wInvenSizeX,wInvenSizeY;SNATIVEID sNativeID;
 Basic():emItemType(ITEM_SUIT),wInvenSizeX(1),wInvenSizeY(1){}}sBasicOp;
 struct Suit{int emSuit,emAttack;Suit():emSuit(SUIT_UPPER),emAttack(0){}}sSuitOp;};
struct GLItemMan{std::map<DWORD,SITEM> items;static GLItemMan& GetInstance(){static GLItemMan v;return v;}
 SITEM* GetItem(SNATIVEID id){std::map<DWORD,SITEM>::iterator i=items.find(id.dwID);return i==items.end()?NULL:&i->second;}};
struct SINVENITEM{WORD wPosX,wPosY;SITEMCUSTOM sItemCustom;};
struct GLInventory{
 typedef std::map<DWORD,SINVENITEM*> CELL_MAP;typedef CELL_MAP::iterator CELL_MAP_ITER;
 std::map<DWORD,SINVENITEM> storage;CELL_MAP items;WORD width,height;
 GLInventory():width(5),height(3){}
 CELL_MAP* GetItemList(){return &items;}
 SINVENITEM* Get(WORD x,WORD y){DWORD k=x+DWORD(y)*65536;return items.count(k)?items[k]:NULL;}
 void Assign(const GLInventory& b){storage=b.storage;width=b.width;height=b.height;items.clear();
  for(std::map<DWORD,SINVENITEM>::iterator i=storage.begin();i!=storage.end();++i)items[i->first]=&i->second;}
 bool DeleteItem(WORD x,WORD y){DWORD k=x+DWORD(y)*65536;items.erase(k);return storage.erase(k)!=0;}
 bool IsInsertable(WORD sx,WORD sy,WORD x,WORD y){if(x+sx>width || y+sy>height)return false;
  for(CELL_MAP_ITER i=items.begin();i!=items.end();++i){SINVENITEM& p=*i->second;SITEM* d=GLItemMan::GetInstance().GetItem(p.sItemCustom.sNativeID);
   if(!d)return false;if(x<p.wPosX+d->sBasicOp.wInvenSizeX && x+sx>p.wPosX && y<p.wPosY+d->sBasicOp.wInvenSizeY && y+sy>p.wPosY)return false;}return true;}
 bool FindInsrtable(WORD sx,WORD sy,WORD& x,WORD& y){for(y=0;y<height;++y)for(x=0;x<width;++x)if(IsInsertable(sx,sy,x,y))return true;return false;}
 bool Put(SITEMCUSTOM c,WORD x,WORD y){SITEM* d=GLItemMan::GetInstance().GetItem(c.sNativeID);
  if(!d || !IsInsertable(d->sBasicOp.wInvenSizeX,d->sBasicOp.wInvenSizeY,x,y))return false;
  DWORD k=x+DWORD(y)*65536;SINVENITEM& v=storage[k];v.wPosX=x;v.wPosY=y;v.sItemCustom=c;items[k]=&v;return true;}
};
struct NET_MSG_GENERIC{int type;explicit NET_MSG_GENERIC(int t):type(t){}};
namespace GLMSG{
 struct SNETPC_REQ_INVEN_TO_WEAR:NET_MSG_GENERIC{WORD wPosX,wPosY;EMSLOT emSlot;SNETPC_REQ_INVEN_TO_WEAR():NET_MSG_GENERIC(1),wPosX(0),wPosY(0),emSlot(SLOT_TSIZE){}};
 struct SNETPC_REQ_HOLD_TO_INVEN:NET_MSG_GENERIC{WORD wPosX,wPosY;SNETPC_REQ_HOLD_TO_INVEN():NET_MSG_GENERIC(2),wPosX(0),wPosY(0){}};
}
struct GLChar{
 GLInventory m_cInventory;SITEMCUSTOM slots[SLOT_TSIZE];int action,wearMode;bool path,confront,accepted;
 unsigned wearCalls,restoreCalls;WORD restoredX,restoredY;
 struct Confront{bool* value;bool IsCONFRONTING(){return *value;}}m_sCONFTING;
 struct Move{bool* value;bool PathIsActive(){return *value;}}m_actorMove;
 GLChar():action(GLAT_IDLE),wearMode(0),path(false),confront(false),accepted(true),wearCalls(0),restoreCalls(0),restoredX(0),restoredY(0){m_sCONFTING.value=&confront;m_actorMove.value=&path;}
 bool VALID_SLOT_ITEM(EMSLOT s){return s<SLOT_TSIZE && slots[s].sNativeID.dwID!=0;}
 bool VALID_HOLD_ITEM(){return VALID_SLOT_ITEM(SLOT_HOLD);}bool IsACTION(int a){return a==action;}
 EMSLOT GetCurRHand(){return SLOT_RHAND;}EMSLOT GetCurLHand(){return SLOT_LHAND;}
 const SITEMCUSTOM& GET_SLOT_ITEM(EMSLOT s){return slots[s];}
 SITEM* GET_SLOT_ITEMDATA(EMSLOT s){return GLItemMan::GetInstance().GetItem(slots[s].sNativeID);}
 bool CHECKSLOT_ITEM(SNATIVEID,EMSLOT){return accepted;}
 bool ACCEPT_ITEM(SNATIVEID){return accepted;}bool ACCEPT_ITEM(SNATIVEID,SNATIVEID){return accepted;}
 void MsgProcess(NET_MSG_GENERIC* request){
  if(request->type==1){++wearCalls;GLMSG::SNETPC_REQ_INVEN_TO_WEAR& r=*(GLMSG::SNETPC_REQ_INVEN_TO_WEAR*)request;
   SINVENITEM* p=m_cInventory.Get(r.wPosX,r.wPosY);if(!p || wearMode==1)return;
   SITEMCUSTOM c=p->sItemCustom;m_cInventory.DeleteItem(r.wPosX,r.wPosY);
   if(wearMode==2){slots[SLOT_HOLD]=c;return;}
   slots[SLOT_HOLD]=slots[r.emSlot];slots[r.emSlot]=c;
  }else{++restoreCalls;GLMSG::SNETPC_REQ_HOLD_TO_INVEN& r=*(GLMSG::SNETPC_REQ_HOLD_TO_INVEN*)request;
   if(m_cInventory.Put(slots[SLOT_HOLD],r.wPosX,r.wPosY)){slots[SLOT_HOLD]=SITEMCUSTOM();restoredX=r.wPosX;restoredY=r.wPosY;}}
 }
};
namespace RanLife{
 static DWORD HunterWeaponSupportTier(GLChar&,int){return 0;}
 static LONGLONG HunterEquipmentScore(const SITEMCUSTOM& c,const SITEM&){return c.score;}
 static unsigned HunterJewelrySlot(GLChar& a,bool ring){EMSLOT r=ring?SLOT_RFINGER:SLOT_REARRING,l=ring?SLOT_LFINGER:SLOT_LEARRING;
  if(!a.VALID_SLOT_ITEM(r))return r;if(!a.VALID_SLOT_ITEM(l))return l;return a.GET_SLOT_ITEM(r).score<=a.GET_SLOT_ITEM(l).score?r:l;}
}
#include "EquipmentActual.inc"
static unsigned checks;
#define CHECK(x) do{++checks;if(!(x)){printf("FAIL line%d %s\n",__LINE__,#x);exit(1);}}while(0)
static void Reset(){GLItemMan::GetInstance().items.clear();for(DWORD id=1;id<=4;++id){SITEM d;d.sBasicOp.sNativeID=SNATIVEID(id);GLItemMan::GetInstance().items[id]=d;}}
static void Add(GLChar& a,DWORD id,DWORD serial,int score,WORD x=0,WORD y=0){CHECK(a.m_cInventory.Put(SITEMCUSTOM(id,serial,score),x,y));}
int main(){
 Reset();{GLChar a;a.slots[SLOT_UPPER]=SITEMCUSTOM(1,10,10);Add(a,2,20,20);CHECK(TryEquipUpgrade(a));CHECK(a.wearCalls==1 && a.restoreCalls==1 && !a.VALID_HOLD_ITEM());CHECK(a.slots[SLOT_UPPER].serial==20 && a.m_cInventory.Get(0,0)->sItemCustom.serial==10);}
 Reset();{GLChar a;SITEM& old=GLItemMan::GetInstance().items[1];old.sBasicOp.wInvenSizeX=2;old.sBasicOp.wInvenSizeY=2;
  a.slots[SLOT_UPPER]=SITEMCUSTOM(1,10,10);Add(a,2,20,20);Add(a,3,30,0,1,0);
  CHECK(TryEquipUpgrade(a));CHECK(!a.VALID_HOLD_ITEM() && a.restoredX==2 && a.restoredY==0);CHECK(a.m_cInventory.Get(2,0)->sItemCustom.serial==10 && a.slots[SLOT_UPPER].serial==20);}
 Reset();{GLChar a;a.m_cInventory.width=2;a.m_cInventory.height=1;GLItemMan::GetInstance().items[1].sBasicOp.wInvenSizeX=2;
  a.slots[SLOT_UPPER]=SITEMCUSTOM(1,10,10);Add(a,2,20,20);Add(a,3,30,0,1,0);CHECK(!TryEquipUpgrade(a));CHECK(!a.wearCalls && !a.VALID_HOLD_ITEM() && a.slots[SLOT_UPPER].serial==10);}
 Reset();{GLChar a;a.slots[SLOT_UPPER]=SITEMCUSTOM(1,10,10);Add(a,1,20,20);a.wearMode=1;
  CHECK(!TryEquipUpgrade(a));CHECK(a.wearCalls==1 && a.slots[SLOT_UPPER].serial==10 && a.m_cInventory.Get(0,0)->sItemCustom.serial==20);}
 Reset();{GLChar a;a.slots[SLOT_UPPER]=SITEMCUSTOM(1,10,10);Add(a,2,20,20);a.wearMode=2;
  CHECK(!TryEquipUpgrade(a));CHECK(!a.VALID_HOLD_ITEM() && a.restoreCalls==1 && a.m_cInventory.Get(0,0)->sItemCustom.serial==20 && a.slots[SLOT_UPPER].serial==10);}
 for(unsigned invalid=0;invalid<6;++invalid){Reset();GLChar a;Add(a,2,20,20);
  if(invalid==0)a.slots[SLOT_HOLD]=SITEMCUSTOM(1,10,10);if(invalid==1)a.path=true;if(invalid==2)a.confront=true;
  if(invalid==3)a.action=GLAT_ATTACK;if(invalid==4)a.action=GLAT_SKILL;if(invalid==5)a.accepted=false;
  CHECK(!TryEquipUpgrade(a) && !a.wearCalls);}
 Reset();{GLChar a;SITEM& ring=GLItemMan::GetInstance().items[2];ring.sSuitOp.emSuit=SUIT_FINGER;
  a.slots[SLOT_RFINGER]=SITEMCUSTOM(1,10,100);a.slots[SLOT_LFINGER]=SITEMCUSTOM(1,11,20);
  CHECK(ResolveWearSlot(a,ring)==SLOT_LFINGER);a.slots[SLOT_RFINGER].score=10;CHECK(ResolveWearSlot(a,ring)==SLOT_RFINGER);}
 printf("PASS actual equipment selection/swap checks=%u pointer-bytes=%u; native inventory/message boundaries mocked\n",checks,unsigned(sizeof(void*)));return 0;
}
