#ifndef ENB_RENDER_SCENE_MODEL_UNIT_H
#define ENB_RENDER_SCENE_MODEL_UNIT_H

#include "common.h"
#include "types/all_types.h"

#ifdef __cplusplus
extern "C" {
#endif

void EnbDrawRenderTarget_SubmitSlot(void *render_target, s32 slot_id, void *viewport_raw, const void *color_rgba, s32 flag);
void EnbModelMatrixSlot_SubmitVmdSlot(EnbModelMatrixRenderSlot *slot, s32 slot_id, void *viewport_raw);
EnbVmdCtrlObject *EnbModelMatrixSlot_GetVmdSlot(EnbModelMatrixRenderSlot *slot, s32 slot_id);
void EnbSceneLoaderSubObj_InitZero(void *sub_raw);
void EnbSceneLoaderSubObj_ResetTransforms(EnbSceneModelSubObj *sub, void *param);
void EnbSceneLoaderSubObj_Cleanup(void *sub);
s32 EnbSceneLoaderSubObj_BindUnit(EnbSceneModelSubObj *sub, EnbSceneModelUnit *unit);
EnbVmdCtrlObject *EnbSceneModelUnit_GetVmdSlot(EnbSceneModelUnit *unit, s32 slot_id);
s32 EnbSceneModelUnit_CalcVramPages(void);
void EnbSceneDataLoader_BaseCleanup(void *self_raw);
void EnbSceneModelUnit_PrepareDrawSlots(EnbSceneModelUnit *unit);
void EnbSceneModelUnit_LoadFromIni(EnbSceneModelUnit *unit, const EnbSceneModelLoadDesc *load_desc);
void *EnbReverbIniBuf_Destroy(void *self_raw, s16 delete_flag);
void *EnbReverbIniBuf_AllocBlock(void *self_raw, s32 size);
void EnbReverbIniBuf_FreeBlock(void *self_raw, void *ptr);

#ifdef __cplusplus
}
#endif

#endif /* ENB_RENDER_SCENE_MODEL_UNIT_H */
