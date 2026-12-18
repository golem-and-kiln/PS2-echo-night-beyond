#include "field/hit_debug_probes.h"
#include "game_protos.h"
#include "globals.h"
#include "sdk/ee_sdk.h"
#include <math.h>

static void enb_hit_probe_ensure_arena_init(void) {
    if (!gEnbMemoryArena_Initialized) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbBss_Buffer_241);
        gEnbMemoryArena_Initialized = 1U;
    }
}

void EnbVmdHitRender_DrawDefaultScale(void *ctx_a, void *ctx_b, void *ctx_c) {
    EnbVec3f unit_scale;

    unit_scale.x = 1.0f;
    unit_scale.y = 1.0f;
    unit_scale.z = 1.0f;
    EnbVmdHit_DrawUnitBounds(ctx_a, ctx_b, ctx_c, &unit_scale);
}

void EnbVmdHitRender_Noop(void *self_raw) {
    (void)self_raw;
}

void EnbVmdHitRender_SubmitPass(void *ctx_a, void *ctx_b, const EnbVmdHitBoundsArg *bounds_obj) {
    void *env_view_raw = gEnbScene_DefaultEnvRootPtr->env_view;
    EnbCoreEnvHitView *env_view = env_view_raw;

    EnbVmdHit_SubmitBoundsPass(ctx_a, ctx_b, bounds_obj->bone_mats_word, bounds_obj->bone_mat_count,
                               env_view->hit_state_94, 1, 0, 1.0f, 1.0f);
}

void EnbHitZOrder_EnqueueItem(EnbHitZOrderEntry *out_entry, EnbHitZOrderOwner *owner, s32 draw_layer,
                              void *draw_param, void *tag_obj, const EnbVec3f *pos, EnbHitCullNode *cull_node) {
    EnbVec3f local_pos = *pos;

    if (cull_node->active == 0U) {
        return;
    }

    {
        EnbVec4f cull_vec;
        cull_vec.w = 1.0f;
        if ((EnbHitCull_TestAndProject(cull_node, &cull_vec, draw_param) & 0xFF) == 0) {
            return;
        }
        if (gEnbWorld_DrawOrderEnabled[draw_layer] == 1U) {
            if (draw_layer != 7) {
                EnbDrawZOrderTable_EnqueueProjected(&owner->zorder_main, draw_layer, out_entry, &cull_vec);
            } else if (gEnbGp_State_308 == 1U) {
                EnbDrawZOrderTable_EnqueueProjected(&owner->zorder_alt, 0x0F, out_entry, &cull_vec);
            }
        }
    }

    out_entry->tag_obj = tag_obj;
    out_entry->pos = local_pos;
    out_entry->bounds_pos = cull_node->pos;
    out_entry->w_one = 1.0f;
}

const f32 *EnbMath_MaxF32Ptr(const f32 *a, const f32 *b) {
    return (*a < *b) ? b : a;
}

const f32 *EnbMath_MinF32Ptr(const f32 *a, const f32 *b) {
    return (*a <= *b) ? a : b;
}

void *EnbHitProbeCtx_Destroy(void *self_raw, s16 delete_flag) {
    EnbHitProbeObj *probe = self_raw;

    if (self_raw == NULL) {
        return NULL;
    }

    {
        const void *vt_base = gEnbData_Table_289;
        const void *vt_sub = gEnbData_Table_290;
        probe->vtable = vt_base;
        probe->sub_vtable = vt_sub;
    }
    probe->vtable = kEnbGhostRenderHookBase_Vtable;
    probe->sub_vtable = kEnbDrawBase_Vtable;
    probe->vtable = &kEnbMiBase_Vtable;

    if (delete_flag > 0) {
        enb_hit_probe_ensure_arena_init();
        EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, self_raw);
    }
    return self_raw;
}

void EnbHitProbeCtx_RenderHitModel(EnbHitProbeObj *probe, EnbDrawViewport *viewport) {
    EnbHitDrawCtx draw_ctx;
    EnbOwnedMemBuf scratch_buf;

    if (probe->span_ctrl == NULL || !EnbSpanCtrl_IsClassTagMatch(*probe->span_ctrl)) {
        return;
    }

    {
        const void *cursor_vt = kEnbSceneLinkCursor_Vtable;
        scratch_buf.vtable = cursor_vt;
    }
    scratch_buf.vtable = &kEnbScratchMemBuf_Vtable;
    scratch_buf.data = NULL;
    scratch_buf.size = 0U;
    scratch_buf.owned = 0U;

    {
        void *hit_ref = probe->span_ctrl;
        draw_ctx.model = NULL;
        EnbHitDrawCtx_RenderModel(&draw_ctx, viewport, hit_ref, probe->hit_data);
    }

    scratch_buf.vtable = &kEnbScratchMemBuf_Vtable;
    EnbOwnedMemBuf_Clear(&scratch_buf);
    {
        const void *cursor_vt = kEnbSceneLinkCursor_Vtable;
        scratch_buf.vtable = cursor_vt;
    }
    EnbOwnedMemBuf_Clear(&scratch_buf);
}

s32 EnbHitProbeCtx_RunFloorRay(EnbHitProbeObj *probe, EnbHitRayResult *out_res, const EnbCollisionProbeInit *init_params) {
    EnbCollisionProbeCtx *ctx;
    EnbVec3f delta;
    f32 dist;

    if (probe->span_ctrl == NULL || !EnbSpanCtrl_IsClassTagMatch(*probe->span_ctrl) || probe->hit_data == NULL) {
        return 0;
    }

    ctx = EnbCollision_InitFloorProbe(init_params);
    if ((s8)gEnbGp_State_105 == 0) {
        void *cb_raw = gEnbGp_State_106;
        EnbHitProbeCallbackSlot *cb = cb_raw;
        gEnbGp_State_108 = 0;
        cb->vtable = gEnbData_Table_386;
        gEnbGp_State_107 = (s32)EnbBits_F32ToU32(1.0f);
        gEnbGp_State_105 = 1;
    }

    EnbFloorHitCb_Reset(gEnbGp_State_106);
    EnbCollision_RunFloorProbe(ctx, gEnbGp_State_106, probe->span_ctrl, probe->hit_data);
    EnbFloorHitCb_ComputeDelta(&delta, gEnbGp_State_106);

    dist = sqrtf((delta.x * delta.x) + (delta.y * delta.y) + (delta.z * delta.z));
    out_res->dist = dist;
    out_res->dir.x = delta.x / dist;
    out_res->dir.y = delta.y / dist;
    out_res->dir.z = delta.z / dist;
    out_res->w_one = 1.0f;
    out_res->hit_flags = gEnbGp_State_109;
    return 1;
}

s32 EnbHitProbeCtx_RunWallRay(EnbHitProbeObj *probe, EnbHitRayResult *out_res, const EnbCollisionProbeInit *init_params) {
    EnbCollisionProbeCtx *ctx;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 dist;

    if (probe->span_ctrl == NULL || !EnbSpanCtrl_IsClassTagMatch(*probe->span_ctrl) || probe->hit_data == NULL) {
        return 0;
    }

    ctx = EnbCollision_InitWallProbe(init_params);
    if ((s8)gEnbGp_State_95 == 0) {
        void *cb_raw = gEnbGp_State_96;
        EnbHitProbeCallbackSlot *cb = cb_raw;
        const void *vt_val = gEnbData_Table_387;
        cb->vtable = vt_val;
        gEnbGp_State_95 = 1;
        gEnbGp_State_100 = (s32)EnbBits_F32ToU32(1.0f);
        gEnbGp_State_104 = (s32)EnbBits_F32ToU32(1.0f);
    }

    EnbWallHitCb_Reset(gEnbGp_State_96);
    EnbCollision_RunWallProbe(ctx, gEnbGp_State_96, probe->span_ctrl, probe->hit_data);

    dx = gEnbGp_State_97 + gEnbGp_State_101;
    dy = gEnbGp_State_98 + gEnbGp_State_102;
    dz = gEnbGp_State_99 + gEnbGp_State_103;
    dist = sqrtf((dx * dx) + (dy * dy) + (dz * dz));

    out_res->dist = dist;
    out_res->dir.x = dx / dist;
    out_res->dir.y = dy / dist;
    out_res->dir.z = dz / dist;
    out_res->w_one = 1.0f;
    return 1;
}

s32 EnbHitProbeCtx_RunSphereRay(EnbHitProbeObj *probe, EnbHitSphereResult *out_res, const EnbSegment3f *ray) {
    void *ctx_raw = gEnbGp_State_113;
    EnbCollisionProbeCtx *ctx = ctx_raw;

    if (probe->span_ctrl == NULL || !EnbSpanCtrl_IsClassTagMatch(*probe->span_ctrl) || probe->hit_data == NULL) {
        return 0;
    }

    if ((s8)gEnbGp_State_112 == 0) {
        EnbCollision_ResetProbeBase(ctx);
        gEnbGp_State_112 = 1;
    }

    {
        void *ctx_mat_raw = gEnbGp_State_113;
        EnbVec4f seg_rows[2];
        seg_rows[0].x = ray->start.x;
        seg_rows[0].y = ray->start.y;
        seg_rows[0].z = ray->start.z;
        seg_rows[0].w = ray->start_w;
        seg_rows[1].x = ray->delta.x;
        seg_rows[1].y = ray->delta.y;
        seg_rows[1].z = ray->delta.z;
        seg_rows[1].w = ray->delta_w;
        EnbMat44_CopyLowerRows(ctx_mat_raw, seg_rows);
    }
    if ((s8)gEnbGp_State_90 == 0) {
        void *cb_raw = gEnbGp_State_91;
        EnbHitProbeCallbackSlot *cb = cb_raw;
        gEnbGp_State_94 = 0;
        cb->vtable = gEnbData_Table_388;
        gEnbGp_State_92 = (s32)EnbBits_F32ToU32(1.0f);
        gEnbGp_State_90 = 1;
    }

    gEnbGp_State_93 = 0U;
    EnbCollision_RunSphereProbe(ctx, gEnbGp_State_91, probe->span_ctrl, probe->hit_data);

    if (gEnbGp_State_93 != 0U) {
        void *cb_raw = gEnbGp_State_91;
        const EnbHitSphereCallbackBuf *cb = cb_raw;
        f32 dx = cb->hit_pos.x - ray->start.x;
        f32 dy = cb->hit_pos.y - ray->start.y;
        f32 dz = cb->hit_pos.z - ray->start.z;
        f32 hit_dist = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
        f32 ray_len = sqrtf((ray->delta.x * ray->delta.x) + (ray->delta.y * ray->delta.y) + (ray->delta.z * ray->delta.z));
        f32 hit_t = hit_dist / ray_len;

        out_res->t_min = hit_t;
        out_res->t_max = hit_t;
        out_res->hit_flags = cb->hit_flags;
        return 1;
    }
    return 0;
}
