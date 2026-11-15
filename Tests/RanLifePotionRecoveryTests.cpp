// Actual recovery functions extracted from production. Native inventory,
// serializer and transactional RPC are controlled boundaries, not a server.
#include <map>
#include <vector>
#include <string>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
typedef unsigned long DWORD;typedef unsigned short WORD;typedef unsigned char BYTE;
typedef __int64 LONGLONG;typedef int BOOL;typedef BYTE* LPBYTE;typedef int EMITEMGEN;
const BOOL TRUE=1,FALSE=0;const int EMGEN_INIT=1,ID_CHAR=1,EMITEM_ROUTE_CHAR=1,EMITEM_ROUTE_DELETE=2;
static __time64_t nowTime=1792920000;
static std::vector<std::string> sequence;
static DWORD assignedImage=0;
static std::vector<BYTE> savedImage;
struct GLChar;static GLChar* currentActor=NULL;
struct CTime{static CTime GetCurrentTime(){return CTime();}__time64_t GetTime(){return nowTime;}};
struct SNATIVEID{DWORD dwID;SNATIVEID():dwID(0xffffffffUL){}SNATIVEID(WORD a,WORD b):dwID(a+(DWORD(b)<<16)){}
 bool operator==(const SNATIVEID& b)const{return dwID==b.dwID;}};
struct SITEMCUSTOM{SNATIVEID sNativeID;WORD wTurnNum;__time64_t tBORNTIME;BYTE cGenType,cChnID,cFieldID;LONGLONG lnGenNum;
 SITEMCUSTOM():wTurnNum(1),tBORNTIME(0),cGenType(0),cChnID(0),cFieldID(0),lnGenNum(0){}};
struct SINVENITEM{SITEMCUSTOM sItemCustom;WORD x,y;};
struct SITEM{struct Basic{WORD wInvenSizeX,wInvenSizeY;Basic():wInvenSizeX(1),wInvenSizeY(1){}}sBasicOp;
 struct Drug{__time64_t tTIME_LMT;Drug():tTIME_LMT(43200){}}sDrugOp;bool IsTIMELMT(){return true;}};
struct GLItemMan{SITEM item;static GLItemMan& GetInstance(){static GLItemMan a;return a;}SITEM* GetItem(SNATIVEID){return &item;}};
class GLInventory
{
public:
 typedef std::pair<WORD,WORD> CELL_KEY;typedef std::map<CELL_KEY,SINVENITEM*> CELL_MAP;typedef CELL_MAP::iterator CELL_MAP_ITER;
 std::map<CELL_KEY,SINVENITEM> storage;CELL_MAP items;unsigned capacity;
 GLInventory():capacity(16){}
 CELL_MAP* GetItemList(){return &items;}
 SINVENITEM* GetItem(WORD x,WORD y){CELL_MAP_ITER i=items.find(CELL_KEY(x,y));return i==items.end()?NULL:i->second;}
 void Assign(const GLInventory& b){capacity=b.capacity;storage=b.storage;items.clear();for(std::map<CELL_KEY,SINVENITEM>::iterator i=storage.begin();i!=storage.end();++i)items[i->first]=&i->second;}
 bool FindInsrtable(WORD,WORD,WORD& x,WORD& y){for(unsigned i=0;i<capacity;++i)if(!items.count(CELL_KEY(WORD(i),WORD(0)))){x=WORD(i);y=0;return true;}return false;}
 bool InsertItem(const SITEMCUSTOM& item,WORD x,WORD y){CELL_KEY key(x,y);if(items.size()>=capacity || items.count(key))return false;SINVENITEM v;v.sItemCustom=item;v.x=x;v.y=y;storage[key]=v;items[key]=&storage[key];return true;}
 bool DeleteItem(WORD x,WORD y){items.erase(CELL_KEY(x,y));return storage.erase(CELL_KEY(x,y))!=0;}
};
struct CByteStream{std::vector<BYTE> bytes;void GetBuffer(LPBYTE& p,DWORD& size){p=bytes.empty()?NULL:&bytes[0];size=DWORD(bytes.size());}
 template<class T>void Add(const T& v){const BYTE* p=(const BYTE*)&v;bytes.insert(bytes.end(),p,p+sizeof(v));}};
struct SCHARDATA2{GLInventory m_cInventory;DWORD paddingImage;
 SCHARDATA2():paddingImage(0){}void Assign(SCHARDATA2& b){m_cInventory.Assign(b.m_cInventory);paddingImage=++assignedImage;}
 bool GETINVENTORYE_BYBUF(CByteStream& stream){stream.bytes.clear();stream.Add(paddingImage);DWORD n=DWORD(m_cInventory.items.size());stream.Add(n);
 for(GLInventory::CELL_MAP_ITER i=m_cInventory.items.begin();i!=m_cInventory.items.end();++i){stream.Add(i->first.first);stream.Add(i->first.second);const SITEMCUSTOM& c=i->second->sItemCustom;stream.Add(c.sNativeID.dwID);stream.Add(c.wTurnNum);stream.Add(c.tBORNTIME);stream.Add(c.lnGenNum);}return true;}};
struct GLChar:public SCHARDATA2{DWORD user,m_dwCharID;bool eligible;unsigned dirty,stopped;
 GLChar():user(20058),m_dwCharID(20058),eligible(true),dirty(0),stopped(0){currentActor=this;}
 DWORD GetRanLifeUserNum(){return user;}const char* GetRanLifeLeaseToken(){return "12345678-1234-1234-1234-123456789012";}
 void StopRanLifeCombat(){++stopped;}bool SIMPLE_CHECK_ITEM(SNATIVEID){return eligible;}
 SCHARDATA2& GetCharData2(){return *this;}void SetInventoryDirty(){++dirty;}};
struct GLGaeaServer{bool saveOK;unsigned saves,stopped;GLGaeaServer():saveOK(true),saves(0),stopped(0){}
 void StopRanLifeHunt(DWORD){++stopped;}
 bool SaveRanLifePersistentAI(DWORD,CByteStream* exact=NULL){++saves;sequence.push_back("full-save");
  if(!saveOK)return false;SCHARDATA2 snapshot;snapshot.Assign(currentActor->GetCharData2());
  CByteStream stream;snapshot.GETINVENTORYE_BYBUF(stream);savedImage=stream.bytes;if(exact)exact->bytes=savedImage;return true;}
 DWORD GetFieldSvrID(){return 0;}DWORD GetServerChannel(){return 0;}};
struct GLITEMLMT{unsigned generated;GLITEMLMT():generated(0){}static GLITEMLMT& GetInstance(){static GLITEMLMT a;return a;}
 LONGLONG RegItemGen(SNATIVEID,EMITEMGEN){return ++generated;}
 void ReqItemRoute(const SITEMCUSTOM&,int,DWORD,int,DWORD,int,WORD){}};
struct COdbcManager{int result;unsigned commits;DWORD mask,kind;BOOL consumed;std::vector<BYTE> before,after;bool committed;
 COdbcManager():result(1),commits(0),mask(0),kind(0),consumed(FALSE),committed(false){}
 static COdbcManager* GetInstance(){static COdbcManager a;return &a;}
 int CommitRanLifePotionRecovery(DWORD user,DWORD character,DWORD field,DWORD channel,const char* token,const BYTE* oldData,DWORD oldSize,const BYTE* newData,DWORD newSize,DWORD missing,DWORD code,BOOL box){
 if(user!=character || field || channel || strlen(token)!=36)abort();++commits;sequence.push_back("atomic-rpc");mask=missing;kind=code;consumed=box;before.assign(oldData,oldData+oldSize);after.assign(newData,newData+newSize);
 if(before!=savedImage)return 0; // Real SQL CAS rejects different raw padding.
 if(result==1)committed=true;return result;}};
struct CConsoleMessage{static CConsoleMessage* GetInstance(){static CConsoleMessage a;return &a;}void Write(const char*,...){}};
namespace RanLife{namespace PotionServiceDetail{
 struct HunterSupplyTrip{static bool Ready(DWORD now,DWORD deadline){return DWORD(now-deadline)<0x80000000UL;}};
 struct Runtime{bool recoveryUncertain,bootstrap,saved;int starter;DWORD nextCheck;Runtime():recoveryUncertain(false),bootstrap(false),saved(false),starter(2),nextCheck(0){}};
 static const char* reason="";
 inline int PotionIndex(SNATIVEID id){if(id==SNATIVEID(4,16))return 0;if(id==SNATIVEID(5,11))return 1;if(id==SNATIVEID(6,11))return 2;return -1;}
 inline void Pause(GLGaeaServer&,GLChar&,const char* text){reason=text;}
#include "PotionRecoveryActual.inc"
#include "PotionRecoveryStockActual.inc"
 inline bool PostRecoveryPause(GLGaeaServer& field,GLChar& actor,Runtime& state,DWORD now)
 {
#include "PotionRecoveryDelayActual.inc"
  return false;
 }
}}
static unsigned checks=0;
#define CHECK(v) do{++checks;if(!(v)){printf("FAIL line%d %s\n",__LINE__,#v);exit(1);}}while(0)
static void Reset(){*COdbcManager::GetInstance()=COdbcManager();sequence.clear();savedImage.clear();assignedImage=0;currentActor=NULL;GLITEMLMT::GetInstance().generated=0;RanLife::PotionServiceDetail::reason="";}
static void Add(GLChar& a,SNATIVEID id,__time64_t born=0){WORD x=0,y=0;CHECK(a.m_cInventory.FindInsrtable(1,1,x,y));SITEMCUSTOM c;c.sNativeID=id;c.wTurnNum=1;c.tBORNTIME=born?born:nowTime;CHECK(a.m_cInventory.InsertItem(c,x,y));}
static unsigned Count(GLChar& a,SNATIVEID id){unsigned n=0;for(GLInventory::CELL_MAP_ITER i=a.m_cInventory.items.begin();i!=a.m_cInventory.items.end();++i)if(i->second->sItemCustom.sNativeID==id)n+=i->second->sItemCustom.wTurnNum;return n;}
int main(){using namespace RanLife::PotionServiceDetail;
 for(unsigned mode=0;mode<4;++mode){Reset();GLChar a;GLGaeaServer f;Runtime s;
  if(mode==1)Add(a,SNATIVEID(7,3));if(mode==2)Add(a,SNATIVEID(4,16));if(mode==3){Add(a,SNATIVEID(4,16),nowTime-43201);Add(a,SNATIVEID(5,11));}
  CHECK(RepairPending(f,a,s,1000));CHECK(s.starter==0 && s.saved && !s.recoveryUncertain && a.dirty==1);
  CHECK(Count(a,SNATIVEID(4,16))==1 && Count(a,SNATIVEID(5,11))==1 && Count(a,SNATIVEID(6,11))==1);
  CHECK(!Count(a,SNATIVEID(7,3)));CHECK(COdbcManager::GetInstance()->kind==mode+1);
  CHECK(COdbcManager::GetInstance()->mask==(mode<2?7U:mode==2?6U:5U));
  CHECK(COdbcManager::GetInstance()->consumed==(mode==1));CHECK(f.saves==1 && COdbcManager::GetInstance()->commits==1);
  CHECK(sequence.size()==2 && sequence[0]=="full-save" && sequence[1]=="atomic-rpc");
  CHECK(COdbcManager::GetInstance()->before!=COdbcManager::GetInstance()->after);
  CHECK(COdbcManager::GetInstance()->before==savedImage && assignedImage==3);
  CHECK(COdbcManager::GetInstance()->committed);
  const unsigned stopped=f.stopped;
  CHECK(!PostRecoveryPause(f,a,s,1001)); // Complete stock releases the pause on the next slice, even before nextCheck.
  CHECK(f.stopped==stopped && s.starter==0);
 }
 Reset();{GLChar a;GLGaeaServer f;Runtime s;a.user=20100;a.m_dwCharID=a.user;CHECK(!RepairPending(f,a,s,1000));CHECK(!f.saves && !COdbcManager::GetInstance()->commits && !a.dirty);}
 Reset();{GLChar a;GLGaeaServer f;Runtime s;a.m_cInventory.capacity=2;CHECK(RepairPending(f,a,s,1000));CHECK(s.bootstrap && !f.saves && !COdbcManager::GetInstance()->commits && a.m_cInventory.items.empty());}
 Reset();{GLChar a;GLGaeaServer f;Runtime s;f.saveOK=false;CHECK(RepairPending(f,a,s,1000));CHECK(f.saves==1 && !COdbcManager::GetInstance()->commits && a.m_cInventory.items.empty() && !s.recoveryUncertain);}
 Reset();{GLChar a;GLGaeaServer f;Runtime s;COdbcManager::GetInstance()->result=0;CHECK(RepairPending(f,a,s,1000));CHECK(!s.recoveryUncertain && s.starter==2 && a.m_cInventory.items.empty() && !a.dirty);
  s.nextCheck=6000;CHECK(PostRecoveryPause(f,a,s,1001));CHECK(s.starter==2 && !a.dirty);}
 for(int result=-1;result<=2;result+=3){Reset();GLChar a;GLGaeaServer f;Runtime s;COdbcManager::GetInstance()->result=result;
  CHECK(RepairPending(f,a,s,1000));CHECK(s.recoveryUncertain && s.starter==2 && !a.dirty && a.m_cInventory.items.empty());
  CHECK(RepairPending(f,a,s,1001));CHECK(f.saves==1 && COdbcManager::GetInstance()->commits==1);
 }
 Reset();{GLChar a;GLGaeaServer f;Runtime s;Add(a,SNATIVEID(4,16));Add(a,SNATIVEID(5,11));Add(a,SNATIVEID(6,11));CHECK(!RepairPending(f,a,s,1000));CHECK(!f.saves && !COdbcManager::GetInstance()->commits);}
 Reset();{GLChar a;GLGaeaServer f;Runtime s;Add(a,SNATIVEID(4,16));__time64_t born=a.m_cInventory.items.begin()->second->sItemCustom.tBORNTIME;CHECK(RepairPending(f,a,s,1000));CHECK(a.m_cInventory.items.begin()->second->sItemCustom.tBORNTIME==born);CHECK(Count(a,SNATIVEID(4,16))==1);}
 printf("PASS actual atomic recovery: %u checks pointer-bytes=%u; fake native serialization/SQL transaction\n",checks,unsigned(sizeof(void*)));return 0;
}
