#ifndef ENB_RENDER_GHOST_VMD_PASS6_H
#define ENB_RENDER_GHOST_VMD_PASS6_H

#include "common.h"
#include "types/all_types.h"

#ifndef ENB_GS_REG_TEXA
#define ENB_GS_REG_TEXA 0x44ULL
#endif

typedef struct EnbGhostFilterOverlayView {
    u8 reserved_00[0x3C];
    f32 alpha_hi_3c;
    f32 alpha_lo_40;
    u8 reserved_44[0x40];
    f32 depth_min_84;
    f32 depth_max_88;
} EnbGhostFilterOverlayView;

typedef struct EnbGhostVmdPassOverlayVtable {
    u32 reserved_00[7];
    void (*on_setup)(void *self, void *viewport);
} EnbGhostVmdPassOverlayVtable;

typedef struct EnbGhostVmdPassOverlayState {
    const EnbGhostVmdPassOverlayVtable *vtable; /* +0x00 (+0xBC on node) */
    u8 reserved_04[0x10];                        /* +0x04..+0x13 */
    EnbPoint2i base_origin;                      /* +0x14 (+0xD0 on node) */
    EnbPoint2i tex_origin;                       /* +0x1C (+0xD8 on node) */
    EnbRect4i disp_rect;                         /* +0x24 (+0xE0 on node) */
    u8 reserved_34[0x0C];                        /* +0x34..+0x3F */
    EnbRect4i uv_rect;                           /* +0x40 (+0xFC on node) */
    f32 blend_weight;                            /* +0x50 (+0x110 on node) */
} EnbGhostVmdPassOverlayState;

typedef struct EnbGhostVmdNodePassView {
    const EnbGhostRenderPassVtable *vtable;      /* +0x000 */
    u8 reserved_004[0x0C];                       /* +0x004 */
    const EnbGhostRenderSubVtable *sub_vtable;   /* +0x010 */
    s32 sub14_head;                              /* +0x014 */
    u8 reserved_018[0x0C];                       /* +0x018 */
    s32 sub_slot_a_24;                           /* +0x024 */
    s32 sub_slot_b_28;                           /* +0x028 */
    u8 reserved_02c[0x0C];                       /* +0x02C */
    f32 sub_scale_38;                            /* +0x038 */
    u8 reserved_03c[0x08];                       /* +0x03C */
    f32 lod_alpha_44;                            /* +0x044 */
    u8 reserved_048[0x74];                       /* +0x048 */
    EnbGhostVmdPassOverlayState overlay_bc;      /* +0x0BC */
    u8 reserved_114[0x21C];                      /* +0x114..+0x32F */
    EnbGhostRenderPassModel *model_ptr_330;      /* +0x330 */
    s32 pass_state_a;                            /* +0x334 */
    s32 pass_state_b;                            /* +0x338 */
    f32 depth_thresh[5];                         /* +0x33C..+0x34F */
    EnbRect4i tex_rect_350;                      /* +0x350 */
    EnbRect4i disp_rect_360;                     /* +0x360 */
    s32 tex_z_370;                               /* +0x370 */
} EnbGhostVmdNodePassView;

void EnbVmdMesh_SubmitPass5Overlay(
    void *node_raw,
    void *viewport_raw,
    const EnbRect4i *tex_rect,
    const EnbRect4i *disp_rect,
    const EnbRect4i *uv_rect,
    const EnbRect4i *alt_rect,
    const EnbVec4f *clip_vec,
    const EnbVec2f *pos_a,
    f32 scale_factor,
    const EnbVec2f *pos_b);

void EnbVmdMesh_SubmitPass6(
    void *node_raw,
    void *viewport_raw,
    const void *vec_f,
    const void *rect,
    const void *vec_e,
    void *unused,
    void *flag_out);

void EnbVmdBounds_ProjectRect(
    void *node_raw,
    void *vec_f,
    void *vec_g,
    const void *vec_e,
    const void *vec_d,
    const void *rect);

#endif /* ENB_RENDER_GHOST_VMD_PASS6_H */
