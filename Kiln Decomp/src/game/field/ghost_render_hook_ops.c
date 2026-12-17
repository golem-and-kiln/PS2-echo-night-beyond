#include "field/ghost_render_hook_ops.h"
#include "field/hit_debug_probes.h"
#include "game_protos.h"
#include "globals.h"

static void *enb_adjust_this_minus_4(void *sub_self_raw) {
    u8 *bytes = sub_self_raw;
    return bytes - 4;
}

static void enb_ghost_hook_fill_cylinder(const EnbGhostRenderHookView *hook, EnbCylCollider *cyl) {
    cyl->pos = *hook->pos_ref;
    cyl->reserved_w = 1.0f;
    cyl->height = hook->half_height;
    cyl->radius = hook->radius;
}

void EnbGhostRenderHook_DrawRange(EnbGhostRenderHookView *hook, EnbDrawViewport *viewport) {
    u32 rgba_val = ENB_GHOST_HOOK_DEBUG_RGBA;

    EnbDrawViewport_DrawCylinderScaled(viewport, hook->pos_ref, &rgba_val, hook->radius, hook->half_height);
}

void EnbGhostRenderHook_Init(void *hook_raw) {
    EnbGhostRenderHookView *hook = hook_raw;
    const void *default_pos_raw = kEnbRoData_Table_1874;

    hook->pos_ref = default_pos_raw;
    hook->radius = 0.0f;
    hook->half_height = 0.0f;
}

s32 EnbGhostRenderHook_TestCylinder(const EnbGhostRenderHookView *hook, const EnbCylCollider *other, EnbGhostCylPushResult *out_push) {
    EnbCylCollider self_cyl;
    s32 hit;

    enb_ghost_hook_fill_cylinder(hook, &self_cyl);
    hit = EnbGeom_ResolveCylinderPair(&self_cyl, other, &out_push->push);
    out_push->clear_word_20 = 0U;
    return (hit != 0) ? 1 : 0;
}

void EnbGhostRenderHook_SetRange(void *hook_obj, const void *pos_ref, f32 radius, f32 half_height) {
    EnbGhostRenderHookView *hook = hook_obj;

    if (pos_ref != NULL) {
        hook->pos_ref = pos_ref;
    } else {
        const void *default_pos_raw = kEnbRoData_Table_1874;
        hook->pos_ref = default_pos_raw;
    }
    hook->radius = radius;
    hook->half_height = half_height;
}

s32 EnbGhostRenderHook_TestSegment(const EnbGhostRenderHookView *hook, const EnbSegment3f *seg, EnbVec2f *out_t_range) {
    EnbCylCollider self_cyl;

    enb_ghost_hook_fill_cylinder(hook, &self_cyl);
    return (EnbGeom_IntersectSegmentCollider(&self_cyl, seg, out_t_range) != 0) ? 1 : 0;
}

s32 EnbGhostRenderHook_TestSegmentSub(const EnbGhostRenderHookView *hook, const EnbCylCollider *other, EnbCylCollider *out_push) {
    EnbCylCollider self_cyl;

    enb_ghost_hook_fill_cylinder(hook, &self_cyl);
    return (EnbGeom_ResolveCylinderPair(&self_cyl, other, out_push) != 0) ? 1 : 0;
}

void EnbGhostRenderHook_DrawRangeThunk(void *sub_self_raw, EnbDrawViewport *viewport) {
    EnbGhostRenderHook_DrawRange(enb_adjust_this_minus_4(sub_self_raw), viewport);
}

void *EnbGhostRenderHook_DestroyThunk(void *sub_self_raw, s16 delete_flag) {
    return EnbGhostRenderHook_Destroy(enb_adjust_this_minus_4(sub_self_raw), delete_flag);
}

void EnbHitProbeCtx_RenderHitModelThunk(void *sub_self_raw, EnbDrawViewport *viewport) {
    EnbHitProbeCtx_RenderHitModel(enb_adjust_this_minus_4(sub_self_raw), viewport);
}

void *EnbHitProbeCtx_DestroyThunk(void *sub_self_raw, s16 delete_flag) {
    return EnbHitProbeCtx_Destroy(enb_adjust_this_minus_4(sub_self_raw), delete_flag);
}
