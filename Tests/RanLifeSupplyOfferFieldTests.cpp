#include <cstdio>
#include <cstring>
#include <climits>
#include <map>
#include <vector>
#include <limits>
#include <cfloat>
typedef unsigned long DWORD;typedef unsigned short WORD;typedef __int64 LONGLONG;
enum EMITEM_TYPE{ITEM_SUIT=0,ITEM_ARROW=1,ITEM_CHARM=7,ITEM_BULLET=57};
enum{CROW_NPC=1,CROW_MOB=2};
struct SNATIVEID{DWORD dwID;SNATIVEID(WORD main=0xffff,WORD sub=0xffff):dwID(DWORD(main)|(DWORD(sub)<<16)){}bool operator==(SNATIVEID b)const{return dwID==b.dwID;}};
struct SITEMCUSTOM{SNATIVEID sNativeID;WORD wTurnNum;SITEMCUSTOM():wTurnNum(0){}};
struct SINVENITEM{SITEMCUSTOM sItemCustom;WORD wPosX,wPosY;SINVENITEM():wPosX(0),wPosY(0){}};
struct SITEM{struct Basic{EMITEM_TYPE emItemType;SNATIVEID sNativeID;DWORD dwReqContributionPoint,dwReqActivityPoint,dwBuyPrice,classes,schools;WORD minimum,maximum;Basic():emItemType(ITEM_ARROW),dwReqContributionPoint(0),dwReqActivityPoint(0),dwBuyPrice(50),classes(0x134),schools(7),minimum(1),maximum(0){}}sBasicOp;WORD pack;bool leftHand,buySpace;SITEM():pack(3000),leftHand(true),buySpace(true){}WORD GETAPPLYNUM(){return pack;}};
class GLItemMan{public:std::map<DWORD,SITEM*> items;static GLItemMan& GetInstance(){static GLItemMan m;return m;}SITEM* GetItem(SNATIVEID id){std::map<DWORD,SITEM*>::iterator p=items.find(id.dwID);return p==items.end()?NULL:p->second;}};
class GLInventory{public:typedef std::map<DWORD,SINVENITEM*> CELL_MAP;typedef CELL_MAP::iterator CELL_MAP_ITER;CELL_MAP cells;CELL_MAP* GetItemList(){return &cells;}};
struct CrowData{struct Talk{bool market;Talk():market(true){}bool IsMARKET(){return market;}}m_sNpcTalkDlg;std::vector<GLInventory> tabs;std::map<DWORD,LONGLONG> prices;DWORD GetSaleNum(){return DWORD(tabs.size());}GLInventory* GetSaleInven(DWORD i){return i<tabs.size()?&tabs[i]:NULL;}LONGLONG GetNpcSellPrice(DWORD id){return prices[id];}};
struct GLLandMan{float m_fCommissionRate;GLLandMan():m_fCommissionRate(0){}};
class GLCrow{public:GLLandMan* m_pLandMan;CrowData* m_pCrowData;DWORD nativeItemOverride;int crow;GLCrow():m_pLandMan(NULL),m_pCrowData(NULL),nativeItemOverride(0),crow(CROW_NPC){}int GetCrow(){return crow;}};typedef GLCrow* PGLCROW;
class GLChar{public:DWORD klass,school,level;int hand;float rate;LONGLONG m_lnMoney,m_llContributionPoint;SITEMCUSTOM equipped;GLInventory m_cInventory;GLChar():klass(4),school(0),level(135),hand(0),rate(100),m_lnMoney(10000),m_llContributionPoint(0){}int GetCurLHand(){return hand;}bool CHECKSLOT_ITEM(SNATIVEID id,int slot){SITEM* item=GLItemMan::GetInstance().GetItem(id);return slot==hand&&item&&item->leftHand;}bool ACCEPT_ITEM(SNATIVEID id){SITEM* item=GLItemMan::GetInstance().GetItem(id);return item&&(item->sBasicOp.classes&klass)&&(item->sBasicOp.schools&(1UL<<school))&&level>=item->sBasicOp.minimum&&(!item->sBasicOp.maximum||level<=item->sBasicOp.maximum);}SITEM* GET_SLOT_ITEMDATA(int){return GLItemMan::GetInstance().GetItem(equipped.sNativeID);}const SITEMCUSTOM& GET_SLOT_ITEM(int){return equipped;}float GET_PK_SHOP2BUY(){return rate;}};
#include "../Lib_Client/G-Logic/RanLife/RanLifeSupplyPurchaseField.h"
// Explicit test double for the separately tested native preflight boundary.
// TestRanLifeSupplyPurchaseField executes the real helper and native rejection
// prefix/ValidPileInsrt; this fixture tests offer selection and stock only.
namespace RanLife{
bool CheckHunterNpcPurchase(GLChar& actor,GLCrow& npc,DWORD tab,WORD x,WORD y,bool,HunterNpcPurchaseCheck& out){
out=HunterNpcPurchaseCheck();if(!npc.m_pCrowData||tab>=npc.m_pCrowData->tabs.size())return false;
SINVENITEM* entry=NULL;GLInventory::CELL_MAP& cells=npc.m_pCrowData->tabs[tab].cells;
for(GLInventory::CELL_MAP_ITER i=cells.begin();i!=cells.end();++i)if(i->second&&i->second->wPosX==x&&i->second->wPosY==y){entry=i->second;break;}
if(!entry)return false;SITEM* item=GLItemMan::GetInstance().GetItem(entry->sItemCustom.sNativeID);
if(!item||!item->pack||actor.rate==0||!(actor.rate>=-FLT_MAX&&actor.rate<=FLT_MAX)||actor.m_llContributionPoint<0)return false;
out.item=npc.nativeItemOverride?npc.nativeItemOverride:item->sBasicOp.sNativeID.dwID;out.pack=item->pack;
out.price=npc.m_pCrowData->GetNpcSellPrice(item->sBasicOp.sNativeID.dwID);
if(!out.price)out.price=LONGLONG(item->sBasicOp.dwBuyPrice*((actor.rate+npc.m_pLandMan->m_fCommissionRate)*0.01f));
if(out.price<0)return false;if(out.price>actor.m_lnMoney){out.reason="money";return false;}
if(!item->buySpace){out.reason="space";return false;}out.space=true;out.reason="ok";return true;}
namespace SupplyDetail{void ReportPurchase(GLChar&,GLCrow&,const HunterNpcPurchaseCheck&,const char*,bool=false){}}
}
#include "RanLifeSupplyOfferAdapterUnderTest.inc"
static unsigned checks=0;
#define CHECK(v)do{++checks;if(!(v)){std::printf("FAIL line %d: %s\n",__LINE__,#v);return 1;}}while(0)
struct Fixture{GLChar actor;GLLandMan land;GLCrow npc;CrowData crow;SITEM arrow,charm;SINVENITEM arrowSale,charmSale,bag;Fixture(){GLItemMan::GetInstance().items.clear();arrow.sBasicOp.sNativeID=SNATIVEID(13,0);charm.sBasicOp.sNativeID=SNATIVEID(74,1);charm.sBasicOp.emItemType=ITEM_CHARM;charm.sBasicOp.classes=0x238;GLItemMan::GetInstance().items[arrow.sBasicOp.sNativeID.dwID]=&arrow;GLItemMan::GetInstance().items[charm.sBasicOp.sNativeID.dwID]=&charm;arrowSale.sItemCustom.sNativeID=arrow.sBasicOp.sNativeID;arrowSale.wPosX=2;arrowSale.wPosY=3;charmSale.sItemCustom.sNativeID=charm.sBasicOp.sNativeID;charmSale.wPosX=4;charmSale.wPosY=5;crow.tabs.resize(3);crow.tabs[0].cells[0]=&arrowSale;crow.tabs[2].cells[0]=&charmSale;npc.m_pLandMan=&land;npc.m_pCrowData=&crow;}bool offer(EMITEM_TYPE type,RanLife::SupplyDetail::Offer& result){return RanLife::SupplyDetail::ReadOffer(actor,&npc,type,result);}};
int main(){using namespace RanLife::SupplyDetail;
for(unsigned k=0;k<4;++k){Fixture f;f.actor.klass=k<2?(k?256:4):(k==2?8:512);EMITEM_TYPE type=k<2?ITEM_ARROW:ITEM_CHARM;SITEM& item=k<2?f.arrow:f.charm;CHECK(Compatible(f.actor,&item,type));Offer offer;CHECK(f.offer(type,offer));CHECK(offer.channel==(k<2?0UL:2UL));CHECK(offer.x==(k<2?2:4)&&offer.y==(k<2?3:5));CHECK(offer.price==50);CHECK(item.GETAPPLYNUM()==3000);f.actor.equipped.sNativeID=item.sBasicOp.sNativeID;f.actor.equipped.wTurnNum=3000;CHECK(EquippedStock(f.actor,type)==3000);f.bag.sItemCustom.sNativeID=item.sBasicOp.sNativeID;f.bag.sItemCustom.wTurnNum=150;f.actor.m_cInventory.cells[0]=&f.bag;CHECK(Stock(f.actor,type)==3150);f.actor.hand=1;CHECK(EquippedStock(f.actor,type)==3000);}
{Fixture f;f.actor.equipped.sNativeID=f.charm.sBasicOp.sNativeID;f.actor.equipped.wTurnNum=3000;CHECK(EquippedStock(f.actor,ITEM_ARROW)==0);CHECK(Stock(f.actor,ITEM_CHARM)==0);f.actor.klass=8;CHECK(EquippedStock(f.actor,ITEM_CHARM)==3000);}
{Fixture f;f.actor.equipped.sNativeID=f.arrow.sBasicOp.sNativeID;f.actor.equipped.wTurnNum=0;CHECK(EquippedStock(f.actor,ITEM_ARROW)==0);f.bag.sItemCustom.sNativeID=f.arrow.sBasicOp.sNativeID;f.bag.sItemCustom.wTurnNum=3000;f.actor.m_cInventory.cells[0]=&f.bag;CHECK(Stock(f.actor,ITEM_ARROW)==3000);CHECK(EquippedStock(f.actor,ITEM_ARROW)==0);}
for(int variant=0;variant<15;++variant){Fixture f;switch(variant){case 0:f.actor.klass=2;break;case 1:f.actor.school=3;break;case 2:f.actor.level=0;break;case 3:f.arrow.sBasicOp.maximum=134;break;case 4:f.arrow.leftHand=false;break;case 5:f.arrow.pack=0;break;case 6:f.arrow.sBasicOp.dwReqContributionPoint=1;break;case 7:f.arrow.sBasicOp.dwReqActivityPoint=1;break;case 8:f.actor.m_lnMoney=49;break;case 9:f.actor.rate=0;break;case 10:f.actor.rate=-100;break;case 11:f.actor.rate=std::numeric_limits<float>::infinity();break;case 12:f.actor.rate=std::numeric_limits<float>::quiet_NaN();break;case 13:f.crow.m_sNpcTalkDlg.market=false;break;case 14:f.npc.crow=CROW_MOB;break;}Offer offer;CHECK(!f.offer(ITEM_ARROW,offer));CHECK(offer.npc==NULL);}
{Fixture f;f.actor.level=150;Offer offer;CHECK(f.offer(ITEM_ARROW,offer));CHECK(offer.price==50);f.actor.m_lnMoney=50;Offer exact;CHECK(f.offer(ITEM_ARROW,exact));f.actor.m_lnMoney=49;Offer shortGold;CHECK(!f.offer(ITEM_ARROW,shortGold));}
{Fixture f;f.actor.rate=120;f.land.m_fCommissionRate=10;Offer offer;CHECK(f.offer(ITEM_ARROW,offer));CHECK(offer.price==65);f.crow.prices[f.arrow.sBasicOp.sNativeID.dwID]=27;Offer explicitPrice;CHECK(f.offer(ITEM_ARROW,explicitPrice));CHECK(explicitPrice.price==27);f.crow.prices[f.arrow.sBasicOp.sNativeID.dwID]=-1;Offer invalid;CHECK(!f.offer(ITEM_ARROW,invalid));}
{Fixture f;f.crow.tabs[0].cells.clear();f.crow.tabs[1].cells[0]=&f.arrowSale;Offer offer;CHECK(f.offer(ITEM_ARROW,offer));CHECK(offer.channel==1&&offer.x==2&&offer.y==3);Offer existing;existing.price=25;CHECK(!f.offer(ITEM_ARROW,existing));CHECK(existing.npc==NULL&&existing.price==25);}
{Fixture f;f.crow.tabs.resize(33);f.crow.tabs[0].cells.clear();f.crow.tabs[32].cells[0]=&f.arrowSale;Offer offer;CHECK(!f.offer(ITEM_ARROW,offer));}
{Fixture f;f.crow.tabs[0].cells.clear();for(DWORD i=0;i<256;++i)f.crow.tabs[0].cells[i]=NULL;f.crow.tabs[0].cells[256]=&f.arrowSale;Offer offer;CHECK(!f.offer(ITEM_ARROW,offer));f.crow.tabs[0].cells.erase(0);Offer bounded;CHECK(f.offer(ITEM_ARROW,bounded));}
{Fixture f;Offer offer;CHECK(!ReadOffer(f.actor,NULL,ITEM_ARROW,offer));f.npc.m_pCrowData=NULL;CHECK(!f.offer(ITEM_ARROW,offer));f.npc.m_pCrowData=&f.crow;f.npc.m_pLandMan=NULL;CHECK(!f.offer(ITEM_ARROW,offer));}
{Fixture f;f.arrow.buySpace=false;SITEM alternate;alternate.sBasicOp.sNativeID=SNATIVEID(13,1);alternate.sBasicOp.dwBuyPrice=100;SINVENITEM alternateSale;alternateSale.sItemCustom.sNativeID=alternate.sBasicOp.sNativeID;alternateSale.wPosX=6;alternateSale.wPosY=0;GLItemMan::GetInstance().items[alternate.sBasicOp.sNativeID.dwID]=&alternate;f.crow.tabs[0].cells[1]=&alternateSale;Offer offer;CHECK(f.offer(ITEM_ARROW,offer));CHECK(offer.x==6&&offer.y==0&&offer.price==100);}
{Fixture f;f.npc.nativeItemOverride=SNATIVEID(74,1).dwID;Offer offer;CHECK(!f.offer(ITEM_ARROW,offer));CHECK(offer.npc==NULL);}
{Fixture f;f.actor.m_llContributionPoint=-1;Offer offer;CHECK(!f.offer(ITEM_ARROW,offer));CHECK(offer.npc==NULL);}
{Fixture f;Offer offer;CHECK(f.offer(ITEM_ARROW,offer));CHECK(offer.item==SNATIVEID(13,0).dwID);}
{Fixture f;f.actor.m_lnMoney=1;Offer planning;CHECK(ReadOffer(f.actor,&f.npc,ITEM_ARROW,planning,true));CHECK(planning.price==50);Offer strict;CHECK(!f.offer(ITEM_ARROW,strict));}
{Fixture f;f.arrow.buySpace=false;Offer planning;CHECK(ReadOffer(f.actor,&f.npc,ITEM_ARROW,planning,true));CHECK(planning.price==50);Offer strict;CHECK(!f.offer(ITEM_ARROW,strict));}
{Fixture f;f.actor.rate=0;Offer planning;CHECK(!ReadOffer(f.actor,&f.npc,ITEM_ARROW,planning,true));f.actor.rate=100;f.actor.m_llContributionPoint=-1;CHECK(!ReadOffer(f.actor,&f.npc,ITEM_ARROW,planning,true));}
std::printf("PASS actual supply offer/stock adapter: %u checks; native-equivalent item acceptance boundary, fake NPC/actors/inventory\n",checks);return 0;}
