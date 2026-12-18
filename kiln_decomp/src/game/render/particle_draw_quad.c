#include "render/particle_draw_quad.h"
#include "game_protos.h"
#include <math.h>

static void enb_quad_transform_point(const EnbMat44 *mat, const EnbVec4f *in_vec, EnbVec4f *out_vec) {
    out_vec->x = mat->m[0][0] * in_vec->x + mat->m[1][0] * in_vec->y + mat->m[2][0] * in_vec->z + mat->m[3][0] * in_vec->w;
    out_vec->y = mat->m[0][1] * in_vec->x + mat->m[1][1] * in_vec->y + mat->m[2][1] * in_vec->z + mat->m[3][1] * in_vec->w;
    out_vec->z = mat->m[0][2] * in_vec->x + mat->m[1][2] * in_vec->y + mat->m[2][2] * in_vec->z + mat->m[3][2] * in_vec->w;
    out_vec->w = mat->m[0][3] * in_vec->x + mat->m[1][3] * in_vec->y + mat->m[2][3] * in_vec->z + mat->m[3][3] * in_vec->w;
}

/* 0x00268790 */
void EnbParticleDraw_SubmitQuad(void *emitter_raw, const void *ctrl_raw, EnbRenderContext *render_ctx,
                                void *prim_start, void *prim_end, const void *bone_mats,
                                s32 mat_count, s32 mat_idx, const void *light_arr, const void *light_list) {
    EnbDrawZOrderAux *aux = emitter_raw;
    const EnbQuadDrawCtrl *ctrl = ctrl_raw;
    const EnbQuadPrimNode *prim = prim_start;
    const EnbMat44 *mats = bone_mats;
    EnbQuadDrawChain *entry;
    EnbVec4f local_pos;
    EnbVec4f proj_pos;
    f32 scale;
    u8 raw_layer;
    s32 bucket_id;

    if (aux->count >= 0xFF) {
        return;
    }

    scale = 1.0f / (*ctrl->desc_ptr_04)->inv_scale_20;
    local_pos.x = (f32)prim->bounds->x * scale;
    local_pos.y = (f32)prim->bounds->y * scale;
    local_pos.z = (f32)prim->bounds->z * scale;
    local_pos.w = 1.0f;
    enb_quad_transform_point(&mats[mat_idx], &local_pos, &proj_pos);

    entry = &aux->entries[aux->count];
    entry->ctrl = (void *)(uptr)ctrl_raw;
    entry->render_ctx = render_ctx;
    entry->prim_start = prim_start;
    entry->prim_end = prim_end;
    entry->bone_mats = bone_mats;
    entry->mat_count = mat_count;
    entry->mat_idx = mat_idx;
    entry->light_arr = light_arr;
    entry->light_list = light_list;
    aux->count += 1;

    raw_layer = prim->mat->layer_34;
    if (raw_layer < 0x10U) {
        bucket_id = 0x0F - (s32)(raw_layer & 0x0FU);
    } else {
        bucket_id = (s32)(raw_layer & 0x1FU);
    }
    EnbDrawZOrderTable_EnqueueProjected(&aux->zorder_table, bucket_id, entry, &proj_pos);
}

/* 0x00268920 */
void EnbDrawZOrderAux_Flush(void *zorder_aux, void *viewport_raw) {
    EnbDrawZOrderAux *aux = zorder_aux;
    const EnbDrawZOrderVtable *vt = aux->zorder_table.vtable;

    vt->flush(&aux->zorder_table, viewport_raw);
}

/* 0x00268940 */
void EnbMapEnv_ResetHudBuffer(void *hud_env_base) {
    EnbDrawZOrderAux *aux = hud_env_base;

    aux->count = 0;
    EnbDrawZOrderTable_ResetBuckets(&aux->zorder_table);
}

/* 0x00268950 */
void EnbDrawZOrderAux_Cleanup(void *zorder_aux) {
    EnbDrawZOrderAux *aux = zorder_aux;

    EnbGhostTrailNode_Cleanup(&aux->zorder_table);
}

/* 0x00268960 */
void EnbDrawZOrderAux_Reset(void *zorder_aux) {
    EnbDrawZOrderAux *aux = zorder_aux;
    u8 *flags;
    s32 i;

    EnbDrawZOrderTable_InitBuckets(&aux->zorder_table, 0x20, 0x3E8, -100.0f, 100.0f);
    for (i = 0; i < 0x20; i += 8) {
        flags = aux->zorder_table.flags_slot.data;
        flags[i + 0] = 1U;
        flags[i + 1] = 1U;
        flags[i + 2] = 1U;
        flags[i + 3] = 1U;
        flags[i + 4] = 1U;
        flags[i + 5] = 1U;
        flags[i + 6] = 1U;
        flags[i + 7] = 1U;
    }
}

/* 0x00268A20 */
void EnbQuadDrawChain_Execute(void *chain_raw, void *render_ctx_raw) {
    EnbQuadDrawChain *chain = chain_raw;
    EnbRenderContext *render_ctx = render_ctx_raw;
    EnbQuadDrawCtrl *ctrl = chain->ctrl;

    if (chain->light_list != NULL) {
        render_ctx->light_list = (void *)(uptr)chain->light_list;
    }
    if (chain->light_arr != NULL) {
        render_ctx->light_array = (void *)(uptr)chain->light_arr;
    }
    ctrl->vtable->submit_pass(ctrl, render_ctx, chain->prim_start, chain->prim_end,
                              chain->bone_mats, chain->mat_count, chain->mat_idx);
}

/* 0x00268A70 */
void EnbGhostTail_SetMirrorPlane(void *tail_sub, s32 enabled, s32 plane_id, const EnbVec3f *pos) {
    EnbGhostMirrorPlaneState *mirror = tail_sub;

    (void)enabled;
    mirror->plane_id_00 = (u8)plane_id;
    mirror->pos_10 = *pos;
    mirror->w_1c = 1.0f;
}

/* 0x00268AA0 */
void EnbGhostTail_SetShadowActive(void *tail_sub, s32 slot, s32 active) {
    EnbGhostMirrorPlaneState *mirror = tail_sub;

    (void)slot;
    mirror->shadow_active_20 = (u8)active;
}

/* 0x00268AB0 */
s32 EnbHitCull_TestAndProject(EnbHitCullNode *cull_node, EnbVec4f *out_vec, const void *draw_param) {
    const EnbGhostMirrorPlaneState *mirror = (const void *)cull_node;
    const EnbVec3f *src_pos = draw_param;

    if (mirror->plane_id_00 == 0U) {
        if (fabsf(src_pos->x - mirror->pos_10.x) > 2.0f) {
            return 0;
        }
    }

    out_vec->x = src_pos->x;
    out_vec->y = src_pos->y;
    out_vec->z = src_pos->z - 2.0f * (src_pos->z - mirror->pos_10.z);
    out_vec->w = 1.0f;
    return 1;
}
