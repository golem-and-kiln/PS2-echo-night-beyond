#include <math.h>
#include <string.h>

#include "render/vmd_scissor_rig.h"
#include "globals.h"
#include "game_protos.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

static EnbVmdVu0WorkRegs sEnbVmd_Vu0Regs;

EnbVmdVu0WorkRegs *EnbVmdScissorRig_GetVu0Regs(void) {
    return &sEnbVmd_Vu0Regs;
}

static f32 enb_vmd_absf(f32 x) {
    return (x < 0.0f) ? -x : x;
}

static f32 enb_vmd_clampf(f32 x, f32 lo, f32 hi) {
    if (x < lo) {
        return lo;
    }
    if (x > hi) {
        return hi;
    }
    return x;
}

static void enb_vmd_mul_mat_vec4(EnbVec4f *out, const EnbVec4f cols[4], const EnbVec4f *v) {
    out->x = cols[0].x * v->x + cols[1].x * v->y + cols[2].x * v->z + cols[3].x * v->w;
    out->y = cols[0].y * v->x + cols[1].y * v->y + cols[2].y * v->z + cols[3].y * v->w;
    out->z = cols[0].z * v->x + cols[1].z * v->y + cols[2].z * v->z + cols[3].z * v->w;
    out->w = cols[0].w * v->x + cols[1].w * v->y + cols[2].w * v->z + cols[3].w * v->w;
}

static void enb_vmd_mul_mat_mat(EnbVec4f out[4], const EnbVec4f a[4], const EnbVec4f b[4]) {
    s32 i;
    for (i = 0; i < 4; i++) {
        enb_vmd_mul_mat_vec4(&out[i], a, &b[i]);
    }
}

static void enb_vmd_lerp_vec4(EnbVec4f *out, const EnbVec4f *a, const EnbVec4f *b, f32 t) {
    out->x = a->x + t * (b->x - a->x);
    out->y = a->y + t * (b->y - a->y);
    out->z = a->z + t * (b->z - a->z);
    out->w = a->w + t * (b->w - a->w);
}

static void enb_vmd_interp_common_attrs(
    const EnbVmdScissorRig *rig,
    EnbVmdScissorVert *out_vert,
    const EnbVmdScissorVert *v0,
    const EnbVmdScissorVert *v1,
    f32 t_ndc,
    f32 t_world,
    f32 dx_world,
    f32 dy_world,
    f32 dz_world
) {
    f32 len_edge;
    f32 len_out;
    f32 t_arc;
    f32 inv_z;

    out_vert->pos_local.x = (t_world * out_vert->ndc.x) / rig->clip_mat_1b0.m[0][0];
    out_vert->pos_local.y = (t_world * out_vert->ndc.y) / rig->clip_mat_1b0.m[1][1];
    out_vert->pos_local.z = t_world;
    out_vert->pos_local.w = (t_world != 0.0f) ? (1.0f / t_world) : 0.0f;
    inv_z = out_vert->pos_local.w;
    out_vert->ndc.z = rig->clip_mat_1b0.m[3][2] + t_world * rig->clip_mat_1b0.m[2][2];
    out_vert->ndc.w = t_world;
    (void)inv_z;

    {
        f32 odx = out_vert->pos_local.x - v0->pos_local.x;
        f32 ody = out_vert->pos_local.y - v0->pos_local.y;
        f32 odz = out_vert->pos_local.z - v0->pos_local.z;
        len_edge = sqrtf(dx_world * dx_world + dy_world * dy_world + dz_world * dz_world);
        len_out = sqrtf(odx * odx + ody * ody + odz * odz);
    }

    if (len_edge <= 0.0f) {
        t_arc = 1.0f;
    } else {
        t_arc = len_out / len_edge;
        if (t_arc > 1.0f) {
            t_arc = 1.0f;
        }
    }

    out_vert->stq.x = v0->stq.x + t_arc * (v1->stq.x - v0->stq.x);
    out_vert->stq.y = v0->stq.y + t_arc * (v1->stq.y - v0->stq.y);
    out_vert->stq.z = 1.0f;

    if (rig->clip_normal_flag != 0U) {
        out_vert->normal.x = v0->normal.x + t_arc * (v1->normal.x - v0->normal.x);
        out_vert->normal.y = v0->normal.y + t_arc * (v1->normal.y - v0->normal.y);
        out_vert->normal.z = v0->normal.z + t_arc * (v1->normal.z - v0->normal.z);
        out_vert->tangent_or_uv.x = v0->tangent_or_uv.x + t_arc * (v1->tangent_or_uv.x - v0->tangent_or_uv.x);
        out_vert->tangent_or_uv.y = v0->tangent_or_uv.y + t_arc * (v1->tangent_or_uv.y - v0->tangent_or_uv.y);
        out_vert->tangent_or_uv.z = v0->tangent_or_uv.z + t_arc * (v1->tangent_or_uv.z - v0->tangent_or_uv.z);
        enb_vmd_lerp_vec4(&out_vert->extra_vec, &v0->extra_vec, &v1->extra_vec, t_ndc);
    }

    enb_vmd_lerp_vec4(&out_vert->color, &v0->color, &v1->color, t_ndc);
    out_vert->fog_alpha = v0->fog_alpha + t_ndc * (v1->fog_alpha - v0->fog_alpha);

    if (gEnbVmd_CalcLightmapUvLate != 0) {
        out_vert->lightmap_u = v0->lightmap_u + t_arc * (v1->lightmap_u - v0->lightmap_u);
    } else {
        out_vert->lightmap_u = v0->lightmap_u + t_ndc * (v1->lightmap_u - v0->lightmap_u);
    }
}

static void enb_vmd_interp_vert_xy(
    const EnbVmdScissorRig *rig,
    EnbVmdScissorVert *out_vert,
    const EnbVmdScissorVert *v0,
    const EnbVmdScissorVert *v1,
    f32 t_ndc,
    f32 cross_denom,
    f32 dx_world,
    f32 dy_world,
    f32 dz_world,
    s32 is_x_plane
) {
    f32 sx = rig->clip_mat_1b0.m[0][0];
    f32 sy = rig->clip_mat_1b0.m[1][1];
    f32 t_world;

    if (cross_denom == 0.0f) {
        f32 alt_num;
        f32 alt_den;
        if (is_x_plane != 0) {
            alt_num = sy * (dz_world * v0->pos_local.y - dy_world * v0->pos_local.z);
            alt_den = out_vert->ndc.y * dz_world - sy * dy_world;
        } else {
            alt_num = sx * (dz_world * v0->pos_local.x - dx_world * v0->pos_local.z);
            alt_den = out_vert->ndc.x * dz_world - sx * dx_world;
        }
        t_world = (alt_den != 0.0f) ? (alt_num / alt_den) : v0->pos_local.z;
    } else {
        t_world = (sx * sy * (dy_world * v0->pos_local.x - dx_world * v0->pos_local.y)) / cross_denom;
    }

    enb_vmd_interp_common_attrs(rig, out_vert, v0, v1, t_ndc, t_world, dx_world, dy_world, dz_world);
}

static void enb_vmd_clip_edge_axis(
    EnbVmdScissorRig *rig,
    EnbVmdScissorVert *out_vert,
    const EnbVmdScissorVert *v0,
    const EnbVmdScissorVert *v1,
    const EnbVec4f *delta,
    f32 plane_val,
    f32 t_ndc,
    s32 is_x_plane
) {
    f32 dx_world = v1->pos_local.x - v0->pos_local.x;
    f32 dy_world = v1->pos_local.y - v0->pos_local.y;
    f32 dz_world = v1->pos_local.z - v0->pos_local.z;
    f32 sx = rig->clip_mat_1b0.m[0][0];
    f32 sy = rig->clip_mat_1b0.m[1][1];
    f32 cross_denom;

    if (is_x_plane != 0) {
        out_vert->ndc.x = plane_val;
        out_vert->ndc.y = v0->ndc.y + t_ndc * delta->y;
    } else {
        out_vert->ndc.x = v0->ndc.x + t_ndc * delta->x;
        out_vert->ndc.y = plane_val;
    }

    cross_denom = (sy * out_vert->ndc.x * dy_world) - (sx * out_vert->ndc.y * dx_world);
    if (is_x_plane != 0) {
        EnbVmdScissorRig_InterpVertexX(rig, out_vert, v0, v1, plane_val, t_ndc, cross_denom, dx_world, dy_world, dz_world);
    } else {
        EnbVmdScissorRig_InterpVertexY(rig, out_vert, v0, v1, plane_val, t_ndc, cross_denom, dx_world, dy_world, dz_world);
    }
}

static s32 enb_vmd_vert_inside_plane(const EnbVmdScissorRig *rig, const EnbVmdScissorVert *v, EnbVmdClipAxisMode mode) {
    switch (mode) {
    case ENB_VMD_CLIP_POS_Y:
        return (v->ndc.y <= 1.0f) ? 1 : 0;
    case ENB_VMD_CLIP_NEG_Y:
        return (v->ndc.y >= -1.0f) ? 1 : 0;
    case ENB_VMD_CLIP_POS_X:
        return (v->ndc.x <= 1.0f) ? 1 : 0;
    case ENB_VMD_CLIP_NEG_X:
        return (v->ndc.x >= -1.0f) ? 1 : 0;
    case ENB_VMD_CLIP_NEAR_Z:
    default:
        return (v->pos_local.z >= rig->near_z) ? 1 : 0;
    }
}

static f32 enb_vmd_plane_value(const EnbVmdScissorRig *rig, EnbVmdClipAxisMode mode) {
    switch (mode) {
    case ENB_VMD_CLIP_POS_Y:
    case ENB_VMD_CLIP_POS_X:
        return 1.0f;
    case ENB_VMD_CLIP_NEG_Y:
    case ENB_VMD_CLIP_NEG_X:
        return -1.0f;
    case ENB_VMD_CLIP_NEAR_Z:
    default:
        return rig->near_z;
    }
}

static void enb_vmd_clip_forward(
    EnbVmdScissorRig *rig,
    EnbRenderContext *render_ctx,
    EnbVmdScissorVert *v0,
    EnbVmdScissorVert *v1,
    EnbVmdScissorVert *v2,
    EnbVec4f *edge_deltas,
    EnbVmdClipAxisMode mode
) {
    switch (mode) {
    case ENB_VMD_CLIP_POS_Y:
        EnbVmdScissorRig_EmitClippedTri(rig, render_ctx, v0, v1, v2);
        break;
    case ENB_VMD_CLIP_NEG_Y:
        EnbVmdScissorRig_ClipTriPosY(rig, render_ctx, v0, v1, v2, edge_deltas);
        break;
    case ENB_VMD_CLIP_POS_X:
        EnbVmdScissorRig_ClipTriNegY(rig, render_ctx, v0, v1, v2, edge_deltas);
        break;
    case ENB_VMD_CLIP_NEG_X:
        EnbVmdScissorRig_ClipTriPosX(rig, render_ctx, v0, v1, v2, edge_deltas);
        break;
    case ENB_VMD_CLIP_NEAR_Z:
        EnbVmdScissorRig_ClipTriNegX(rig, render_ctx, v0, v1, v2, edge_deltas);
        break;
    }
}

static void enb_vmd_clip_reenter(
    EnbVmdScissorRig *rig,
    EnbRenderContext *render_ctx,
    EnbVmdScissorVert *v0,
    EnbVmdScissorVert *v1,
    EnbVmdScissorVert *v2,
    EnbVec4f *edge_deltas,
    EnbVmdClipAxisMode mode
) {
    switch (mode) {
    case ENB_VMD_CLIP_POS_Y:
        EnbVmdScissorRig_ClipTriPosY(rig, render_ctx, v0, v1, v2, edge_deltas);
        break;
    case ENB_VMD_CLIP_NEG_Y:
        EnbVmdScissorRig_ClipTriNegY(rig, render_ctx, v0, v1, v2, edge_deltas);
        break;
    case ENB_VMD_CLIP_POS_X:
        EnbVmdScissorRig_ClipTriPosX(rig, render_ctx, v0, v1, v2, edge_deltas);
        break;
    case ENB_VMD_CLIP_NEG_X:
        EnbVmdScissorRig_ClipTriNegX(rig, render_ctx, v0, v1, v2, edge_deltas);
        break;
    case ENB_VMD_CLIP_NEAR_Z:
        EnbVmdScissorRig_ClipTriNearZ(rig, render_ctx, v0, v1, v2, edge_deltas);
        break;
    }
}

static void enb_vmd_clip_tri_against_plane(
    EnbVmdScissorRig *rig,
    EnbRenderContext *render_ctx,
    EnbVmdScissorVert *v0,
    EnbVmdScissorVert *v1,
    EnbVmdScissorVert *v2,
    EnbVec4f *edge_deltas,
    EnbVmdClipAxisMode mode
) {
    s32 in0 = enb_vmd_vert_inside_plane(rig, v0, mode);
    s32 in1 = enb_vmd_vert_inside_plane(rig, v1, mode);
    s32 in2 = enb_vmd_vert_inside_plane(rig, v2, mode);
    EnbVmdScissorVert *ring[5];
    s32 idx;

    if ((in0 != 0) && (in1 != 0) && (in2 != 0)) {
        enb_vmd_clip_forward(rig, render_ctx, v0, v1, v2, edge_deltas, mode);
        return;
    }

    if ((in0 == 0) && (in1 == 0) && (in2 == 0)) {
        return;
    }

    if (mode == ENB_VMD_CLIP_POS_X && gEnbVmd_PolySplitEnableX == 0) {
        return;
    }
    if (mode == ENB_VMD_CLIP_NEG_X && gEnbVmd_PolySplitEnableX == 0) {
        return;
    }
    if (mode == ENB_VMD_CLIP_POS_Y && gEnbVmd_PolySplitEnableY == 0) {
        return;
    }
    if (mode == ENB_VMD_CLIP_NEG_Y && gEnbVmd_PolySplitEnableY == 0) {
        return;
    }
    if (mode == ENB_VMD_CLIP_NEAR_Z && gEnbVmd_PolySplitEnableZ == 0) {
        return;
    }

    ring[0] = v0;
    ring[1] = v1;
    ring[2] = v2;
    ring[3] = v0;
    ring[4] = v1;

    for (idx = 0; idx < 3; idx++) {
        EnbVmdScissorVert *a = ring[idx];
        EnbVmdScissorVert *b = ring[idx + 1];
        EnbVmdScissorVert *c = ring[idx + 2];
        s32 ina = enb_vmd_vert_inside_plane(rig, a, mode);
        s32 inb = enb_vmd_vert_inside_plane(rig, b, mode);

        if (ina != inb) {
            EnbVmdScissorVert clipped;
            EnbVec4f delta;
            f32 plane_val = enb_vmd_plane_value(rig, mode);
            f32 denom = 0.0f;
            f32 num = 0.0f;

            memset(&clipped, 0, sizeof(clipped));
            if (mode == ENB_VMD_CLIP_POS_Y || mode == ENB_VMD_CLIP_NEG_Y) {
                delta.x = b->ndc.x - a->ndc.x;
                delta.y = b->ndc.y - a->ndc.y;
                delta.z = b->ndc.z - a->ndc.z;
                delta.w = b->ndc.w - a->ndc.w;
                denom = delta.y;
                num = plane_val - a->ndc.y;
                if (denom != 0.0f) {
                    EnbVmdScissorRig_ClipEdgeY(rig, &clipped, a, b, &delta, plane_val, num / denom);
                    enb_vmd_clip_reenter(rig, render_ctx, b, c, &clipped, &delta, mode);
                    enb_vmd_clip_reenter(rig, render_ctx, a, &clipped, c, &delta, mode);
                    return;
                }
            } else if (mode == ENB_VMD_CLIP_POS_X || mode == ENB_VMD_CLIP_NEG_X) {
                delta.x = b->ndc.x - a->ndc.x;
                delta.y = b->ndc.y - a->ndc.y;
                delta.z = b->ndc.z - a->ndc.z;
                delta.w = b->ndc.w - a->ndc.w;
                denom = delta.x;
                num = plane_val - a->ndc.x;
                if (denom != 0.0f) {
                    EnbVmdScissorRig_ClipEdgeX(rig, &clipped, a, b, &delta, plane_val, num / denom);
                    enb_vmd_clip_reenter(rig, render_ctx, b, c, &clipped, &delta, mode);
                    enb_vmd_clip_reenter(rig, render_ctx, a, &clipped, c, &delta, mode);
                    return;
                }
            } else {
                denom = b->pos_local.z - a->pos_local.z;
                num = plane_val - a->pos_local.z;
                if (denom != 0.0f) {
                    EnbVmdScissorRig_ClipEdgeNearZ(rig, &clipped, a, b, num / denom, plane_val);
                    enb_vmd_clip_reenter(rig, render_ctx, b, c, &clipped, edge_deltas, mode);
                    enb_vmd_clip_reenter(rig, render_ctx, a, &clipped, c, edge_deltas, mode);
                    return;
                }
            }
        }
    }
}

static void *enb_vmd_destroy_with_vtable(void *self_raw, s16 delete_flag, const void *vt_a, const void *vt_b, const void *vt_c) {
    if (self_raw == NULL) {
        return NULL;
    }
    if (vt_a != NULL) {
        *(const void **)self_raw = vt_a;
    }
    if (vt_b != NULL) {
        *(const void **)self_raw = vt_b;
    }
    if (vt_c != NULL) {
        *(const void **)self_raw = vt_c;
    }
    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(self_raw);
    }
    return self_raw;
}

/* 0x0023F540 */
void EnbVmdScissorRig_EvalFogAlpha(void *rig_raw, const EnbRenderContext *render_ctx, void *vert_raw, u8 enable_fade) {
    EnbVmdScissorRig *rig = rig_raw;
    EnbVmdScissorVert *vert = vert_raw;
    const void *fog_raw = render_ctx;
    const EnbVmdFogClipView *fog_view = fog_raw;
    f32 fade_factor = 0.0f;
    f32 proj_scale = 0.0f;
    f32 out_alpha;

    (void)rig;
    if (enable_fade != 0U) {
        f32 fade_span = enb_vmd_absf(fog_view->fade_max - fog_view->fade_min);
        if (fade_span > 0.001f) {
            fade_factor = (vert->normal.y - fog_view->fade_min) / (fog_view->fade_max - fog_view->fade_min);
        }
    }
    if (fade_factor < 0.0f) {
        fade_factor = 0.0f;
    }

    if (enable_fade != 0U) {
        f32 fog_span = enb_vmd_absf(fog_view->fog_far - fog_view->fog_near);
        if (fog_span > 0.001f) {
            f32 cam_scale = EnbRender_CalcFogProjScale(render_ctx);
            proj_scale = ((vert->pos_local.z - cam_scale) - fog_view->fog_near) / (fog_view->fog_far - fog_view->fog_near);
        }
    }

    out_alpha = 255.0f * (1.0f - (fade_factor * proj_scale));
    vert->fog_alpha = enb_vmd_clampf(out_alpha, 0.0f, 255.0f);
}

/* 0x0023F6F0 */
void EnbVmdScissorRig_ClipTriPosY(void *rig_raw, EnbRenderContext *render_ctx, void *v0_raw, void *v1_raw, void *v2_raw, EnbVec4f *edge_deltas) {
    EnbVmdScissorRig *rig = rig_raw;
    EnbVmdScissorVert *v0 = v0_raw;
    EnbVmdScissorVert *v1 = v1_raw;
    EnbVmdScissorVert *v2 = v2_raw;
    enb_vmd_clip_tri_against_plane(rig, render_ctx, v0, v1, v2, edge_deltas, ENB_VMD_CLIP_POS_Y);
}

/* 0x0023F980 */
void EnbVmdScissorRig_ClipTriNegY(void *rig_raw, EnbRenderContext *render_ctx, void *v0_raw, void *v1_raw, void *v2_raw, EnbVec4f *edge_deltas) {
    EnbVmdScissorRig *rig = rig_raw;
    EnbVmdScissorVert *v0 = v0_raw;
    EnbVmdScissorVert *v1 = v1_raw;
    EnbVmdScissorVert *v2 = v2_raw;
    enb_vmd_clip_tri_against_plane(rig, render_ctx, v0, v1, v2, edge_deltas, ENB_VMD_CLIP_NEG_Y);
}

/* 0x0023FC00 */
void EnbVmdScissorRig_ClipTriPosX(void *rig_raw, EnbRenderContext *render_ctx, void *v0_raw, void *v1_raw, void *v2_raw, EnbVec4f *edge_deltas) {
    EnbVmdScissorRig *rig = rig_raw;
    EnbVmdScissorVert *v0 = v0_raw;
    EnbVmdScissorVert *v1 = v1_raw;
    EnbVmdScissorVert *v2 = v2_raw;
    enb_vmd_clip_tri_against_plane(rig, render_ctx, v0, v1, v2, edge_deltas, ENB_VMD_CLIP_POS_X);
}

/* 0x0023FE80 */
void EnbVmdScissorRig_ClipTriNegX(void *rig_raw, EnbRenderContext *render_ctx, void *v0_raw, void *v1_raw, void *v2_raw, EnbVec4f *edge_deltas) {
    EnbVmdScissorRig *rig = rig_raw;
    EnbVmdScissorVert *v0 = v0_raw;
    EnbVmdScissorVert *v1 = v1_raw;
    EnbVmdScissorVert *v2 = v2_raw;
    enb_vmd_clip_tri_against_plane(rig, render_ctx, v0, v1, v2, edge_deltas, ENB_VMD_CLIP_NEG_X);
}

/* 0x00240100 */
void EnbVmdScissorRig_ClipTriNearZ(void *rig_raw, EnbRenderContext *render_ctx, void *v0_raw, void *v1_raw, void *v2_raw, EnbVec4f *edge_deltas) {
    EnbVmdScissorRig *rig = rig_raw;
    EnbVmdScissorVert *v0 = v0_raw;
    EnbVmdScissorVert *v1 = v1_raw;
    EnbVmdScissorVert *v2 = v2_raw;
    enb_vmd_clip_tri_against_plane(rig, render_ctx, v0, v1, v2, edge_deltas, ENB_VMD_CLIP_NEAR_Z);
}

/* 0x00240370 */
void EnbVmdScissorRig_ClipEdgeY(void *rig_raw, void *out_vert_raw, const void *v0_raw, const void *v1_raw, const EnbVec4f *delta, f32 plane_y, f32 t_ndc) {
    EnbVmdScissorRig *rig = rig_raw;
    EnbVmdScissorVert *out_vert = out_vert_raw;
    const EnbVmdScissorVert *v0 = v0_raw;
    const EnbVmdScissorVert *v1 = v1_raw;
    enb_vmd_clip_edge_axis(rig, out_vert, v0, v1, delta, plane_y, t_ndc, 0);
}

/* 0x002403E0 */
void EnbVmdScissorRig_InterpVertexY(void *rig_raw, void *out_vert_raw, const void *v0_raw, const void *v1_raw, f32 plane_y, f32 t_ndc, f32 cross_denom, f32 dx_world, f32 dy_world, f32 dz_world) {
    EnbVmdScissorRig *rig = rig_raw;
    EnbVmdScissorVert *out_vert = out_vert_raw;
    const EnbVmdScissorVert *v0 = v0_raw;
    const EnbVmdScissorVert *v1 = v1_raw;
    (void)plane_y;
    enb_vmd_interp_vert_xy(rig, out_vert, v0, v1, t_ndc, cross_denom, dx_world, dy_world, dz_world, 0);
}

/* 0x00240730 */
void EnbVmdScissorRig_ClipEdgeX(void *rig_raw, void *out_vert_raw, const void *v0_raw, const void *v1_raw, const EnbVec4f *delta, f32 plane_x, f32 t_ndc) {
    EnbVmdScissorRig *rig = rig_raw;
    EnbVmdScissorVert *out_vert = out_vert_raw;
    const EnbVmdScissorVert *v0 = v0_raw;
    const EnbVmdScissorVert *v1 = v1_raw;
    enb_vmd_clip_edge_axis(rig, out_vert, v0, v1, delta, plane_x, t_ndc, 1);
}

/* 0x002407A0 */
void EnbVmdScissorRig_InterpVertexX(void *rig_raw, void *out_vert_raw, const void *v0_raw, const void *v1_raw, f32 plane_x, f32 t_ndc, f32 cross_denom, f32 dx_world, f32 dy_world, f32 dz_world) {
    EnbVmdScissorRig *rig = rig_raw;
    EnbVmdScissorVert *out_vert = out_vert_raw;
    const EnbVmdScissorVert *v0 = v0_raw;
    const EnbVmdScissorVert *v1 = v1_raw;
    (void)plane_x;
    enb_vmd_interp_vert_xy(rig, out_vert, v0, v1, t_ndc, cross_denom, dx_world, dy_world, dz_world, 1);
}

/* 0x00240AF0 */
void EnbVmdScissorRig_ClipEdgeNearZ(void *rig_raw, void *out_vert_raw, const void *v0_raw, const void *v1_raw, f32 t_ndc, f32 plane_z) {
    EnbVmdScissorRig *rig = rig_raw;
    EnbVmdScissorVert *out_vert = out_vert_raw;
    const EnbVmdScissorVert *v0 = v0_raw;
    const EnbVmdScissorVert *v1 = v1_raw;
    EnbVec4f cam_pos;
    EnbVec4f clip_pos;
    f32 inv_z;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 len_edge;
    f32 odx;
    f32 ody;
    f32 odz;
    f32 len_out;
    f32 t_arc;

    cam_pos.x = v0->pos_local.x + t_ndc * (v1->pos_local.x - v0->pos_local.x);
    cam_pos.y = v0->pos_local.y + t_ndc * (v1->pos_local.y - v0->pos_local.y);
    cam_pos.z = plane_z;
    cam_pos.w = 1.0f;

    enb_vmd_mul_mat_vec4(&clip_pos, &sEnbVmd_Vu0Regs.vf[5], &cam_pos);
    inv_z = (clip_pos.w != 0.0f) ? (1.0f / clip_pos.w) : 0.0f;
    cam_pos.w = inv_z;
    clip_pos.x *= inv_z;
    clip_pos.y *= inv_z;

    out_vert->pos_local = cam_pos;
    out_vert->ndc = clip_pos;
    out_vert->stq.x = v0->stq.x + t_ndc * (v1->stq.x - v0->stq.x);
    out_vert->stq.y = v0->stq.y + t_ndc * (v1->stq.y - v0->stq.y);
    out_vert->stq.z = 1.0f;
    enb_vmd_lerp_vec4(&out_vert->color, &v0->color, &v1->color, t_ndc);
    out_vert->fog_alpha = v0->fog_alpha + t_ndc * (v1->fog_alpha - v0->fog_alpha);

    dx = v1->pos_local.x - v0->pos_local.x;
    dy = v1->pos_local.y - v0->pos_local.y;
    dz = v1->pos_local.z - v0->pos_local.z;
    odx = out_vert->pos_local.x - v0->pos_local.x;
    ody = out_vert->pos_local.y - v0->pos_local.y;
    odz = out_vert->pos_local.z - v0->pos_local.z;

    len_edge = sqrtf(dx * dx + dy * dy + dz * dz);
    len_out = sqrtf(odx * odx + ody * ody + odz * odz);
    t_arc = (len_edge <= 0.0f) ? 1.0f : (len_out / len_edge);
    if (t_arc > 1.0f) {
        t_arc = 1.0f;
    }

    if (rig->clip_normal_flag != 0U) {
        out_vert->normal.x = v0->normal.x + t_arc * (v1->normal.x - v0->normal.x);
        out_vert->normal.y = v0->normal.y + t_arc * (v1->normal.y - v0->normal.y);
        out_vert->normal.z = v0->normal.z + t_arc * (v1->normal.z - v0->normal.z);
        out_vert->tangent_or_uv.x = v0->tangent_or_uv.x + t_arc * (v1->tangent_or_uv.x - v0->tangent_or_uv.x);
        out_vert->tangent_or_uv.y = v0->tangent_or_uv.y + t_arc * (v1->tangent_or_uv.y - v0->tangent_or_uv.y);
        out_vert->tangent_or_uv.z = v0->tangent_or_uv.z + t_arc * (v1->tangent_or_uv.z - v0->tangent_or_uv.z);
        enb_vmd_lerp_vec4(&out_vert->extra_vec, &v0->extra_vec, &v1->extra_vec, t_ndc);
    }

    out_vert->lightmap_u = v0->lightmap_u + t_ndc * (v1->lightmap_u - v0->lightmap_u);
}

/* 0x00240DC0 */
s32 EnbVmdScissorRig_TransformAndClassifyVert(void *rig_raw, void *vert_raw) {
    EnbVmdScissorRig *rig = rig_raw;
    EnbVmdScissorVert *vert = vert_raw;
    EnbVec4f pos_cam;
    EnbVec4f pos_clip;
    EnbVec4f nrm_cam;
    EnbVec4f in_pos = sEnbVmd_Vu0Regs.vf[25];
    EnbVec4f in_nrm = sEnbVmd_Vu0Regs.vf[26];
    f32 inv_w;

    in_pos.w = 1.0f;
    enb_vmd_mul_mat_vec4(&pos_clip, &sEnbVmd_Vu0Regs.vf[9], &in_pos);
    enb_vmd_mul_mat_vec4(&pos_cam, &sEnbVmd_Vu0Regs.vf[1], &in_pos);

    nrm_cam.x = sEnbVmd_Vu0Regs.vf[9].x * in_nrm.x + sEnbVmd_Vu0Regs.vf[10].x * in_nrm.y + sEnbVmd_Vu0Regs.vf[11].x * in_nrm.z;
    nrm_cam.y = sEnbVmd_Vu0Regs.vf[9].y * in_nrm.x + sEnbVmd_Vu0Regs.vf[10].y * in_nrm.y + sEnbVmd_Vu0Regs.vf[11].y * in_nrm.z;
    nrm_cam.z = sEnbVmd_Vu0Regs.vf[9].z * in_nrm.x + sEnbVmd_Vu0Regs.vf[10].z * in_nrm.y + sEnbVmd_Vu0Regs.vf[11].z * in_nrm.z;
    nrm_cam.w = in_nrm.w;

    vert->normal = in_pos;
    vert->pos_local = pos_clip;
    vert->ndc = pos_cam;
    vert->stq.x = 0.0f;
    vert->stq.y = 0.0f;
    vert->stq.z = 0.0f;
    vert->stq.w = 1.0f;
    vert->screen_pos = nrm_cam;
    vert->flags_9c = 0;

    if (vert->ndc.w < rig->near_z) {
        rig->clip_mask_all |= 1;
        rig->clip_mask_near |= 1;
    }

    inv_w = vert->ndc.w;
    if (vert->ndc.x < -inv_w) {
        if (vert->ndc.x < inv_w * rig->guard_min_x) {
            rig->clip_mask_all |= 1;
        }
        rig->clip_mask_neg_x |= 1;
    } else if (vert->ndc.x > inv_w) {
        if (vert->ndc.x > inv_w * rig->guard_max_x) {
            rig->clip_mask_all |= 1;
        }
        rig->clip_mask_pos_x |= 1;
    }

    if (vert->ndc.y < -inv_w) {
        if (vert->ndc.y < inv_w * rig->guard_min_y) {
            rig->clip_mask_all |= 1;
        }
        rig->clip_mask_neg_y |= 1;
    } else if (vert->ndc.y > inv_w) {
        if (vert->ndc.y > inv_w * rig->guard_max_y) {
            rig->clip_mask_all |= 1;
        }
        rig->clip_mask_pos_y |= 1;
    }

    if (vert->tail_80.cull_flags != NULL && (vert->tail_80.cull_flags[7] >> 7) != 0U) {
        return 1;
    }

    if ((rig->clip_mask_near == 7) ||
        (rig->clip_mask_neg_x == 7) ||
        (rig->clip_mask_pos_x == 7) ||
        (rig->clip_mask_neg_y == 7) ||
        (rig->clip_mask_pos_y == 7)) {
        return 1;
    }

    return 0;
}

static void enb_vmd_push_dma_qword_pair(EnbGifStreamCursor *cursor, u64 lo, u64 hi) {
    EnbVmdDmaPair *pair = (EnbVmdDmaPair *)cursor->write_ptr;

    pair->lo = lo;
    pair->hi = hi;
    cursor->write_ptr += 2;
}

static void enb_vmd_push_gs_quad_word(EnbGifStreamCursor *cursor, u64 word) {
    *cursor->write_ptr = word;
    cursor->write_ptr += 1;
}

static u64 enb_vmd_make_dma_tag(u32 id_bits, u32 qwc, u32 addr, u32 vif0, u32 vif1) {
    (void)vif0;
    (void)vif1;
    return ((u64)addr << 32) | (u64)id_bits | (u64)(qwc & 0xFFFFU);
}

static void enb_vmd_emit_dma_cnt_direct(EnbGifStreamCursor *cursor, u32 qwc, u32 vif_direct_imm) {
    u64 lo = (u64)0x10000000U | (u64)(qwc & 0xFFFFU);
    u64 hi = ((u64)(0x50000000U | (vif_direct_imm & 0xFFFFU)) << 32);

    enb_vmd_push_dma_qword_pair(cursor, lo, hi);
}

/* 0x00240FF0 */
void EnbVmdScissorRig_BeginScissor(void *rig_raw, s32 unused_mode, EnbGifStreamCursor *cursor) {
    EnbVmdScissorRig *rig = rig_raw;
    u32 ref_qwc = rig->gs_ref_qwc_194;
    u32 ref_addr = rig->gs_ref_addr_190;
    u64 ref_lo = ((u64)ref_addr << 32) | (u64)0x30000000U | (u64)(ref_qwc & 0xFFFFU);
    u64 ref_hi = ((u64)(0x50000000U | (ref_qwc & 0xFFFFU)) << 32);
    u64 gif_ad_lo = ((u64)0x10000000U << 32) | (u64)0x8001U;
    u64 gif_ad_hi = 0x0EU;
    u32 ret_addr;

    (void)unused_mode;
    enb_vmd_push_dma_qword_pair(cursor, ref_lo, ref_hi);
    enb_vmd_emit_dma_cnt_direct(cursor, 2U, 2U);
    enb_vmd_push_dma_qword_pair(cursor, gif_ad_lo, gif_ad_hi);
    enb_vmd_push_gs_quad_word(cursor, (u64)rig->gs_alpha_lo_19c);
    enb_vmd_push_gs_quad_word(cursor, 0ULL);

    ret_addr = (u32)((uptr)rig->saved_dma_ptr_198 + 0x10U);
    enb_vmd_push_dma_qword_pair(cursor, enb_vmd_make_dma_tag(0x20000000U, 0U, ret_addr, 0U, 0U), 0ULL);
}

/* 0x00241100 */
void EnbVmdScissorRig_EmitClippedTri(void *rig_raw, EnbRenderContext *render_ctx, void *v0_raw, void *v1_raw, void *v2_raw) {
    EnbVmdScissorRig *rig = rig_raw;
    EnbVmdScissorVert *v0 = v0_raw;
    EnbVmdScissorVert *v1 = v1_raw;
    EnbVmdScissorVert *v2 = v2_raw;
    EnbGifStreamCursor *cursor = render_ctx->gif_cursor;
    EnbVmdScissorVert *verts[3];
    EnbVec4f scr = sEnbVmd_Vu0Regs.vf[29];
    s32 i;

    verts[0] = v0;
    verts[1] = v1;
    verts[2] = v2;
    rig->tri_vert_count_1a0 += 3;

    for (i = 2; i >= 0; i--) {
        EnbVmdScissorVert *v = verts[i];
        f32 fog_f = enb_vmd_clampf(v->fog_alpha, 0.0f, 255.0f);
        u32 fog_u = (u32)fog_f;
        EnbVec4f *out_q = (EnbVec4f *)cursor->write_ptr;
        f32 q = v->ndc.w;

        v->fog_fixed_1c = (s32)(fog_u << 4);

        out_q[0].x = v->stq.x * q;
        out_q[0].y = v->stq.y * q;
        out_q[0].z = v->stq.z * q;
        out_q[0].w = v->stq.w;

        {
            s32 *rgba_out = (s32 *)&out_q[1];
            rgba_out[0] = (s32)v->color.x;
            rgba_out[1] = (s32)v->color.y;
            rgba_out[2] = (s32)v->color.z;
            rgba_out[3] = v->fog_fixed_1c;
        }

        {
            s32 *xyz_out = (s32 *)&out_q[2];
            f32 sx = (scr.x + v->ndc.x * scr.z) * 16.0f;
            f32 sy = (scr.y + v->ndc.y * scr.w) * 16.0f;
            f32 sz = v->ndc.z * q * 16.0f;
            xyz_out[0] = (s32)sx;
            xyz_out[1] = (s32)sy;
            xyz_out[2] = (s32)sz;
            xyz_out[3] = *(const s32 *)&v->ndc.w;
        }

        cursor->write_ptr += 6;
    }
}

/* 0x00241260 */
void EnbVmdScissorRig_EndScissor(void *rig_raw, EnbGifStreamCursor *cursor) {
    EnbVmdScissorRig *rig = rig_raw;
    u64 *saved_start = cursor->write_ptr;
    u64 *end_ptr;

    if (rig->draw_mode_1a4 == 3) {
        enb_vmd_push_dma_qword_pair(cursor, 0x60000000ULL, 0ULL);
        enb_vmd_push_dma_qword_pair(cursor, 0x60000000ULL, 0ULL);
        enb_vmd_push_dma_qword_pair(cursor, 0x60000000ULL, 0ULL);
    } else if (rig->draw_mode_1a4 == 1) {
        enb_vmd_push_dma_qword_pair(cursor, 0x60000000ULL, 0ULL);
    } else {
        u8 *assert_gate = (u8 *)kEnbRoData_Table_1113;
        if (assert_gate[0] != 0U) {
            s32 ret = EnbDebug_AssertPrompt(kEnbStr_EN3_VmdScissor_cpp, 295, kEnbStr_CVmdScissor_EndScissor);
            assert_gate[0] = (u8)((((u32)ret & 0xFFU) == 1U) ? 1U : 0U);
        }
        cursor->write_ptr = saved_start;
        return;
    }

    end_ptr = cursor->write_ptr;
    cursor->write_ptr = rig->saved_dma_ptr_198;
    enb_vmd_push_dma_qword_pair(
        cursor,
        ((u64)(u32)(uptr)end_ptr << 32) | 0x20000000ULL,
        0ULL
    );

    if (rig->draw_mode_1a4 == 3) {
        u64 gif_lo = ((u64)0x9000U << 48) | (u64)0x8000U;
        u64 gif_hi = 0x0412FFFFFFFFFFFFULL;
        u32 cnt = (u32)(rig->tri_vert_count_1a0 + 1);
        u32 qwc = (u32)(rig->prim_reg_count_1f4 * (s32)cnt + 1);
        s32 pass;

        rig->tri_vert_count_1a0 = (s32)cnt;
        for (pass = 0; pass < 3; pass++) {
            enb_vmd_emit_dma_cnt_direct(cursor, qwc, qwc);
            enb_vmd_push_dma_qword_pair(cursor, (u64)cnt | gif_lo, gif_hi);
        }
    } else {
        u32 vert_cnt = (u32)rig->tri_vert_count_1a0;
        u32 qwc = vert_cnt * 3U + 1U;
        u64 gif_lo = (u64)vert_cnt | (u64)0x8001U;
        u64 gif_hi = 0x0412ULL;

        enb_vmd_emit_dma_cnt_direct(cursor, qwc, qwc);
        enb_vmd_push_dma_qword_pair(cursor, gif_lo, gif_hi);
    }

    cursor->write_ptr = saved_start;
}

/* 0x00241610 */
void EnbVmdScissorRig_ConcatClipMatrix(void *rig_raw, const EnbMat44 *proj_view_mat, const EnbMat44 *model_mat) {
    EnbVmdScissorRig *rig = rig_raw;
    EnbVec4f tmp[4];

    memcpy(&sEnbVmd_Vu0Regs.vf[1], proj_view_mat, sizeof(EnbMat44));
    memcpy(&sEnbVmd_Vu0Regs.vf[5], &rig->clip_mat_1b0, sizeof(EnbMat44));
    memcpy(&sEnbVmd_Vu0Regs.vf[21], model_mat, sizeof(EnbMat44));

    enb_vmd_mul_mat_mat(&sEnbVmd_Vu0Regs.vf[9], &sEnbVmd_Vu0Regs.vf[1], &sEnbVmd_Vu0Regs.vf[21]);
    enb_vmd_mul_mat_mat(tmp, &sEnbVmd_Vu0Regs.vf[5], &sEnbVmd_Vu0Regs.vf[9]);
    memcpy(&sEnbVmd_Vu0Regs.vf[1], tmp, sizeof(tmp));
}

/* 0x002416D0 */
void EnbVmd_FlushDebugLightRig(void *light_rig, EnbRenderContext *render_ctx, EnbVmdData *vmd_data) {
    EnbVmdScissorRig *rig = light_rig;
    const EnbRenderContextClipView *clip_view = (const void *)render_ctx;
    const EnbScreenTexDesc *tex_desc = (const void *)render_ctx->clamp_ptr;
    const EnbVmdEnvProjRoot *env_root = (const void *)gEnbScene_DefaultEnvRootPtr;
    const EnbVmdHeader *hdr = vmd_data->header;
    f32 width_half = 0.5f * (f32)(tex_desc->viewport_rect.x1 - tex_desc->viewport_rect.x0);
    f32 height_half = 0.5f * (f32)(tex_desc->viewport_rect.y1 - tex_desc->viewport_rect.y0);
    f32 model_bound;
    f32 inv_127;
    s32 light_count;
    EnbVec4f amb_accum;

    if (gEnbBss_Buffer_701 == 0) {
        const void *label_raw = kEnbRoData_Table_2595;
        const char *label = label_raw;
        void *mem_scope = NULL;

        EnbMemTracker_TagPtr(&mem_scope, label);
        (void)EnbTweakerFolder_Create(gEnbMenu_VmdDebugRootPtr, label);
        gEnbBss_Buffer_701 = 1;
        EnbMemTracker_DetachScope(&mem_scope, -1);
    }

    rig->guard_min_x = -2047.0f / width_half;
    rig->guard_max_x = 2047.0f / width_half;
    rig->guard_min_y = -2047.0f / height_half;
    rig->guard_max_y = 2047.0f / height_half;

    rig->near_z = env_root->sub_04->params_04->near_plane_04;
    sceVu0CopyMatrix((void *)&rig->clip_mat_1b0, (void *)&clip_view->screen_clip_mat);

    rig->clip_mat_1b0.m[0][0] /= width_half;
    rig->clip_mat_1b0.m[1][1] /= height_half;
    rig->clip_mat_1b0.m[2][0] = 0.0f;
    rig->clip_mat_1b0.m[2][1] = 0.0f;

    memcpy(&model_bound, hdr->reserved_20, sizeof(model_bound));
    {
        f32 tex_q = (model_bound != 0.0f) ? (2047.0f / model_bound) : 0.0f;
        u32 bits_127 = 0x3C010204U;
        memcpy(&inv_127, &bits_127, sizeof(inv_127));
        sEnbVmd_Vu0Regs.vf[30].x = tex_q;
        sEnbVmd_Vu0Regs.vf[30].y = tex_q;
        sEnbVmd_Vu0Regs.vf[30].z = tex_q;
        sEnbVmd_Vu0Regs.vf[30].w = tex_q;
        sEnbVmd_Vu0Regs.vf[31].x = inv_127;
        sEnbVmd_Vu0Regs.vf[31].y = inv_127;
        sEnbVmd_Vu0Regs.vf[31].z = inv_127;
        sEnbVmd_Vu0Regs.vf[31].w = inv_127;
    }

    sEnbVmd_Vu0Regs.vf[29].x = clip_view->screen_clip_mat.m[2][0];
    sEnbVmd_Vu0Regs.vf[29].y = clip_view->screen_clip_mat.m[2][1];
    sEnbVmd_Vu0Regs.vf[29].z = width_half;
    sEnbVmd_Vu0Regs.vf[29].w = height_half;

    amb_accum = render_ctx->ambient_vec;
    light_count = (s32)(s16)(hdr->mesh_count & 0xFFFF);
    if (light_count > 0) {
        const EnbVmdSceneLightList *light_list = render_ctx->light_array;
        s32 i;

        for (i = 0; i < light_count; i++) {
            f32 scale = light_list->items[i].intensity_44;
            amb_accum.x -= render_ctx->ambient_vec.x * scale;
            amb_accum.y -= render_ctx->ambient_vec.y * scale;
            amb_accum.z -= render_ctx->ambient_vec.z * scale;
            if (amb_accum.x < 0.0f) {
                amb_accum.x = 0.0f;
            }
            if (amb_accum.y < 0.0f) {
                amb_accum.y = 0.0f;
            }
            if (amb_accum.z < 0.0f) {
                amb_accum.z = 0.0f;
            }
        }
    }

    sEnbVmd_Vu0Regs.vf[13] = amb_accum;
}

/* 0x00241A70 */
void *EnbVmdScissorRig_Destroy(void *self_raw, s16 delete_flag) {
    return enb_vmd_destroy_with_vtable(self_raw, delete_flag, gEnbData_Table_534, NULL, NULL);
}

/* 0x00241AC0 */
void *EnbVmdPolySplitSubA_Destroy(void *self_raw, s16 delete_flag) {
    return enb_vmd_destroy_with_vtable(self_raw, delete_flag, gEnbData_Table_530, gEnbData_Table_533, gEnbData_Table_534);
}

/* 0x00241B30 */
void *EnbVmdPolySplitSubB_Destroy(void *self_raw, s16 delete_flag) {
    return enb_vmd_destroy_with_vtable(self_raw, delete_flag, gEnbData_Table_531, gEnbData_Table_533, gEnbData_Table_534);
}

/* 0x00241BA0 */
void *EnbVmdPolySplitSubC_Destroy(void *self_raw, s16 delete_flag) {
    return enb_vmd_destroy_with_vtable(self_raw, delete_flag, gEnbData_Table_532, gEnbData_Table_533, gEnbData_Table_534);
}

/* 0x00241C10 */
void *EnbVmdPolySplitNode_Destroy(void *self_raw, s16 delete_flag) {
    return enb_vmd_destroy_with_vtable(self_raw, delete_flag, gEnbData_Table_533, gEnbData_Table_534, NULL);
}

