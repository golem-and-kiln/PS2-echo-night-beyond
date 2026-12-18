#ifndef FIELD_GHOST_TARGET_NODE_H
#define FIELD_GHOST_TARGET_NODE_H

#include "types/all_types.h"
#include "game_protos.h"
#include "globals.h"

s32 EnbGhostTargetNode_StepPulse(EnbGhostTargetNode *node);
s32 EnbGhostTargetNode_StepFlicker(EnbGhostTargetNode *node);
void EnbGhostTargetNode_Step(EnbGhostTargetNode *node);
void EnbGhostTargetNode_InitFromLight(EnbGhostTargetNode *node, const EnbVec4f *pos, const EnbGhostTargetLightDesc *desc);
void *EnbMi3Obj_ConstructThunk(void *obj);
EnbGhostTargetNode *EnbGhostTargetNode_Construct(EnbGhostTargetNode *node);
void EnbShadowLightSlot_DestroyGlobalArray(void);
void *EnbShadowLightSlot_Destroy(void *slot_raw, s16 delete_flag);
EnbShadowLightSlot *EnbShadowLightSlot_Construct(EnbShadowLightSlot *slot);
void *EnbGhostPassAdapter_Destroy(void *adapter_raw, s16 delete_flag);

#endif /* FIELD_GHOST_TARGET_NODE_H */
