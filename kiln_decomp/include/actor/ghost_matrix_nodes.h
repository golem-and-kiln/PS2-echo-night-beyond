#ifndef ACTOR_GHOST_MATRIX_NODES_H
#define ACTOR_GHOST_MATRIX_NODES_H

#include "types/all_types.h"
#include "game_protos.h"
#include "globals.h"

const char *EnbGhostMatrix_GetTypeLabel(void);
void EnbGhostMatrixNode_SyncWorld(EnbGhostMatrixNode *node);
void EnbGhostMatrixNode_AttachParent(EnbGhostMatrixNode *node, EnbGhostMatrixNode *parent);
void EnbGhostMatrixNode_RotateY(EnbGhostMatrixNode *node, const f32 *angle_ptr);
void EnbGhostMatrixNode_TranslateLocal(EnbGhostMatrixNode *node, const EnbVec3f *delta);
void EnbGhostMatrixNode_TranslateWorld(EnbGhostMatrixNode *node, const EnbVec3f *delta);
void *EnbGhostMatrixNode_Destroy(void *node_raw, s16 delete_flag);
void EnbGhostActor_SetSlotFlagBit3(void *actor_raw, s32 enabled);
void EnbGhostActor_NoOpA(void);
s32 EnbGhostActor_ReturnZero(void);
void EnbGhostActor_NoOpB(void);
void EnbGhostActor_NoOpC(void);
void *EnbGhostStride_AddWordIndex(void *base_raw, s32 index);
void *EnbGhostStride_AddByteOffsetA(void *base_raw, s32 offset);
const void *EnbGhostStride_AddByteOffsetB(const void *base_raw, s32 offset);
void *EnbGhostStride_AddWordIndexB(void *base_raw, s32 index);
const void *EnbGhostStride_AddWordIndexC(const void *base_raw, s32 index);
void EnbGhostWorldTrackSub_AdjustNoOp(void *sub_raw);
void *EnbGhostWorldTrackSub_DestroyThunk(void *sub_raw, s16 delete_flag);
void *EnbGhostMapGroupSub_Thunk(void *sub_raw, s16 delete_flag);
void *EnbGhostMapGroupNode_DestroyThunk(void *sub_raw, s16 delete_flag);

#endif /* ACTOR_GHOST_MATRIX_NODES_H */
