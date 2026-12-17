#ifndef ENB_RENDER_GHOST_RENDER_GROUP_H
#define ENB_RENDER_GHOST_RENDER_GROUP_H

#include "common.h"
#include "types/all_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 0x001833A0 */
void EnbMapEnvLayer_AllocLinkNodes(void *layer_unused, EnbArrayStorage *render_groups, void *ini_parser, const char *section_name);

/* 0x00183540 */
s32 EnbGhostRenderGroup_AllocArray(EnbArrayStorage *arr, s32 count, const char *fmt, ...);

/* 0x00183630 */
void *EnbGhostRenderGroup_Construct(void *group_raw);

/* 0x00183870 */
void *EnbGhostVmdEffect_Destroy(void *self_raw, s16 delete_flag);

/* 0x00183960 */
void *EnbVmdCtrlMain_Construct(void *ctrl_raw);

/* 0x00183A20 */
void *EnbVmdCtrlObj_Construct(void *ctrl_raw);

/* 0x00183AE0 */
void *EnbVmdCtrlAltMesh_Construct(void *ctrl_raw);

/* 0x00183BA0 */
void *EnbVmdCtrlMapObj_Construct(void *ctrl_raw);

/* 0x00183C60 */
void *EnbVmdCtrlAlt3_Construct(void *ctrl_raw);

/* 0x00183D30 */
void *EnbVmdCtrlAltObj_Construct(void *ctrl_raw);

/* 0x00183DF0 */
void *EnbVmdCtrlTemp_Construct(void *ctrl_raw);

/* 0x00183EB0 */
void *EnbModelEmptyResSlot_Construct(void *slot_raw);

/* 0x00183ED0 */
void *EnbGhostRenderSub78_Construct(void *sub_raw);

/* 0x00183F00 */
void *EnbSceneArchiveSlot_Construct(void *slot_raw);

/* 0x00183F70 */
void *EnbHitEmptyHeaderRef_Init(void *slot_raw);

/* 0x00183F90 */
void *EnbMemoryArena_AllocSlot0Tagged(u32 size, const char *tag);

/* 0x00184020 */
void EnbGhostRenderGroup_DestroyArray(EnbArrayStorage *arr);

/* 0x00184070 */
void EnbRenderMatrixCallback_Apply(void *cb_raw, void *ctx_raw);

/* 0x00184160 */
void *EnbSceneDrawSlotA_Destroy(void *self_raw, s16 delete_flag);

/* 0x001841C0 */
void *EnbSceneDrawSlotB_Destroy(void *self_raw, s16 delete_flag);

/* 0x00184220 */
void *EnbGhostDefaultRendererSub_Destroy(void *self_raw, s16 delete_flag);

/* 0x00184280 */
void *EnbTitleEffectNode_Destroy(void *self_raw, s16 delete_flag);

/* 0x001842E0 */
void *EnbTitleOverlayNode_Destroy(void *self_raw, s16 delete_flag);

/* 0x00184340 */
void EnbReverbController_ClearSceneSfxThunk(void *sub_raw);

/* 0x00184350 */
void EnbReverbController_PlaySfxThunk(void *sub_raw, s32 mode);

/* 0x00184360 */
s32 EnbEcho3App_RunMainLoop(s32 argc, char **argv);

#ifdef __cplusplus
}
#endif

#endif /* ENB_RENDER_GHOST_RENDER_GROUP_H */
