#ifndef ENB_RENDER_GHOST_SHADER_ITEMS_H
#define ENB_RENDER_GHOST_SHADER_ITEMS_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbGhostShaderItemScene {
    const void *vtable_00;        /* +0x00 */
    const void *sub_vtable_04;    /* +0x04 */
    u8 reserved_08[8];            /* +0x08 */
    const void *entry_vt_10;      /* +0x10 */
    void *entry_ptr_14;           /* +0x14 */
    u32 entry_count_18;           /* +0x18 */
    u32 entry_cap_1c;             /* +0x1C */
    u64 entry_slots_20[8];        /* +0x20..+0x5F */
    const void *node_vt_60;       /* +0x60 */
    void *node_ptr_64;            /* +0x64 */
    u32 node_count_68;            /* +0x68 */
    u32 node_cap_6c;              /* +0x6C */
    u8 reserved_70[0x140];        /* +0x70..+0x1AF */
    const void *model_vt_1b0;     /* +0x1B0 */
    u8 item_archive_1b4[0x96C];   /* +0x1B4..+0xB1F */
    u8 dbg_entry_b20[0x18];       /* +0xB20..+0xB37 */
    u8 anim_ctrl_b38[0x38];       /* +0xB38..+0xB6F */
    u8 draw_target_b70[0x810];    /* +0xB70..+0x137F */
    u8 mi3_array_1380[0x10];      /* +0x1380..+0x138F */
    u8 title_mgr_1390[0x7FC];     /* +0x1390..+0x1B8B */
    f32 scale_1b8c;               /* +0x1B8C */
    f32 rot_y_1b90;               /* +0x1B90 */
    u8 reserved_1b94[0x0C];       /* +0x1B94..+0x1B9F */
} EnbGhostShaderItemScene;

void EnbGhostShaderItem_DrawOverlay(void *scene_raw, void *viewport_raw);
void EnbGhostShaderItem_EnqueueDraw(void *scene_raw);
void EnbGhostShaderItem_StepRotate(void *scene_raw, void *input_raw, f32 dt);
void EnbGhostShaderItem_UnloadModel(void *scene_raw);
void EnbGhostShaderItem_CloseScene(void *scene_raw);
void EnbGhostShaderItem_OpenScene(void *scene_raw);
void *EnbGhostShaderItem_Construct(void *scene_raw);
const void *EnbGhostShaderItem_GetTypeName(void);
void EnbGhostShaderItem_DrawOverlayThunk04(void *sub_raw, void *viewport_raw);
void *EnbGhostShaderItem_DestroyThunk04(void *sub_raw, s16 delete_flag);

#endif /* ENB_RENDER_GHOST_SHADER_ITEMS_H */
