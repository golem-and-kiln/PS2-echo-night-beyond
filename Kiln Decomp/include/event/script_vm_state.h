#ifndef EVENT_SCRIPT_VM_STATE_H
#define EVENT_SCRIPT_VM_STATE_H

#include "common.h"
#include "types/all_types.h"

s32 EnbScriptVm_OpWaitInputBit(EnbEventScriptHost *host, EnbEventScriptVm *vm);
s32 EnbScriptVm_OpWaitAnyPad(EnbEventScriptHost *host, EnbEventScriptVm *vm);
s32 EnbScriptVm_OpClearWaitFlag(EnbEventScriptHost *host, EnbEventScriptVm *vm);
s32 EnbScriptVm_OpYieldReturn(EnbEventScriptHost *host, EnbEventScriptVm *vm);
s32 EnbScriptVm_ResetStack(EnbEventScriptHost *host, EnbEventScriptVm *vm);
s32 EnbScriptVm_AdvancePc(EnbEventScriptHost *host, EnbEventScriptVm *vm);
s32 EnbScriptVm_FetchImmU32(EnbEventScriptHost *host, EnbEventScriptVm *vm);
s32 EnbScriptVm_NextRandRange(EnbEventScriptHost *host, EnbEventScriptVm *vm);
s32 EnbScriptVm_SeedRng(EnbEventScriptHost *host, EnbEventScriptVm *vm);
s32 EnbScriptVm_RegisterHostSlots(EnbEventScriptHost *host, EnbEventScriptVm *vm);
s32 EnbScriptVm_IsNotHalted(EnbEventScriptHost *host, EnbEventScriptVm *vm);
s32 EnbScriptVm_InitContext(EnbEventScriptHost *host, EnbEventScriptVm *vm);
s32 EnbScriptVm_Destroy(void *host_raw, const void *vm_raw);
f32 *EnbScriptVm_IndexF32(f32 *arr, s32 idx);

#endif /* EVENT_SCRIPT_VM_STATE_H */
