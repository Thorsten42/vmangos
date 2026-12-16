#pragma once

// Family 2 (default B): core-consumed state absent on the upstream core. Each shim does nothing and yields a zero value;
// the loader prints one console line naming the unsupported feature. TW core keeps full behaviour.
class ThreatManager;
class ObjectGuid;
namespace McmTw
{
// THREAT_STORE (command 98): the upstream ThreatManager keeps no per-slot store, so the module keeps it here, keyed by the manager. What TW forgets with the
// threat list (an evade, a death, a wipe) is forgotten when the manager's list is found empty at the next use.
bool takeStoredThreat(ThreatManager& manager, ObjectGuid const& key, uint32 slot, float& threat);
void setStoredThreat(ThreatManager& manager, ObjectGuid const& key, uint32 slot, float threat);
void forgetStoredThreat(ThreatManager& manager, ObjectGuid const& key, uint32 slot);
void NoteInertUse(char const* feature);   // logs the first use of each inert feature (McmTwGap.cpp)
struct Unsupported { template<class T> operator T() const { return T(); } template<class T> bool operator==(T const&) const { return false; } template<class T> bool operator!=(T const&) const { return false; } bool IsEmpty() const { return true; } };
template<class... A> inline Unsupported Unsup_SetHoldFlags(A&&...) { NoteInertUse("SetHoldFlags"); return {}; }
template<class... A> inline Unsupported Unsup_ClearHealthLink(A&&...) { NoteInertUse("ClearHealthLink"); return {}; }
template<class... A> inline Unsupported Unsup_SetThreatPool(A&&...) { NoteInertUse("SetThreatPool"); return {}; }
template<class... A> inline Unsupported Unsup_SetRememberedUnit(A&&...) { NoteInertUse("SetRememberedUnit"); return {}; }
template<class... A> inline Unsupported Unsup_SetHealthLink(A&&...) { NoteInertUse("SetHealthLink"); return {}; }
template<class... A> inline Unsupported Unsup_GetItemScriptItem(A&&...) { NoteInertUse("GetItemScriptItem"); return {}; }
template<class... A> inline Unsupported Unsup_SwitchTarget(A&&...) { NoteInertUse("SwitchTarget"); return {}; }
template<class... A> inline Unsupported Unsup_SetXYSpeed(A&&...) { NoteInertUse("SetXYSpeed"); return {}; }
template<class... A> inline Unsupported Unsup_SetSwingCast(A&&...) { NoteInertUse("SetSwingCast"); return {}; }
template<class... A> inline Unsupported Unsup_SetSightAggroNoHeight(A&&...) { NoteInertUse("SetSightAggroNoHeight"); return {}; }
template<class... A> inline Unsupported Unsup_SetScriptRegenState(A&&...) { NoteInertUse("SetScriptRegenState"); return {}; }
template<class... A> inline Unsupported Unsup_SetSavedVariableMemoryOnly(A&&...) { NoteInertUse("SetSavedVariableMemoryOnly"); return {}; }
template<class... A> inline Unsupported Unsup_SetNoSightAggro(A&&...) { NoteInertUse("SetNoSightAggro"); return {}; }
template<class... A> inline Unsupported Unsup_SetMoveArrivalScript(A&&...) { NoteInertUse("SetMoveArrivalScript"); return {}; }
template<class... A> inline Unsupported Unsup_SetMeleeSpell(A&&...) { NoteInertUse("SetMeleeSpell"); return {}; }
template<class... A> inline Unsupported Unsup_SetMeleePicker(A&&...) { NoteInertUse("SetMeleePicker"); return {}; }
template<class... A> inline Unsupported Unsup_SetEventSpacing(A&&...) { NoteInertUse("SetEventSpacing"); return {}; }
template<class... A> inline Unsupported Unsup_SetCasterChaseHysteresis(A&&...) { NoteInertUse("SetCasterChaseHysteresis"); return {}; }
template<class... A> inline Unsupported Unsup_SetCallsForHelp(A&&...) { NoteInertUse("SetCallsForHelp"); return {}; }
template<class... A> inline Unsupported Unsup_RecordLootLedger(A&&...) { NoteInertUse("RecordLootLedger"); return {}; }
template<class... A> inline Unsupported Unsup_IsPlayerInQueue(A&&...) { NoteInertUse("IsPlayerInQueue"); return {}; }
template<class... A> inline Unsupported Unsup_IsLeavingCombat(A&&...) { NoteInertUse("IsLeavingCombat"); return {}; }
template<class... A> inline Unsupported Unsup_GetThreatPool(A&&...) { NoteInertUse("GetThreatPool"); return {}; }
template<class... A> inline Unsupported Unsup_FindLedgerItem(A&&...) { NoteInertUse("FindLedgerItem"); return {}; }
template<class... A> inline Unsupported Unsup_ClearMoveArrivalScript(A&&...) { NoteInertUse("ClearMoveArrivalScript"); return {}; }
template<class... A> inline Unsupported Unsup_ClearMeleePicker(A&&...) { NoteInertUse("ClearMeleePicker"); return {}; }
template<class... A> inline Unsupported Unsup_ClearItemScriptItem(A&&...) { NoteInertUse("ClearItemScriptItem"); return {}; }
template<class... A> inline Unsupported Unsup_AddSavedVariable(A&&...) { NoteInertUse("AddSavedVariable"); return {}; }
template<class... A> inline Unsupported Unsup_ThreatPoolJoin(A&&...) { NoteInertUse("ThreatPoolJoin"); return {}; }
template<class... A> inline Unsupported Unsup_ThreatPoolLeave(A&&...) { NoteInertUse("ThreatPoolLeave"); return {}; }
}
