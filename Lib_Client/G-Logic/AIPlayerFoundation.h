#pragma once

#include <deque>
#include <map>
#include <vector>
#include "../../Lib_Engine/G-Logic/GLDefine.h"

namespace AIPlayer
{
	enum LifecycleState { STATE_DISABLED=0, STATE_UNBOUND, STATE_READY, STATE_STOPPED };
	enum RejectReason { REJECT_NONE=0, REJECT_DISABLED, REJECT_UNBOUND_IDENTITY, REJECT_STALE_GENERATION, REJECT_WRONG_MAP, REJECT_EXPIRED, REJECT_INVALID_COMMAND };
	enum CommandType { COMMAND_NONE=0, COMMAND_MOVE, COMMAND_STOP, COMMAND_ATTACK };
	struct Identity { DWORD runtimeId, generation, gaeaId, clientId, charId, userId; bool bound; Identity(); };
	struct EntityView { DWORD runtimeId, generation; SNATIVEID mapId; float x,y,z,hpFraction; bool visible,hpKnown; EntityView(); };
	struct WorldSnapshot { DWORD tick; SNATIVEID mapId; float selfX,selfY,selfZ; std::vector<EntityView> visibleEntities; WorldSnapshot(); };
	struct Intent { DWORD issuerRuntimeId,issuerGeneration,tickCreated,tickExpires; SNATIVEID mapId; CommandType type; float x,y,z; DWORD targetRuntimeId,targetGeneration; Intent(); };
	struct StepResult { DWORD runtimeId; LifecycleState state; RejectReason reason; CommandType acceptedCommand; StepResult(); };
	class Manager {
	public:
		Manager();
		bool IsEnabled() const;
		bool SetRuntimeEnabled(bool enabled);
		bool RegisterUnbound(DWORD runtimeId,DWORD generation);
		void Remove(DWORD runtimeId);
		void SetSnapshot(const WorldSnapshot& snapshot);
		bool Submit(const Intent& intent);
		std::vector<StepResult> Step(DWORD currentTick,size_t budget);
		LifecycleState GetState(DWORD runtimeId) const;
		RejectReason GetLastReject(DWORD runtimeId) const;
	private:
		struct RuntimeEntry { Identity identity; LifecycleState state; RejectReason lastReject; std::deque<Intent> intents; RuntimeEntry(); };
		typedef std::map<DWORD,RuntimeEntry> RuntimeMap;
		RuntimeMap m_runtime;
		WorldSnapshot m_snapshot;
		bool m_runtimeEnabled;
	};
}
