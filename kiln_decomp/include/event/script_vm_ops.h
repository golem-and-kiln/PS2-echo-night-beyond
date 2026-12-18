#ifndef EVENT_SCRIPT_VM_OPS_H
#define EVENT_SCRIPT_VM_OPS_H

#include "common.h"
#include "types/all_types.h"

s32 EnbScriptVm_OpReturnFlag0(EnbEventScriptHost *host, EnbEventScriptVm *vm);
s32 EnbScriptVm_OpCallIndexed(EnbEventScriptHost *host, EnbEventScriptVm *vm);
s32 EnbScriptVm_OpJumpTable32(EnbEventScriptHost *host, EnbEventScriptVm *vm);
s32 EnbScriptVm_OpCallSubroutine(EnbEventScriptHost *host, EnbEventScriptVm *vm);
s32 EnbScriptVm_OpReturnSubroutine(EnbEventScriptHost *host, EnbEventScriptVm *vm);
s32 EnbScriptVm_OpCompareWaitFlag(EnbEventScriptHost *host, EnbEventScriptVm *vm);
s32 EnbScriptVm_OpBranchIfZero(EnbEventScriptHost *host, EnbEventScriptVm *vm);
s32 EnbScriptVm_OpBranchIfNonZero(EnbEventScriptHost *host, EnbEventScriptVm *vm);
s32 EnbScriptVm_OpJump(EnbEventScriptHost *host, EnbEventScriptVm *vm);
s32 EnbScriptVm_OpCallHostFn(EnbEventScriptHost *host, EnbEventScriptVm *vm);
s32 EnbScriptVm_OpSetTimerWait(EnbEventScriptHost *host, EnbEventScriptVm *vm);
s32 EnbScriptVm_OpYieldOrResume(EnbEventScriptHost *host, EnbEventScriptVm *vm);

#endif /* EVENT_SCRIPT_VM_OPS_H */
