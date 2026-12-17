#ifndef ENB_RENDER_VMD_HIT_BOUNDS_H
#define ENB_RENDER_VMD_HIT_BOUNDS_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbVmdHitLightEntry {
    u8 reserved_00[0x10];
    EnbVec3f dir;
    u32 reserved_1c;
    EnbVec3f diffuse_color;
    u32 reserved_2c;
    EnbVec3f spec_color;
} EnbVmdHitLightEntry;

typedef struct EnbVmdHitLightSource {
    u8 reserved_00[0x8C];
    f32 rot_x;
    f32 rot_y;
    EnbVec3f ambient_spec;
} EnbVmdHitLightSource;

typedef struct EnbVmdHitBssTargets {
    s32 *flag_a;
    s32 *flag_b;
    s32 *clear_words[4];
    u8 *mat_snapshot_a;
    u8 *mat_snapshot_b;
} EnbVmdHitBssTargets;

void EnbVmdHit_DrawUnitBounds(void *ctx_a, void *ctx_b, void *ctx_c, const void *color_or_scale);
void EnbVmdHit_BindMaterialGsPacket(EnbVmdCtrlObject *ctrl, EnbGifStreamCursor *cursor, EnbVmdDrawMaterial *mat);
s32 EnbVmdHit_CalcPacketSize(EnbVmdCtrlObject *ctrl, void *model_pos, void *render_opts, s32 max_bytes);
void EnbVmdHit_SubmitAltBoundsPass(
    EnbVmdCtrlObject *ctrl,
    EnbRenderContext *render_ctx,
    void *sort_owner,
    void *sort_head,
    void *sort_tail,
    void *bone_mats,
    s32 mat_count,
    s32 mesh_idx);
void EnbVmdHit_SubmitBoundsPass(
    void *ctx_a,
    void *ctx_b,
    s32 word_a,
    s32 word_b,
    const void *hit_state,
    s32 flag_a,
    s32 flag_b,
    f32 scale_a,
    f32 scale_b);
void EnbVmdEffect_PreloadTextures(EnbVmdCtrlObject *ctrl, EnbGifStreamCursor *cursor);
void EnbVmdEffect_BindMaterialGsPacket(EnbVmdCtrlObject *ctrl, EnbGifStreamCursor *cursor, EnbVmdDrawMaterial *mat);
s32 EnbVmdEffect_CalcPacketSize(EnbVmdCtrlObject *ctrl, void *model_pos, void *render_opts, s32 max_bytes);

#endif /* ENB_RENDER_VMD_HIT_BOUNDS_H */
