#ifndef RENDER_DRAW_SYSTEM_DTORS_H
#define RENDER_DRAW_SYSTEM_DTORS_H

#include "common.h"
#include "types/all_types.h"

void *EnbMapEnvSystem_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostUiSlot_Destroy(void *self_raw, s16 delete_flag);
void *EnbUiElementSlot_Destroy(void *self_raw, s16 delete_flag);
void *EnbDrawChainNode_Destroy(void *self_raw, s16 delete_flag);
void *EnbUiNodeSlot_Destroy(void *self_raw, s16 delete_flag);
void *EnbUiPtrSlot_Destroy(void *self_raw, s16 delete_flag);
void *EnbDrawLinkVtableB_Destroy(void *self_raw, s16 delete_flag);
void *EnbDrawSubVtableB_Destroy(void *self_raw, s16 delete_flag);
void *EnbDrawLinkHead_Destroy(void *self_raw, s16 delete_flag);
void *EnbDrawSystemBase_Destroy(void *self_raw, s16 delete_flag);
s32 EnbDrawSlot_ReturnOne(void *self_raw);
void EnbDrawSlot_Noop(void *self_raw);
void *EnbArenaSlot0_Alloc64(void *self_unused, s32 size);
void EnbArenaSlot0_Free(void *self_unused, void *ptr);
void *EnbArenaSlot3_Alloc16(void *self_unused, s32 size);
void EnbArenaSlot3_Free(void *self_unused, void *ptr);

#endif /* RENDER_DRAW_SYSTEM_DTORS_H */
