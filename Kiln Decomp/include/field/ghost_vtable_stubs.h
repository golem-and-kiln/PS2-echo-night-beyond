#ifndef FIELD_GHOST_VTABLE_STUBS_H
#define FIELD_GHOST_VTABLE_STUBS_H

#include "types/all_types.h"

void *EnbGhostActor_DestroyArrayNode(void *self_raw, s16 delete_flag);
s32 EnbGhostActor_InitFromTableAndConfig(
    void *actor_raw,
    s32 ghost_id,
    const void *name_raw,
    const void *config_raw);
void EnbGhostActor_SetSubFlagBit1(void *sub_obj_raw, s32 enabled);
const void *EnbGhostActor_GetManipMetaTable(void);
void *EnbGhostSceneSubB_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostSceneSubA_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostSoundSlotNode_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostVmdRigSubB_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostVmdRigSubA_Destroy(void *self_raw, s16 delete_flag);
void EnbGhostSoundRefHandle_Assign(void *self_raw, void *ref_buf);
void EnbGhostSoundRefHandle_Reset(void *self_raw);
void EnbGhostSoundSlotNode_Configure(void *self_raw, u8 mode, u8 loop_flag);
void EnbGhostSoundSlotNode_Invalidate(void *self_raw);
void *EnbGhostTrackNodeEx_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostPtrArrayBase_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostPtrArraySub_Destroy(void *self_raw, s16 delete_flag);
s32 EnbGhostActor_Slot07Zero(void);
s32 EnbGhostActor_ForwardSlot18(void *arg_raw, void *target_raw);
s32 EnbGhostActor_Slot12One(void);
s32 EnbGhostActor_Slot04Zero(void);
s32 EnbGhostActor_Slot10Zero(void);
void EnbGhostVmdRigSubB_InvokeCallback(void *self_raw);
void *EnbGhostU32Array_EraseAt(void *arr_raw, s32 index);
u8 *EnbGhostU8Array_EraseAt(void *arr_raw, s32 index);
s32 EnbGhostU32Buf_Append(void *buf_raw, void *value);
void EnbGhostTransformRelay_Apply(void *relay_raw, void *target_raw);
void EnbGhostActorSub_EnterExitScopeThunk(void *sub_raw);
void *EnbGhostScriptSlot_DestroySubThunk(void *sub_raw, s16 delete_flag);
void *EnbGhostRenderHookBase_DestroySubThunk(void *sub_raw, s16 delete_flag);

#endif /* FIELD_GHOST_VTABLE_STUBS_H */
