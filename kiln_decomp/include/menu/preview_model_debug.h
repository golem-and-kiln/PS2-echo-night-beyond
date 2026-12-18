#ifndef ENB_MENU_PREVIEW_MODEL_DEBUG_H
#define ENB_MENU_PREVIEW_MODEL_DEBUG_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbPreviewTweakerFloatDesc {
    const u32 *fmt_table;
    void *target_buf;
    s32 offset;
    f32 min_val;
    f32 max_val;
    f32 step_val;
    s32 precision_flag;
} EnbPreviewTweakerFloatDesc;

void EnbMenu_PreviewModel_InitDebug(void *preview_raw, void *debug_folder);
void EnbPreviewDebug_DrawSlotOverlay(void *obj_raw, const char *mat_name, EnbVec4f *out_pos, s32 divisor);
void EnbPreviewDebug_ApplyTintAndSelect(void *obj_raw);
void EnbPreviewScene_EnterView(void *scene_raw);
void EnbPreviewScene_LoadAreaLayouts(void *scene_raw, void *area_list_raw);
void EnbPreviewScene_SetViewTarget(void *scene_raw, void *target_info, const void *vec3_pos, u8 active_flag);
void EnbPreviewScene_Draw(void *scene_raw, void *viewport_raw);
void EnbPreviewScene_SubmitOrder(void *scene_raw);
void EnbPreviewScene_SyncMarkers(void *scene_raw, void *pad_input, f32 dt);
void EnbPreviewScene_Step(void *scene_raw, void *pad_input, f32 dt);

#endif
