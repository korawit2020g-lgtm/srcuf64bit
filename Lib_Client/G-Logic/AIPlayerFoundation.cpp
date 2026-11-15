#include "stdafx.h"
#include "AIPlayerFoundation.h"
namespace AIPlayer {
Identity::Identity():runtimeId(0),generation(0),gaeaId(0xFFFFFFFF),clientId(0xFFFFFFFF),charId(0),userId(0),bound(false){}
EntityView::EntityView():runtimeId(0),generation(0),mapId(false),x(0),y(0),z(0),hpFraction(0),visible(false),hpKnown(false){}
WorldSnapshot::WorldSnapshot():tick(0),mapId(false),selfX(0),selfY(0),selfZ(0){}
Intent::Intent():issuerRuntimeId(0),issuerGeneration(0),tickCreated(0),tickExpires(0),mapId(false),type(COMMAND_NONE),x(0),y(0),z(0),targetRuntimeId(0),targetGeneration(0){}
StepResult::StepResult():runtimeId(0),state(STATE_DISABLED),reason(REJECT_DISABLED),acceptedCommand(COMMAND_NONE){}
Manager::RuntimeEntry::RuntimeEntry():state(STATE_DISABLED),lastReject(REJECT_NONE){}
Manager::Manager():m_runtimeEnabled(false){}
bool Manager::IsEnabled() const {
#if defined(UF_AI_PLAYER_FOUNDATION)
return m_runtimeEnabled;
#else
return false;
#endif
}
bool Manager::SetRuntimeEnabled(bool enabled) {
#if defined(UF_AI_PLAYER_FOUNDATION)
m_runtimeEnabled=enabled; return true;
#else
m_runtimeEnabled=false; return !enabled;
#endif
}
bool Manager::RegisterUnbound(DWORD id,DWORD gen) {
if(!id||!gen||m_runtime.find(id)!=m_runtime.end()) return false;
RuntimeEntry e; e.identity.runtimeId=id; e.identity.generation=gen; e.state=IsEnabled()?STATE_UNBOUND:STATE_DISABLED; m_runtime.insert(std::make_pair(id,e)); return true;
}
void Manager::Remove(DWORD id){m_runtime.erase(id);}
void Manager::SetSnapshot(const WorldSnapshot& s){m_snapshot=s;}
bool Manager::Submit(const Intent& i){RuntimeMap::iterator p=m_runtime.find(i.issuerRuntimeId); if(p==m_runtime.end()||p->second.intents.size()>=16)return false; p->second.intents.push_back(i);return true;}
std::vector<StepResult> Manager::Step(DWORD tick,size_t budget) {
std::vector<StepResult> out; if(!IsEnabled())return out;
for(RuntimeMap::iterator p=m_runtime.begin();p!=m_runtime.end()&&out.size()<budget;++p){
RuntimeEntry& e=p->second; StepResult r; r.runtimeId=e.identity.runtimeId;
if(!e.identity.bound){e.state=STATE_UNBOUND;e.lastReject=REJECT_UNBOUND_IDENTITY;e.intents.clear();r.state=e.state;r.reason=e.lastReject;out.push_back(r);continue;}
if(!e.intents.empty()){Intent i=e.intents.front();e.intents.pop_front();if(i.issuerGeneration!=e.identity.generation)e.lastReject=REJECT_STALE_GENERATION;else if(i.tickExpires<tick)e.lastReject=REJECT_EXPIRED;else if(i.mapId.dwID!=m_snapshot.mapId.dwID)e.lastReject=REJECT_WRONG_MAP;else e.lastReject=REJECT_UNBOUND_IDENTITY;r.reason=e.lastReject;}
r.state=e.state;out.push_back(r);
} return out;
}
LifecycleState Manager::GetState(DWORD id)const{RuntimeMap::const_iterator p=m_runtime.find(id);return p==m_runtime.end()?STATE_STOPPED:p->second.state;}
RejectReason Manager::GetLastReject(DWORD id)const{RuntimeMap::const_iterator p=m_runtime.find(id);return p==m_runtime.end()?REJECT_INVALID_COMMAND:p->second.lastReject;}
}
