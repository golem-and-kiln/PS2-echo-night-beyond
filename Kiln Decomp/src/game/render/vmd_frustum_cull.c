#include <string.h>
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "game_protos.h"
#include "render/vmd_frustum_cull.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#include "sdk/ee_sdk.h"
#pragma clang diagnostic pop

static EnbMat44 sEnbVmd_ClipMat;
static EnbMat44 sEnbVmd_ViewMat;
static f32 sEnbVmd_PrimInvScale = 1.0f;

static void enb_vmd_mat4_mul(EnbMat44 *out, const EnbMat44 *a, const EnbMat44 *b) {
    s32 col;
    s32 row;

    for (col = 0; col < 4; col++) {
        for (row = 0; row < 4; row++) {
            out->m[col][row] =
                (a->m[0][row] * b->m[col][0]) +
                (a->m[1][row] * b->m[col][1]) +
                (a->m[2][row] * b->m[col][2]) +
                (a->m[3][row] * b->m[col][3]);
        }
    }
}

static EnbVec4f enb_vmd_transform_point(const EnbMat44 *mat, f32 sx, f32 sy, f32 sz) {
    EnbVec4f v;

    v.x = (mat->m[0][0] * sx) + (mat->m[1][0] * sy) + (mat->m[2][0] * sz) + mat->m[3][0];
    v.y = (mat->m[0][1] * sx) + (mat->m[1][1] * sy) + (mat->m[2][1] * sz) + mat->m[3][1];
    v.z = (mat->m[0][2] * sx) + (mat->m[1][2] * sy) + (mat->m[2][2] * sz) + mat->m[3][2];
    v.w = (mat->m[0][3] * sx) + (mat->m[1][3] * sy) + (mat->m[2][3] * sz) + mat->m[3][3];
    return v;
}

static s32 enb_vmd_collect_corners(const EnbVmdPrimBox *box, const EnbMat44 *mat, EnbVec4f *out_pts) {
    s32 nx = (box->min_xyz[0] == box->max_xyz[0]) ? 1 : 2;
    s32 ny = (box->min_xyz[1] == box->max_xyz[1]) ? 1 : 2;
    s32 nz = (box->min_xyz[2] == box->max_xyz[2]) ? 1 : 2;
    s32 count = 0;
    s32 ix;
    s32 iy;
    s32 iz;

    for (ix = 0; ix < nx; ix++) {
        f32 px = (f32)((ix == 0) ? box->min_xyz[0] : box->max_xyz[0]) * sEnbVmd_PrimInvScale;
        for (iy = 0; iy < ny; iy++) {
            f32 py = (f32)((iy == 0) ? box->min_xyz[1] : box->max_xyz[1]) * sEnbVmd_PrimInvScale;
            for (iz = 0; iz < nz; iz++) {
                f32 pz = (f32)((iz == 0) ? box->min_xyz[2] : box->max_xyz[2]) * sEnbVmd_PrimInvScale;
                out_pts[count] = enb_vmd_transform_point(mat, px, py, pz);
                count++;
            }
        }
    }
    return count;
}

static s32 enb_vmd_point_outside_frustum(const EnbVec4f *p, f32 near_z) {
    if (p->w < near_z) {
        return 1;
    }
    if (p->x < -p->w || p->x > p->w || p->y < -p->w || p->y > p->w) {
        return 1;
    }
    return 0;
}

static s32 enb_vmd_point_outside_guard(const EnbVec4f *p, f32 near_z) {
    if (p->w < near_z) {
        return 1;
    }
    if (p->x < (p->w * gEnbBss_Buffer_63) || p->x > (p->w * gEnbBss_Buffer_64) ||
        p->y < (p->w * gEnbBss_Buffer_65) || p->y > (p->w * gEnbBss_Buffer_66)) {
        return 1;
    }
    return 0;
}

static s32 enb_vmd_all_outside_frustum_planes(const EnbVec4f *pts, s32 count, f32 min_w) {
    s32 i;
    s32 out_w = 1;
    s32 out_lx = 1;
    s32 out_rx = 1;
    s32 out_by = 1;
    s32 out_ty = 1;

    for (i = 0; i < count; i++) {
        if (pts[i].w >= min_w) {
            out_w = 0;
        }
        if (pts[i].x >= -pts[i].w) {
            out_lx = 0;
        }
        if (pts[i].x <= pts[i].w) {
            out_rx = 0;
        }
        if (pts[i].y >= -pts[i].w) {
            out_by = 0;
        }
        if (pts[i].y <= pts[i].w) {
            out_ty = 0;
        }
    }
    return (out_w || out_lx || out_rx || out_by || out_ty) ? 1 : 0;
}

f32 EnbVmdPrim_ProjectDepth(const void *prim_header) {
    const EnbVmdPrimBox *box = prim_header;
    EnbVec4f pt = enb_vmd_transform_point(&sEnbVmd_ClipMat,
                                          (f32)box->origin_xyz[0] * sEnbVmd_PrimInvScale,
                                          (f32)box->origin_xyz[1] * sEnbVmd_PrimInvScale,
                                          (f32)box->origin_xyz[2] * sEnbVmd_PrimInvScale);

    return pt.w;
}

s32 EnbVmdPrim_TestClipBox(const void *bounds_raw, u8 *out_clip_flag, u8 *out_guard_flag) {
    const EnbVmdPrimBox *box = bounds_raw;
    EnbVec4f pts[8];
    s32 count = enb_vmd_collect_corners(box, &sEnbVmd_ClipMat, pts);
    u8 clip_any = 0U;
    u8 guard_any = 0U;
    s32 i;

    for (i = 0; i < count; i++) {
        if (enb_vmd_point_outside_frustum(&pts[i], gEnbBss_Buffer_67) != 0) {
            clip_any = 1U;
        }
        if (enb_vmd_point_outside_guard(&pts[i], gEnbBss_Buffer_67) != 0) {
            guard_any = 1U;
        }
    }
    *out_clip_flag = clip_any;
    *out_guard_flag = guard_any;
    return enb_vmd_all_outside_frustum_planes(pts, count, gEnbBss_Buffer_67);
}

u8 EnbVmdPrim_TestClipSphere(const void *bounds, const void *clip_bounds) {
    const EnbVmdPrimBox *box = bounds;
    EnbVec4f pts[8];
    s32 count = enb_vmd_collect_corners(box, &sEnbVmd_ClipMat, pts);
    u8 guard_any = 0U;
    EnbMutBytePtrView out_view;
    s32 i;

    for (i = 0; i < count; i++) {
        if (enb_vmd_point_outside_guard(&pts[i], gEnbBss_Buffer_67) != 0) {
            guard_any = 1U;
        }
    }
    out_view.ro_ptr = clip_bounds;
    if (out_view.rw_u8 != NULL) {
        *out_view.rw_u8 = guard_any;
    }
    return (u8)enb_vmd_all_outside_frustum_planes(pts, count, gEnbBss_Buffer_67);
}

u8 EnbVmdPrim_TestGuardClip(const void *bounds_raw) {
    const EnbVmdPrimBox *box = bounds_raw;
    s32 nx = (box->min_xyz[0] == box->max_xyz[0]) ? 1 : 2;
    s32 ny = (box->min_xyz[1] == box->max_xyz[1]) ? 1 : 2;
    s32 nz = (box->min_xyz[2] == box->max_xyz[2]) ? 1 : 2;
    s32 ix;
    s32 iy;
    s32 iz;

    for (ix = 0; ix < nx; ix++) {
        f32 px = (f32)((ix == 0) ? box->min_xyz[0] : box->max_xyz[0]) * sEnbVmd_PrimInvScale;
        for (iy = 0; iy < ny; iy++) {
            f32 py = (f32)((iy == 0) ? box->min_xyz[1] : box->max_xyz[1]) * sEnbVmd_PrimInvScale;
            for (iz = 0; iz < nz; iz++) {
                f32 pz = (f32)((iz == 0) ? box->min_xyz[2] : box->max_xyz[2]) * sEnbVmd_PrimInvScale;
                EnbVec4f pt = enb_vmd_transform_point(&sEnbVmd_ClipMat, px, py, pz);

                if (enb_vmd_point_outside_guard(&pt, gEnbBss_Buffer_67) != 0) {
                    return 1U;
                }
            }
        }
    }
    return 0U;
}

u8 EnbVmdPrim_TestBoxFrustumFlags(const void *bounds_raw, u8 *out_clip_flag) {
    const EnbVmdPrimBox *box = bounds_raw;
    EnbVec4f pts[8];
    s32 count = enb_vmd_collect_corners(box, &sEnbVmd_ClipMat, pts);
    u8 clip_any = 0U;
    s32 i;

    for (i = 0; i < count; i++) {
        if (enb_vmd_point_outside_frustum(&pts[i], gEnbBss_Buffer_67) != 0) {
            clip_any = 1U;
        }
    }
    *out_clip_flag = clip_any;
    return (u8)enb_vmd_all_outside_frustum_planes(pts, count, gEnbBss_Buffer_67);
}

s32 EnbVmdPrim_TestSphereCull(const void *bounds, const void *cull_ctx, u8 *out_vis) {
    const EnbVmdPrimBox *box = bounds;
    EnbVec4f pts[8];
    s32 count = enb_vmd_collect_corners(box, &sEnbVmd_ViewMat, pts);
    f32 min_z = ENB_VMD_SPHERE_Z_INIT;
    EnbMutBytePtrView out_depth_view;
    s32 out_far = 1;
    s32 out_near = 1;
    s32 out_lx = 1;
    s32 out_rx = 1;
    s32 out_by = 1;
    s32 out_ty = 1;
    s32 i;

    for (i = 0; i < count; i++) {
        if (pts[i].z < min_z) {
            min_z = pts[i].z;
        }
    }
    if (min_z < 0.0f) {
        min_z = 0.0f;
    }

    out_depth_view.ro_ptr = cull_ctx;
    if (out_depth_view.rw_f32 != NULL) {
        *out_depth_view.rw_f32 = min_z;
    }

    for (i = 0; i < count; i++) {
        if (pts[i].z > gEnbBss_Buffer_73) {
            out_far = 0;
        }
        if (pts[i].z >= gEnbBss_Buffer_72) {
            out_near = 0;
        }
        if (pts[i].x >= -pts[i].z) {
            out_lx = 0;
        }
        if (pts[i].x <= pts[i].z) {
            out_rx = 0;
        }
        if (pts[i].y >= -pts[i].z) {
            out_by = 0;
        }
        if (pts[i].y <= pts[i].z) {
            out_ty = 0;
        }
    }

    if (out_far || out_near || out_lx || out_rx || out_by || out_ty) {
        return 1;
    }
    if (out_vis != NULL) {
        *out_vis = 0U;
    }
    return 0;
}

u8 EnbVmdPrim_TestShadowVolCull(const void *bounds) {
    const EnbVmdPrimBox *box = bounds;
    EnbVec4f pts[8];
    s32 count = enb_vmd_collect_corners(box, &sEnbVmd_ClipMat, pts);
    s32 out_far = 1;
    s32 out_zero = 1;
    s32 out_lx = 1;
    s32 out_rx = 1;
    s32 out_by = 1;
    s32 out_ty = 1;
    s32 i;

    for (i = 0; i < count; i++) {
        if (pts[i].w > gEnbBss_Buffer_73) {
            out_far = 0;
        }
        if (pts[i].w >= 0.0f) {
            out_zero = 0;
        }
        if (pts[i].x >= -pts[i].w) {
            out_lx = 0;
        }
        if (pts[i].x <= pts[i].w) {
            out_rx = 0;
        }
        if (pts[i].y >= -pts[i].w) {
            out_by = 0;
        }
        if (pts[i].y <= pts[i].w) {
            out_ty = 0;
        }
    }
    return (out_far || out_zero || out_lx || out_rx || out_by || out_ty) ? 1U : 0U;
}

u8 EnbVmdPrim_TestSplitCull(const void *prim_header) {
    const EnbVmdPrimBox *box = prim_header;
    EnbVec4f pts[8];
    s32 count = enb_vmd_collect_corners(box, &sEnbVmd_ClipMat, pts);

    return (u8)enb_vmd_all_outside_frustum_planes(pts, count, gEnbBss_Buffer_67);
}

void EnbRender_LoadClipMatrix(void *render_ctx_raw, const EnbMat44 *mat) {
    const EnbRenderContext *render_ctx = render_ctx_raw;
    const EnbRenderTarget *rt = render_ctx->render_target;
    EnbMat44 screen_mat;
    EnbMat44 local_clip;
    EnbMat44 view_mat;
    u8 cam_idx = 0U;
    const void *fog_raw;
    const EnbMat44 *cam_mat;

    memcpy(&screen_mat, gEnbBss_Buffer_68, sizeof(screen_mat));
    enb_vmd_mat4_mul(&local_clip, &render_ctx->proj_matrix, mat);
    enb_vmd_mat4_mul(&sEnbVmd_ClipMat, &screen_mat, &local_clip);

    if (rt->force_primary_only == 0U && rt->primary_active != 0U) {
        cam_idx = 1U;
    }
    fog_raw = &rt->passes[cam_idx].fog_span;
    cam_mat = fog_raw;
    enb_vmd_mat4_mul(&view_mat, cam_mat, mat);
    sEnbVmd_ViewMat = view_mat;
}

s32 EnbRender_TestBoundingBoxVis(EnbRenderContext *render_ctx, const void *bounds) {
    const void *ctx_raw = render_ctx;
    const EnbRenderContextClipView *ctx_view = ctx_raw;
    const EnbScreenTexDesc *tex = ctx_view->tex_top;
    const EnbRenderTarget *rt = ctx_view->target;
    f32 half_w = 0.5f * (f32)(tex->viewport_rect.x1 - tex->viewport_rect.x0);
    f32 half_h = 0.5f * (f32)(tex->viewport_rect.y1 - tex->viewport_rect.y0);
    u8 cam_idx = 0U;
    const EnbRenderPassEnv *pass;
    const void *pass_raw;
    const EnbVmdPassEnvFloatView *pass_floats;
    const void *env_raw = gEnbScene_DefaultEnvRootPtr->env_view;
    const EnbCoreEnvTintView *env_tint = env_raw;
    const EnbVmdBoundsHeaderRef *bnd_ref = bounds;
    EnbMat44 screen_mat;

    gEnbBss_Buffer_63 = ENB_VMD_GUARD_MIN_COORD / half_w;
    gEnbBss_Buffer_64 = ENB_VMD_GUARD_MAX_COORD / half_w;
    gEnbBss_Buffer_65 = ENB_VMD_GUARD_MIN_COORD / half_h;
    gEnbBss_Buffer_66 = ENB_VMD_GUARD_MAX_COORD / half_h;

    if (rt->force_primary_only == 0U && rt->primary_active != 0U) {
        cam_idx = 1U;
    }
    pass = &rt->passes[cam_idx];
    pass_raw = pass;
    pass_floats = pass_raw;
    gEnbBss_Buffer_73 = EnbGlobalEnv_GetViewParamB();
    gEnbBss_Buffer_72 = EnbGlobalEnv_GetViewParamA();
    gEnbBss_Buffer_74 = pass_floats->scale_180;
    gEnbBss_Buffer_67 = env_tint->near_clip_view->near_plane;

    sceVu0CopyMatrix(gEnbBss_Buffer_68, &ctx_view->screen_clip_mat);
    memcpy(&screen_mat, gEnbBss_Buffer_68, sizeof(screen_mat));
    screen_mat.m[0][0] /= half_w;
    screen_mat.m[1][1] /= half_h;
    screen_mat.m[2][0] = 0.0f;
    screen_mat.m[2][1] = 0.0f;
    memcpy(gEnbBss_Buffer_68, &screen_mat, sizeof(screen_mat));

    if (bnd_ref != NULL && bnd_ref->scale_hdr != NULL && bnd_ref->scale_hdr->prim_scale != 0.0f) {
        sEnbVmd_PrimInvScale = 1.0f / bnd_ref->scale_hdr->prim_scale;
    }
    return 0;
}
