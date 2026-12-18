#ifndef ENB_RENDER_GHOST_DRAW_HOOK_H
#define ENB_RENDER_GHOST_DRAW_HOOK_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbGhostDrawHookRendererVtable {
    const void *reserved_slots[6];
    u32 (*check_active)(void *self);
} EnbGhostDrawHookRendererVtable;

typedef struct EnbGhostDrawHookRenderer {
    const EnbGhostDrawHookRendererVtable *vtable;
} EnbGhostDrawHookRenderer;

typedef struct EnbGhostDrawHookUnit {
    u8 reserved_00[0x20];
    u8 light_slot[0x0C];
    EnbModelMatrixRenderSlot matrix_slot;
    u8 reserved_4c[0x84];
    EnbMat44 world_mtx;
} EnbGhostDrawHookUnit;

typedef struct EnbGhostDrawHookNodeView {
    const void *vtable;
    const void *sub_vtable;
    EnbGhostDrawHookUnit *unit;
    void *vmd_node;
} EnbGhostDrawHookNodeView;

typedef struct EnbGhostDrawHookPassEnv {
    u8 reserved_00[0x100];
    EnbVec3f focus_pos;
    u8 reserved_10c[0x70];
    f32 ghost_alpha_scale;
    u8 reserved_180[0x50];
} EnbGhostDrawHookPassEnv;

typedef struct EnbGhostDrawHookRenderTarget {
    u8 reserved_00[0x410];
    EnbGhostDrawHookPassEnv passes[2];
    u8 secondary_active;
    u8 primary_active;
    u8 force_primary_only;
    u8 reserved_7b3[5];
} EnbGhostDrawHookRenderTarget;

typedef struct EnbGhostDrawHookRenderCtx {
    u8 reserved_00[0xA0];
    EnbMat44 light_dir_mat;
    u8 reserved_e0[0x30];
    EnbGifStreamCursor *gif_cursor;
    u8 reserved_114[0x0C];
    EnbMat44 work_mat_120;
    EnbMat44 work_mat_160;
    EnbMat44 work_mat_1a0;
    u8 reserved_1e0[0x08];
    EnbGhostDrawHookRenderTarget *render_target;
    void *active_light_ptr;
} EnbGhostDrawHookRenderCtx;

typedef struct EnbGhostDrawHookVertex {
    u8 reserved_00[0x30];
    EnbVec3f pos;
} EnbGhostDrawHookVertex;

/* 0x0024FB30..0x00250DB0: Ghost VMD draw hook & GS stream helpers */
void EnbGhostDrawHook_RegisterDebugTweakers(void *unused_raw, void *parent_folder_raw);
void EnbGhostDrawHook_Submit(void *draw_hook, void *model_sys, void *renderer);
void EnbGhostDrawHook_DrawVmdPass(void *vmd_ctrl_raw, void *render_ctx_raw, void *bone_mats, void *vmd_opts);
void EnbGhostDrawHook_PushGsRgbaq(void *cursor_raw, const u64 *val_ptr);
void EnbGhostDrawHook_PushGsTest2(void *cursor_raw, const u64 *val_ptr);
void EnbGhostDrawHook_PushGsTest1(void *cursor_raw, const u64 *val_ptr);
void EnbGhostDrawHook_PushGsAlpha2(void *cursor_raw, const u64 *val_ptr);
void EnbGhostDrawHook_PushGsAlpha1(void *cursor_raw, const u64 *val_ptr);
void EnbGhostDrawHook_PushGsClamp1(void *cursor_raw, const u64 *val_ptr);
u64 *EnbGhostDrawHook_CopyWord64A(u64 *dst, const u64 *src);
void EnbGhostDrawHook_PushGsFrame2(void *cursor_raw, const u64 *val_ptr);
u64 *EnbGhostDrawHook_CopyWord64B(u64 *dst, const u64 *src);
void EnbGhostDrawHook_BindMaterialGsSimple(void *ctrl_raw, void *cursor_raw, void *mat_raw, u8 slot_tag,
                                           u8 prim_flag);
void EnbGhostDrawHook_EmitEnvAndNormalPacket(void *vmd_layout_raw, void *draw_ctrl_raw, void *gif_cursor_raw,
                                             const void *vertex_raw);
void EnbGhostDrawHook_EmitSplitPrim(void *ctrl_raw, void *render_ctx_raw, void *cursor_raw, const void *prim_raw);
s32 EnbGhostDrawHook_CalcPacketSize(void *ctrl_raw, void *render_ctx_raw, void *bone_mats, void *mat_opts);
void EnbGhostDrawHook_SubmitNode(void *hook_raw, void *render_ctx_raw);
void EnbGhostDrawHook_NoopA(void);
void EnbGhostDrawHook_NoopB(void);

#endif
