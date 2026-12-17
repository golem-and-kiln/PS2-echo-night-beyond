#ifndef ENB_RENDER_GHOST_FILTER_VTABLES_H
#define ENB_RENDER_GHOST_FILTER_VTABLES_H

#include "common.h"
#include "types/all_types.h"

void *EnbGhostFilterVtableA_Destroy(EnbGhostDestructibleObj *obj, s16 delete_flag);
void *EnbGhostFlareVtable_Destroy(EnbGhostDestructibleObj *obj, s16 delete_flag);
void *EnbColorLerp_Destroy(EnbColorLerpState *state, s16 delete_flag);

void EnbGhostCamBlur_RenderSimpleThunk(void *draw_sub_raw, EnbDrawViewport *viewport);
void *EnbGhostBlur_DestroyThunk(void *draw_sub_raw, s16 delete_flag);
void EnbGhostCamObj_Stub02Thunk(void *draw_sub_raw);
void *EnbGhostPacketSub_DestroyThunk(void *draw_sub_raw, s16 delete_flag);
void EnbScreenFilter_RenderThunk(void *draw_sub_raw, EnbDrawViewport *viewport);
void *EnbGhostRegionDrawObj_DestroyThunk(void *draw_sub_raw, s16 delete_flag);

void EnbGhostFilter_StubNoOpA(void);
void EnbGhostFilter_StubNoOpB(void);
void *EnbTaskNode_DestroyCounterTest(EnbTaskCounterNode *node, s16 delete_flag);
void *EnbTaskNode_ConstructCounterTest(void *task_mem);

#endif
