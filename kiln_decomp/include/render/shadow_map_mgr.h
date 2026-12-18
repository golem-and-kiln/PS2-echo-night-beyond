#ifndef ENB_RENDER_SHADOW_MAP_MGR_H
#define ENB_RENDER_SHADOW_MAP_MGR_H

#include "common.h"
#include "types/all_types.h"

#define ENB_SHADOW_CASTER_MAX 64

typedef struct EnbShadowCasterVtable {
    u32 reserved_00[9];
    u32 magic_id_24;
} EnbShadowCasterVtable;

typedef struct EnbShadowCasterSub {
    const EnbShadowCasterVtable *vtable;
} EnbShadowCasterSub;

typedef struct EnbShadowCasterNode {
    u32 reserved_00;
    const EnbShadowCasterSub *sub_04;
} EnbShadowCasterNode;

typedef struct EnbShadowCasterPayload {
    EnbVmdCtrlObject *vmd_node;
    void *bone_mats;
    s32 mat_count;
} EnbShadowCasterPayload;

typedef struct EnbShadowCasterSlot {
    const void *vtable;                  /* +0x00 */
    EnbShadowCasterPayload *payload_04;  /* +0x04 */
    u32 reserved_08[2];                  /* +0x08 */
    EnbVec4f pos_10;                     /* +0x10 */
} EnbShadowCasterSlot;

typedef struct EnbShadowCasterArray {
    EnbShadowCasterSlot *slots;          /* +0x00 (+0x04) */
    s32 capacity;                        /* +0x04 (+0x08) */
    u8 owned;                            /* +0x08 (+0x0C) */
    u8 reserved_09[3];                   /* +0x09 (+0x0D) */
} EnbShadowCasterArray;

typedef struct EnbShadowFrustumView {
    const void *vtable;                  /* +0x00 */
    u8 reserved_04[0x0C];                /* +0x04 */
    EnbMat44 inv_view_mat;               /* +0x10 */
    EnbMat44 proj_mat;                   /* +0x50 */
    EnbMat44 view_proj_mat;              /* +0x90 */
} EnbShadowFrustumView;

typedef struct EnbShadowMapMngView {
    const void *vtable;                  /* +0x00 */
    EnbShadowCasterArray array_04;       /* +0x04 */
    s32 count_10;                        /* +0x10 */
    s32 active_14;                       /* +0x14 */
    u8 reserved_18[8];                   /* +0x18 */
    EnbShadowFrustumView frustum_20;     /* +0x20 */
} EnbShadowMapMngView;

typedef struct EnbShadowDrawItemView {
    const void *vtable;                  /* +0x00 */
} EnbShadowDrawItemView;

typedef struct EnbShadowTargetPoolView {
    u8 reserved_00[0x420];               /* +0x000 */
    EnbMat44 cam_inv_mat_420;            /* +0x420 */
} EnbShadowTargetPoolView;

void EnbShadowMapMng_Render(void *mng_raw, void *viewport_raw);
s32 EnbShadowMapMng_AddCaster(void *mng_raw, void *caster_raw, const EnbVec3f *pos);
void EnbGhostCamera_Reset(void *cam_extra);
void *EnbGhostLayoutTail_Destroy(void *self_raw, s16 delete_flag);
void *EnbDrawCameraExtra_Construct(void *extra_obj);
s32 EnbShadowCasterArray_Alloc(void *array_raw, s32 count, const char *fmt, ...);
void EnbShadowMapMng_DrawCasterSlot(void *slot_raw, void *viewport_raw, void *cursor_raw, void *frustum_raw);
void *EnbShadowCasterSlot_Destroy(void *slot_raw, s16 delete_flag);
void *EnbShadowCasterSlot_Construct(void *slot_raw);
void EnbShadowMapMng_DrawCasterThunk(void *item_raw, void *viewport_raw, void *slot_raw, void *cursor_raw);
void *EnbShadowDrawItem_Destroy(void *item_raw, s16 delete_flag);
void EnbShadowFrustum_BuildAndPush(void *frustum_raw, void *viewport_raw, void *cursor_raw);
void EnbShadowCaster_SubmitDraw(void *unused_ctx, void *viewport_raw, void *gif_cursor_raw, void *caster_node_raw, void *bone_mats_raw, s32 mat_count);
void EnbShadowMapMng_BeginPassAndScissor(void *frustum_raw, void *viewport_raw, void *gif_cursor_raw);
void *EnbShadowFrustum_Destroy(void *frustum_raw, s16 delete_flag);

#endif /* ENB_RENDER_SHADOW_MAP_MGR_H */
