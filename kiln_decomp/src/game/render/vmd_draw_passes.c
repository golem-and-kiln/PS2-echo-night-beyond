#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif
#include "game_protos.h"
#include "render/vmd_ctrl_core.h"
#include "render/vmd_draw_passes.h"
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

static void enb_vmd_push_qword(EnbGifStreamCursor *cursor, u64 lo, u64 hi) {
    u64 *qptr = cursor->write_ptr;

    qptr[0] = lo;
    qptr[1] = hi;
    cursor->write_ptr = qptr + 2;
}

static void enb_vmd_push_u64(EnbGifStreamCursor *cursor, u64 val) {
    u64 *uptr = cursor->write_ptr;

    *uptr = val;
    cursor->write_ptr = uptr + 1;
}

static void enb_vmd_push_dma_call(EnbGifStreamCursor *cursor, u32 guest_addr) {
    enb_vmd_push_qword(cursor, 0x50000000ULL | (((u64)guest_addr) << 32), 0ULL);
}

static void enb_vmd_push_vif_cnt_hi(EnbGifStreamCursor *cursor, u32 qwc, u32 vif1_word) {
    enb_vmd_push_qword(cursor, 0x10000000ULL | (u64)qwc, ((u64)vif1_word) << 32);
}

static void enb_vmd_push_vif_ref_hi(
    EnbGifStreamCursor *cursor,
    u32 qwc,
    u32 guest_addr,
    u32 vif1_word) {
    enb_vmd_push_qword(
        cursor,
        0x30000000ULL | (u64)qwc | (((u64)guest_addr) << 32),
        ((u64)vif1_word) << 32);
}

static u64 enb_vmd_pack_texclamp_reg(const EnbRenderContext *render_ctx) {
    const void *clamp_ptr_raw = NULL;
    u8 clamp_bytes[4];
    u32 clamp_lo;
    u32 clamp_b2;
    u32 clamp_b3;

    clamp_ptr_raw = render_ctx->clamp_ptr;
    CRT__memcpy(clamp_bytes, clamp_ptr_raw, sizeof(clamp_bytes));
    clamp_lo = ((u32)clamp_bytes[0] | ((u32)clamp_bytes[1] << 8)) & 0x1FFU;
    clamp_b2 = (u32)clamp_bytes[2] & 0x3FU;
    clamp_b3 = (u32)clamp_bytes[3] & 0x3FU;
    return (u64)clamp_lo | (((u64)clamp_b2) << 16) | (((u64)clamp_b3) << 24);
}

static void enb_vmd_emit_texclamp_vif(
    EnbGifStreamCursor *cursor,
    u32 vu1_addr,
    u64 texclamp_val) {
    enb_vmd_push_vif_cnt_hi(cursor, 2U, 0x6C024000U | vu1_addr);
    enb_vmd_push_qword(cursor, 0x1000000000008001ULL, 0xEULL);
    enb_vmd_push_u64(cursor, texclamp_val);
    enb_vmd_push_u64(cursor, 0x4CULL);
}

static u8 enb_vmd_check_shadow_vol_cull(const EnbRenderContext *render_ctx) {
    const void *light_mgr_raw = NULL;
    const u8 *light_mgr_bytes;
    u8 flag_7b2 = 0U;
    u8 flag_7b1 = 0U;
    u32 slot_idx;
    u32 slot_off;
    u32 slot_flags = 0U;
    u8 slot_active = 0U;

    light_mgr_raw = render_ctx->render_target;
    light_mgr_bytes = light_mgr_raw;
    flag_7b2 = light_mgr_bytes[0x7B2U];
    flag_7b1 = light_mgr_bytes[0x7B1U];
    slot_idx = (flag_7b2 == 0U && flag_7b1 != 0U) ? 1U : 0U;
    slot_off = slot_idx * 0x1D0U;
    CRT__memcpy(&slot_flags, &light_mgr_bytes[slot_off + 0x5D8U], sizeof(slot_flags));
    if ((slot_flags & 2U) == 0U) {
        return 0U;
    }
    slot_active = light_mgr_bytes[slot_off + 0x410U + 0x1BCU];
    return (slot_active != 0U) ? 1U : 0U;
}

static void enb_vmd_transform_mat44_vec4_out(
    EnbVec4f *out_vec,
    const EnbMat44 *mat,
    const EnbVec4f *in_vec) {
    f32 x = in_vec->x;
    f32 y = in_vec->y;
    f32 z = in_vec->z;
    f32 w = in_vec->w;

    out_vec->x = mat->m[0][0] * x + mat->m[1][0] * y + mat->m[2][0] * z + mat->m[3][0] * w;
    out_vec->y = mat->m[0][1] * x + mat->m[1][1] * y + mat->m[2][1] * z + mat->m[3][1] * w;
    out_vec->z = mat->m[0][2] * x + mat->m[1][2] * y + mat->m[2][2] * z + mat->m[3][2] * w;
    out_vec->w = mat->m[0][3] * x + mat->m[1][3] * y + mat->m[2][3] * z + mat->m[3][3] * w;
}

static f32 enb_vmd_normalize_vec3(f32 *x, f32 *y, f32 *z) {
    f32 len = sqrtf((*x) * (*x) + (*y) * (*y) + (*z) * (*z));

    if (len > 0.0f) {
        *x /= len;
        *y /= len;
        *z /= len;
    }
    return len;
}

static const void *enb_vmd_const_ptr_add(const void *base, ptrdiff_t offset) {
    const u8 *bytes = base;

    return bytes + offset;
}

static void *enb_vmd_uptr_to_ptr(uintptr_t val) {
    void *res = NULL;

    CRT__memcpy(&res, &val, sizeof(res));
    return res;
}

static void enb_vmd_init_pool_fields(
    EnbParticlePoolController *pool,
    const EnbRenderContext *render_ctx,
    const void *bone_mats,
    s32 mat_count,
    s32 material_idx) {
    void *pool_raw = pool;
    u8 *pool_bytes = pool_raw;
    void *ctx_ptr_1ec = NULL;
    void *ctx_ptr_1f0 = NULL;
    u32 bone_addr = (u32)(uintptr_t)bone_mats;
    u32 mat_cnt_u32 = (u32)mat_count;
    u32 mat_idx_u32 = (u32)material_idx;
    u32 ctx_1ec_addr;
    u32 ctx_1f0_addr;

    ctx_ptr_1ec = render_ctx->light_array;
    ctx_ptr_1f0 = render_ctx->light_list;
    ctx_1ec_addr = (u32)(uintptr_t)ctx_ptr_1ec;
    ctx_1f0_addr = (u32)(uintptr_t)ctx_ptr_1f0;

    CRT__memcpy(&pool_bytes[0x0CU], &bone_addr, sizeof(bone_addr));
    CRT__memcpy(&pool_bytes[0x10U], &mat_cnt_u32, sizeof(mat_cnt_u32));
    CRT__memcpy(&pool_bytes[0x14U], &mat_idx_u32, sizeof(mat_idx_u32));
    CRT__memcpy(&pool_bytes[0x18U], &ctx_1ec_addr, sizeof(ctx_1ec_addr));
    CRT__memcpy(&pool_bytes[0x20U], &ctx_1f0_addr, sizeof(ctx_1f0_addr));
}

static void enb_vmd_emit_texgroup_from_pkt(
    EnbVmdCtrlObject *ctrl,
    EnbGifStreamCursor *cursor,
    const EnbVmdMeshPacket *mesh_pkt) {
    if ((ctrl->render_flags & 0x4000U) != 0U &&
        (ctrl->render_flags & 0x10000U) == 0U &&
        gEnbVmd_EnableTexTransferAllFlag != 0) {
        enb_vmd_push_dma_call(cursor, mesh_pkt->dma_addr);
        gEnbVmd_LastUploadedTexGroup = (s32)mesh_pkt->dma_addr;
    }
}

static void enb_vmd_emit_split_prim_packet(
    EnbVmdCtrlObject *ctrl,
    EnbGifStreamCursor *cursor,
    u32 arg_word1,
    u32 flag_word2) {
    u32 split_mode = (u32)gEnbVmd_DebugSplitMode;
    u32 vif1_word = 0x6C00C000U | (split_mode << 16) | (ctrl->vu1.vu1_tex_addr + 3U);
    u32 *dst_words;
    void *dst_raw;

    enb_vmd_push_vif_cnt_hi(cursor, 1U | split_mode, vif1_word);
    dst_raw = cursor->write_ptr;
    dst_words = dst_raw;
    dst_words[0] = 0U;
    dst_words[1] = arg_word1;
    dst_words[2] = flag_word2;
    dst_words[3] = 0U;
    cursor->write_ptr += 2;
}

static void enb_vmd_emit_clip_pair(f32 lo, f32 hi, f32 *out_scale, f32 *out_offset) {
    f32 span = hi - lo;
    f32 abs_span = EnbBits_U32ToF32(EnbBits_F32ToU32(span) & 0x7FFFFFFFU);

    if (abs_span <= 0.001f) {
        *out_scale = 0.0f;
        *out_offset = 0.0f;
    } else {
        *out_scale = 1.0f / span;
        *out_offset = -lo / span;
    }
}

void EnbVmd_HudSlotNoop(void) {
}

void EnbVmd_EmitHudPass(
    EnbVmdCtrlObject *ctrl,
    EnbRenderContext *render_ctx,
    void *sort_owner,
    void *sort_head,
    void *sort_tail,
    void *bone_mats,
    s32 mat_count,
    s32 mesh_idx) {
    EnbGifStreamCursor *cursor = render_ctx->gif_cursor;
    void *skin_mats;
    EnbParticlePoolController pool;
    EnbVec4f ambient_vec;
    u32 pool_arg3 = 0U;
    EnbVmdHeader *hdr;
    void *meshes_base;
    EnbVmdMeshExt *mesh_ext;

    skin_mats = EnbVmd_EmitViewportMatrixBlock(
        ctrl,
        render_ctx,
        cursor,
        ctrl->vmd_data,
        bone_mats,
        mat_count);

    enb_vmd_push_vif_cnt_hi(cursor, 1U, 0x6C010000U | ctrl->vu1.addr_70);
    ambient_vec = render_ctx->ambient_vec;
    CRT__memcpy(cursor->write_ptr, &ambient_vec, sizeof(ambient_vec));
    cursor->write_ptr += 2;

    pool_arg3 = render_ctx->pool_slot_arg3;
    EnbParticlePoolController_Init(&pool, (u32)(uintptr_t)ctrl, 2U, pool_arg3);

    hdr = ctrl->vmd_data->header;
    meshes_base = hdr->meshes;
    mesh_ext = EnbPtr_AdvanceBytes(meshes_base, mesh_idx * 0x60);
    ctrl->vtable->render_pass(ctrl, render_ctx, cursor, mesh_ext, skin_mats);

    EnbParticlePool_InsertSortRange(&pool, sort_owner, sort_head, sort_tail);
    EnbParticlePool_FlushSortedRange(&pool, render_ctx, ctrl->vmd_data, ctrl->render_opts_arg, skin_mats);
    enb_vmd_push_qword(cursor, 0x10000000ULL, 0x15000000ULL << 32);
    EnbParticlePool_Destroy(&pool, -1);
}

void EnbVmd_RenderSubmeshPass(
    EnbVmdCtrlObject *ctrl,
    EnbRenderContext *render_ctx,
    void *bone_mats,
    s32 mat_count) {
    EnbGifStreamCursor *cursor = render_ctx->gif_cursor;
    void *skin_mats;
    EnbVec4f ambient_vec;
    void *map_env_raw = gEnbScene_MapEnvSystemPtr;
    const u8 *map_env_bytes = map_env_raw;
    void *hud_root_ptr = NULL;
    void *hud_buf;
    void *hud_copy_dst;
    EnbVmdHeader *hdr;
    s32 mat_idx;
    s32 mesh_off = 0;
    s32 pkt_off = 0;

    skin_mats = EnbVmd_EmitViewportMatrixBlock(
        ctrl,
        render_ctx,
        cursor,
        ctrl->vmd_data,
        bone_mats,
        mat_count);

    enb_vmd_push_vif_cnt_hi(cursor, 1U, 0x6C010000U | ctrl->vu1.addr_70);
    ambient_vec = render_ctx->ambient_vec;
    CRT__memcpy(cursor->write_ptr, &ambient_vec, sizeof(ambient_vec));
    cursor->write_ptr += 2;

    CRT__memcpy(&hud_root_ptr, &map_env_bytes[0x37CU], sizeof(hud_root_ptr));
    hud_buf = EnbPtr_AdvanceBytes(hud_root_ptr, 0x10);
    EnbMapEnv_ResetHudBuffer(hud_buf);
    hud_copy_dst = EnbPtr_AdvanceBytes(hud_buf, 0x2850);
    CRT__memcpy(hud_copy_dst, &render_ctx->proj_matrix, sizeof(EnbMat44));

    hdr = ctrl->vmd_data->header;
    for (mat_idx = 0; mat_idx < (s32)hdr->material_count; mat_idx++) {
        EnbVmdMeshExt *mesh_ext;
        const EnbVmdMeshPacket *mesh_pkt;
        const u32 *sub_mode_ptr = hdr->model_magic_ptr;
        u8 emit_direct_shadow = 0U;

        mesh_ext = EnbPtr_AdvanceBytes(hdr->meshes, mesh_off);
        mesh_pkt = EnbPtr_AdvanceBytes(ctrl->mesh_packets, pkt_off);
        ctrl->vtable->render_pass(ctrl, render_ctx, cursor, mesh_ext, skin_mats);

        if (sub_mode_ptr != NULL && *sub_mode_ptr == 5U) {
            const EnbVmdPrimNode *prim_node = mesh_ext->prim_head;
            if (prim_node != NULL) {
                const EnbVmdDrawMaterial *prim_mat = prim_node->mat;
                const u8 *mat_bytes;
                u32 w_0c = 0U;
                u32 w_04 = 0U;
                u32 w_08 = 0U;

                if (prim_mat != NULL) {
                    const void *mat_raw = prim_mat;
                    mat_bytes = mat_raw;
                    CRT__memcpy(&w_0c, &mat_bytes[0x0CU], sizeof(w_0c));
                    CRT__memcpy(&w_04, &mat_bytes[0x04U], sizeof(w_04));
                    CRT__memcpy(&w_08, &mat_bytes[0x08U], sizeof(w_08));
                    if (w_0c != 0U || w_04 != 0U || w_08 != 0U) {
                        const void *pkt_raw = mesh_pkt;
                        const u8 *pkt_bytes = pkt_raw;
                        if (pkt_bytes[0x18U] == 1U) {
                            emit_direct_shadow = 1U;
                        }
                    }
                }
            }
        }

        if (emit_direct_shadow == 0U) {
            const void *pkt_raw = mesh_pkt;
            const u8 *pkt_bytes = pkt_raw;
            u32 dma_addr_10 = 0U;

            CRT__memcpy(&dma_addr_10, &pkt_bytes[0x10U], sizeof(dma_addr_10));
            gEnbVmd_ClippedShadowCount += (s32)mesh_ext->tri_count_48;
            enb_vmd_push_dma_call(cursor, dma_addr_10);
            enb_vmd_push_qword(cursor, 0x10000000ULL, 0x15000000ULL << 32);
        } else {
            EnbParticlePoolController pool;

            EnbParticlePoolController_Init(&pool, (u32)(uintptr_t)ctrl, 1U, 0U);
            enb_vmd_init_pool_fields(&pool, render_ctx, bone_mats, mat_count, mat_idx);
            if (mesh_ext->prim_list_58 != NULL) {
                EnbParticlePool_BuildSortList(&pool, mesh_ext->prim_list_58, render_ctx, 0U, 0U, 0U);
            }
            EnbParticlePool_FlushSortedRange(&pool, render_ctx, ctrl->vmd_data, ctrl->render_opts_arg, skin_mats);
            enb_vmd_push_qword(cursor, 0x10000000ULL, 0x15000000ULL << 32);
            EnbParticlePool_Destroy(&pool, -1);
        }

        mesh_off += 0x60;
        pkt_off += 0x1C;
    }

    enb_vmd_push_qword(cursor, 0x10000000ULL, 0x15000000ULL << 32);
    {
        EnbHudBufObj *hud_obj = hud_buf;
        hud_obj->vtable->flush_hud(hud_obj, render_ctx);
    }
}

void EnbVmd_RenderSubmeshFromDesc(
    EnbVmdCtrlObject *ctrl,
    EnbRenderContext *render_ctx,
    const void *desc_raw) {
    const u8 *desc_bytes = desc_raw;
    void *bone_mats = NULL;
    s32 mat_count = 0;

    CRT__memcpy(&mat_count, &desc_bytes[0x10U], sizeof(mat_count));
    CRT__memcpy(&bone_mats, &desc_bytes[0x14U], sizeof(bone_mats));
    EnbVmd_RenderSubmeshPass(ctrl, render_ctx, bone_mats, mat_count);
}

void EnbVmd_EmitDrawBatches(
    EnbVmdObject *obj,
    EnbRenderContext *render_ctx,
    void *model_pos,
    void *render_opts,
    s32 pass_flag) {
    void *ctrl_raw = obj;
    EnbVmdCtrlObject *ctrl = ctrl_raw;
    void *bone_mats = model_pos;
    s32 mat_count = (s32)(intptr_t)render_opts;
    u8 pool_mode = (u8)pass_flag;
    EnbGifStreamCursor *cursor = render_ctx->gif_cursor;
    void *skin_mats;
    u8 shadow_cull_active;
    EnbVmdHeader *hdr;
    s32 mat_idx;
    s32 mesh_off = 0;
    s32 pkt_off = 0;
    void *cur_bone_mat = bone_mats;

    ctrl->vtable->prepare_dma(ctrl, render_ctx, cursor);
    enb_vmd_push_dma_call(cursor, ctrl->dma_prog_addr);
    ctrl->vtable->submit_dma_tail(ctrl, render_ctx, cursor);
    ctrl->vtable->emit_env_setup(ctrl, render_ctx, cursor, ctrl->vmd_data, bone_mats);
    ctrl->vtable->emit_light_setup(ctrl, render_ctx, cursor, ctrl->vmd_data);

    skin_mats = EnbVmd_EmitViewportMatrixBlock(
        ctrl,
        render_ctx,
        cursor,
        ctrl->vmd_data,
        bone_mats,
        mat_count);
    EnbRender_TestBoundingBoxVis(render_ctx, ctrl->vmd_data);
    shadow_cull_active = enb_vmd_check_shadow_vol_cull(render_ctx);

    hdr = ctrl->vmd_data->header;
    for (mat_idx = 0; mat_idx < (s32)hdr->material_count; mat_idx++) {
        EnbParticlePoolController pool;
        EnbVmdMeshExt *mesh_ext;
        const EnbVmdMeshPacket *mesh_pkt;
        u32 pool_arg3 = 0U;
        u8 any_shadow = 0U;

        pool_arg3 = render_ctx->pool_slot_arg3;
        EnbParticlePoolController_Init(&pool, (u32)(uintptr_t)ctrl, pool_mode, pool_arg3);

        mesh_ext = EnbPtr_AdvanceBytes(ctrl->vmd_data->header->meshes, mesh_off);
        mesh_pkt = EnbPtr_AdvanceBytes(ctrl->mesh_packets, pkt_off);
        enb_vmd_init_pool_fields(&pool, render_ctx, bone_mats, mat_count, mat_idx);
        {
            void *pool_raw = &pool;
            u8 *pool_bytes = pool_raw;
            pool_bytes[0x2FU] = 0U;
        }

        if (mesh_ext->prim_count == 0) {
            EnbParticlePool_Destroy(&pool, -1);
            mesh_off += 0x60;
            pkt_off += 0x1C;
            cur_bone_mat = EnbPtr_AdvanceBytes(cur_bone_mat, 0x40);
            continue;
        }

        EnbRender_LoadClipMatrix(render_ctx, cur_bone_mat);
        if (gEnbVmd_EnableObjectClip != 0 && mesh_ext->bounds_4c != NULL) {
            if (EnbVmdPrim_TestSplitCull(mesh_ext->bounds_4c) == 1U) {
                EnbParticlePool_Destroy(&pool, -1);
                mesh_off += 0x60;
                pkt_off += 0x1C;
                cur_bone_mat = EnbPtr_AdvanceBytes(cur_bone_mat, 0x40);
                continue;
            }
        }

        if (shadow_cull_active != 0U) {
            u8 vis_out = 0U;
            s32 cull_res = EnbVmdPrim_TestSphereCull(mesh_ext->bounds_4c, NULL, &vis_out);
            any_shadow = (cull_res == 0) ? 1U : 0U;
        }

        enb_vmd_emit_texgroup_from_pkt(ctrl, cursor, mesh_pkt);
        ctrl->vtable->submit_material(ctrl, render_ctx, cursor, ctrl->vmd_data, mesh_ext, 1U);

        if (mesh_ext->prim_list_58 == NULL) {
            EnbVmdSubmeshSpan span;
            EnbVmdPrimNode *cur_prim;

            EnbVmd_InitSubmeshSpan(&span, mesh_ext);
            cur_prim = span.cur_prim;
            for (span.index = 0; span.index < span.prim_count; span.index++) {
                EnbVmdSortPacket *sort_pkt = EnbPtr_AdvanceBytes(mesh_pkt->sort_packets, span.index * 0x2C);

                if (EnbParticlePool_ShouldEmitPacket(&pool, sort_pkt) != 0) {
                    const void *prim_raw = cur_prim;
                    const u8 *prim_bytes = prim_raw;
                    const void *prim_blend_raw = NULL;
                    const u8 *prim_blend_bytes;

                    CRT__memcpy(&prim_blend_raw, &prim_bytes[0x2CU], sizeof(prim_blend_raw));
                    prim_blend_bytes = prim_blend_raw;
                    if (prim_blend_bytes != NULL) {
                        const void *env_20 = NULL;
                        const void *env_2c = NULL;
                        u32 sub_flag_28 = 0U;
                        u8 alpha_28 = prim_blend_bytes[0x28U];

                        CRT__memcpy(&env_20, &prim_blend_bytes[0x20U], sizeof(env_20));
                        CRT__memcpy(&env_2c, &prim_blend_bytes[0x2CU], sizeof(env_2c));
                        if (env_2c != NULL) {
                            const u8 *env_2c_bytes = env_2c;
                            CRT__memcpy(&sub_flag_28, &env_2c_bytes[0x28U], sizeof(sub_flag_28));
                        }
                        if (env_20 != NULL &&
                            (env_2c == NULL || sub_flag_28 != 1U) &&
                            alpha_28 >= 0x64U &&
                            gEnbVmd_EnableStripClip != 0) {
                            const void *prim_bounds = cur_prim->mat;
                            const u8 *sort_bytes = EnbPtr_AdvanceBytes(sort_pkt, 4);

                            if (EnbVmdPrim_TestClipSphere(prim_bounds, sort_bytes) != 1U) {
                                f32 depth = EnbVmdPrim_ProjectDepth(prim_bounds);
                                EnbParticlePool_InsertSortPacket(&pool, sort_pkt, depth);
                            }
                        }
                    }
                }
                cur_prim = cur_prim->next;
            }
        }

        EnbParticlePool_BuildSortList(&pool, mesh_ext->prim_list_58, render_ctx, 1U, 1U, enb_vmd_uptr_to_ptr(any_shadow));
        EnbParticlePool_FlushSortedRange(&pool, render_ctx, ctrl->vmd_data, ctrl->render_opts_arg, skin_mats);
        enb_vmd_push_qword(cursor, 0x10000000ULL, 0x15000000ULL << 32);
        EnbParticlePool_Destroy(&pool, -1);

        mesh_off += 0x60;
        pkt_off += 0x1C;
        cur_bone_mat = EnbPtr_AdvanceBytes(cur_bone_mat, 0x40);
    }

    enb_vmd_push_qword(cursor, 0x10000000ULL, 0x15000000ULL << 32);
}

void EnbVmd_InitSubmeshSpan(EnbVmdSubmeshSpan *span, const void *mesh_raw) {
    const EnbVmdMeshExt *mesh = mesh_raw;

    span->index = 0;
    span->prim_head = mesh->prim_head;
    span->cur_prim = mesh->prim_head;
    span->prim_count = mesh->prim_count;
}

void EnbVmd_EmitSplitBatches(
    EnbVmdObject *obj,
    EnbRenderContext *render_ctx,
    void *model_pos,
    void *render_opts,
    s32 pass_flag) {
    void *ctrl_raw = obj;
    EnbVmdCtrlObject *ctrl = ctrl_raw;
    void *bone_mats = model_pos;
    s32 mat_count = (s32)(intptr_t)render_opts;
    u8 pass_mode = (u8)pass_flag;
    EnbGifStreamCursor *cursor = render_ctx->gif_cursor;
    u32 sub_mode = 0U;
    void *skin_mats;
    u8 shadow_cull_active;
    u8 sent_prepass_tex = 0U;
    s32 mat_count_hdr;
    s32 mat_idx;
    s32 mesh_off = 0;
    s32 pkt_off = 0;
    void *cur_bone_mat = bone_mats;

    ctrl->vtable->prepare_dma(ctrl, render_ctx, cursor);
    enb_vmd_push_dma_call(cursor, ctrl->dma_prog_addr);
    ctrl->vtable->submit_dma_tail(ctrl, render_ctx, cursor);
    ctrl->vtable->emit_env_setup(ctrl, render_ctx, cursor, ctrl->vmd_data, bone_mats);
    ctrl->vtable->emit_light_setup(ctrl, render_ctx, cursor, ctrl->vmd_data);

    if (ctrl->vmd_data != NULL &&
        ctrl->vmd_data->header != NULL &&
        ctrl->vmd_data->header->model_magic_ptr != NULL) {
        sub_mode = *ctrl->vmd_data->header->model_magic_ptr;
    }

    skin_mats = EnbVmd_EmitViewportMatrixBlock(
        ctrl,
        render_ctx,
        cursor,
        ctrl->vmd_data,
        bone_mats,
        mat_count);
    EnbRender_TestBoundingBoxVis(render_ctx, ctrl->vmd_data);
    shadow_cull_active = enb_vmd_check_shadow_vol_cull(render_ctx);

    mat_count_hdr = (s32)ctrl->vmd_data->header->material_count;
    for (mat_idx = 0; mat_idx < mat_count_hdr; mat_idx++) {
        EnbVmdMeshExt *mesh_ext = EnbPtr_AdvanceBytes(ctrl->vmd_data->header->meshes, mesh_off);
        const EnbVmdMeshPacket *mesh_pkt = EnbPtr_AdvanceBytes(ctrl->mesh_packets, pkt_off);
        u8 vis_buf = 0U;
        u8 any_shadow = 0U;
        u8 mode_flag = 1U;
        f32 depth_val;
        f32 depth_off;
        s16 bone_idx = 0;
        u8 use_sort_pool = 0U;

        if (mesh_ext->prim_count == 0) {
            mesh_off += 0x60;
            pkt_off += 0x1C;
            cur_bone_mat = EnbPtr_AdvanceBytes(cur_bone_mat, 0x40);
            continue;
        }

        EnbRender_LoadClipMatrix(render_ctx, cur_bone_mat);
        if (gEnbVmd_EnableObjectClip != 0 && mesh_ext->bounds_4c != NULL) {
            if (ctrl->pass_mode == 0xFU) {
                if (gEnbVmd_ShadowVolClipFlag != 0 &&
                    EnbVmdPrim_TestShadowVolCull(mesh_ext->bounds_4c) == 1U) {
                    mesh_off += 0x60;
                    pkt_off += 0x1C;
                    cur_bone_mat = EnbPtr_AdvanceBytes(cur_bone_mat, 0x40);
                    continue;
                }
            } else if (EnbVmdPrim_TestClipSphere(mesh_ext->bounds_4c, &vis_buf) == 1U) {
                mesh_off += 0x60;
                pkt_off += 0x1C;
                cur_bone_mat = EnbPtr_AdvanceBytes(cur_bone_mat, 0x40);
                continue;
            }

            if (shadow_cull_active != 0U) {
                s32 cull_res = EnbVmdPrim_TestSphereCull(mesh_ext->bounds_4c, NULL, &vis_buf);
                any_shadow = (cull_res == 0) ? 1U : 0U;
            }
            if (gEnbVmd_ShadowLightVolClip != 0 && ctrl->pass_mode == 0xFU) {
                u8 light_vis = 0U;
                if (EnbVmdPrim_TestSphereCull(mesh_ext->bounds_4c, NULL, &light_vis) != 0) {
                    mesh_off += 0x60;
                    pkt_off += 0x1C;
                    cur_bone_mat = EnbPtr_AdvanceBytes(cur_bone_mat, 0x40);
                    continue;
                }
            }
        }

        if (mesh_ext->bounds_4c != NULL) {
            const u8 *bnd_bytes = mesh_ext->bounds_4c;
            CRT__memcpy(&bone_idx, &bnd_bytes[6], sizeof(bone_idx));
        }
        depth_val = EnbVmdPrim_ProjectDepth(mesh_ext->bounds_4c);
        depth_off = EnbVmd_GetMeshDepthOffset(ctrl->vmd_data, bone_idx);
        if ((depth_val - depth_off) >= gEnbVmd_Aa1StripDist) {
            mode_flag = 0U;
        }

        ctrl->vtable->submit_material(ctrl, render_ctx, cursor, ctrl->vmd_data, mesh_ext, mode_flag);
        if (ctrl->pass_mode == 0xFU) {
            ctrl->vtable->emit_custom_prim(ctrl, render_ctx, cursor, cur_bone_mat);
            enb_vmd_push_vif_cnt_hi(cursor, 4U, 0x6C040080U);
            CRT__memcpy(cursor->write_ptr, &render_ctx->world_view_matrix_3c0, sizeof(EnbMat44));
            cursor->write_ptr += 8;
            enb_vmd_push_vif_cnt_hi(cursor, 4U, 0x6C040084U);
            CRT__memcpy(cursor->write_ptr, &render_ctx->light_env_matrix_440, sizeof(EnbMat44));
            cursor->write_ptr += 8;
        }

        ctrl->vtable->render_pass(ctrl, render_ctx, cursor, mesh_ext, skin_mats);

        if (pass_mode != 0U && sent_prepass_tex == 0U) {
            ctrl->vtable->select_draw_mode(ctrl, render_ctx, cursor, 0);
            sent_prepass_tex = 1U;
        }
        enb_vmd_emit_texgroup_from_pkt(ctrl, cursor, mesh_pkt);

        if (sub_mode == 3U) {
            use_sort_pool = 0U;
        } else if (sub_mode == 6U) {
            const void *pkt_raw = mesh_pkt;
            const u8 *pkt_bytes = pkt_raw;
            use_sort_pool = (pkt_bytes[0x18U] == 1U) ? 1U : 0U;
        }

        if ((ctrl->render_flags & 0x2000U) != 0U && vis_buf != 0U) {
            use_sort_pool = 1U;
        }

        if (use_sort_pool == 0U) {
            const void *pkt_raw = mesh_pkt;
            const u8 *pkt_bytes = pkt_raw;
            u32 dma_addr_10 = 0U;

            CRT__memcpy(&dma_addr_10, &pkt_bytes[0x10U], sizeof(dma_addr_10));
            enb_vmd_push_dma_call(cursor, dma_addr_10);
            gEnbVmd_ClippedShadowCount += (s32)mesh_ext->tri_count_48;
            if (any_shadow != 0U) {
                gEnbVmd_SplitPrimEmitCount += (s32)mesh_ext->tri_count_48;
            }
            enb_vmd_push_qword(cursor, 0x10000000ULL, 0x15000000ULL << 32);
        } else {
            EnbParticlePoolController pool;
            u32 pool_arg3 = 0U;

            pool_arg3 = render_ctx->pool_slot_arg3;
            EnbParticlePoolController_Init(&pool, (u32)(uintptr_t)ctrl, pass_mode, pool_arg3);
            enb_vmd_init_pool_fields(&pool, render_ctx, bone_mats, mat_count, mat_idx);
            EnbParticlePool_BuildSortList(&pool, mesh_ext->prim_list_58, render_ctx, 1U, 1U, enb_vmd_uptr_to_ptr(any_shadow));
            EnbParticlePool_FlushSortedRange(&pool, render_ctx, ctrl->vmd_data, ctrl->render_opts_arg, skin_mats);
            enb_vmd_push_qword(cursor, 0x10000000ULL, 0x15000000ULL << 32);
            EnbParticlePool_Destroy(&pool, -1);
        }

        mesh_off += 0x60;
        pkt_off += 0x1C;
        cur_bone_mat = EnbPtr_AdvanceBytes(cur_bone_mat, 0x40);
    }

    enb_vmd_push_qword(cursor, 0x10000000ULL, 0x15000000ULL << 32);
}

void EnbVmd_DrawWithCallbacks(
    EnbVmdCtrlObject *ctrl,
    EnbRenderContext *render_ctx,
    void *bone_mats,
    s32 mat_count,
    u8 pass_mode) {
    EnbGifStreamCursor *cursor = render_ctx->gif_cursor;
    u32 draw_mode = ctrl->render_flags & 0xFFFU;
    void *obj_raw = ctrl;
    EnbVmdObject *obj = obj_raw;
    void *cnt_mut = enb_vmd_uptr_to_ptr((uintptr_t)(u32)mat_count);

    ctrl->vtable->begin_draw(ctrl, render_ctx, cursor);
    if (draw_mode == 1U) {
        EnbVmd_EmitSplitBatches(obj, render_ctx, bone_mats, cnt_mut, (s32)pass_mode);
    } else if (draw_mode == 2U) {
        EnbVmd_EmitDrawBatches(obj, render_ctx, bone_mats, cnt_mut, 1);
    }
    ctrl->vtable->end_draw(ctrl, render_ctx, cursor);
}

void EnbVmd_EmitMapBatches(
    EnbVmdObject *obj,
    EnbRenderContext *render_ctx,
    void *model_pos,
    void *render_opts,
    u32 shadow_arg0,
    u32 shadow_arg1,
    u32 shadow_arg2,
    u32 shadow_arg3) {
    void *ctrl_raw = obj;
    EnbVmdCtrlObject *ctrl = ctrl_raw;
    void *sort_owner = model_pos;
    void *sort_head = render_opts;
    void *sort_tail = enb_vmd_uptr_to_ptr(shadow_arg0);
    void *bone_mats = enb_vmd_uptr_to_ptr(shadow_arg1);
    s32 mat_count = (s32)shadow_arg2;
    s32 bone_idx = (s32)shadow_arg3;
    EnbGifStreamCursor *cursor = render_ctx->gif_cursor;
    void *skin_mats;
    EnbParticlePoolController pool;
    u32 pool_arg3 = 0U;
    void *clip_mat;
    const EnbVmdMeshPacket *sort_owner_pkt = sort_owner;

    ctrl->vtable->begin_draw(ctrl, render_ctx, cursor);
    ctrl->vtable->prepare_dma(ctrl, render_ctx, cursor);
    enb_vmd_push_dma_call(cursor, ctrl->dma_prog_addr);
    ctrl->vtable->submit_dma_tail(ctrl, render_ctx, cursor);
    ctrl->vtable->emit_env_setup(ctrl, render_ctx, cursor, ctrl->vmd_data, bone_mats);
    ctrl->vtable->emit_light_setup(ctrl, render_ctx, cursor, ctrl->vmd_data);

    skin_mats = EnbVmd_EmitViewportMatrixBlock(
        ctrl,
        render_ctx,
        cursor,
        ctrl->vmd_data,
        bone_mats,
        mat_count);

    pool_arg3 = render_ctx->pool_slot_arg3;
    EnbParticlePoolController_Init(&pool, (u32)(uintptr_t)ctrl, 2U, pool_arg3);
    EnbRender_TestBoundingBoxVis(render_ctx, ctrl->vmd_data);

    clip_mat = EnbPtr_AdvanceBytes(bone_mats, bone_idx << 6);
    EnbRender_LoadClipMatrix(render_ctx, clip_mat);

    if ((ctrl->render_flags & 0x4000U) != 0U &&
        (ctrl->render_flags & 0x10000U) == 0U &&
        gEnbVmd_EnableTexTransferAllFlag != 0) {
        if ((s32)sort_owner_pkt->dma_addr != gEnbVmd_LastUploadedTexGroup) {
            enb_vmd_push_dma_call(cursor, sort_owner_pkt->dma_addr);
            gEnbVmd_LastUploadedTexGroup = (s32)sort_owner_pkt->dma_addr;
        }
    }

    ctrl->vtable->submit_material(ctrl, render_ctx, cursor, ctrl->vmd_data, ctrl->vmd_data->header->meshes, 1U);
    EnbParticlePool_InsertSortRange(&pool, sort_owner, sort_head, sort_tail);
    EnbParticlePool_FlushSortedRange(&pool, render_ctx, ctrl->vmd_data, ctrl->render_opts_arg, skin_mats);
    enb_vmd_push_qword(cursor, 0x10000000ULL, 0x15000000ULL << 32);
    ctrl->vtable->end_draw(ctrl, render_ctx, cursor);
    EnbParticlePool_Destroy(&pool, -1);
}

void EnbVmd_RenderModel(
    EnbVmdCtrlObject *ctrl,
    EnbRenderContext *render_ctx,
    void *bone_mats,
    s32 mat_count) {
    EnbGifStreamCursor *cursor = render_ctx->gif_cursor;
    EnbVmdHeader *hdr;
    u32 sub_mode;
    u32 dma_prog = 0U;
    u8 mode_byte = 0U;
    u32 draw_mode;

    if (ctrl->vmd_data == NULL) {
        return;
    }
    hdr = ctrl->vmd_data->header;
    if (hdr == NULL || hdr->model_magic_ptr == NULL) {
        return;
    }

    sub_mode = *hdr->model_magic_ptr;
    switch (sub_mode) {
        case 6U:
            dma_prog = kEnbVmd_DmaProgAddr_Split;
            mode_byte = 6U;
            break;
        case 7U:
            dma_prog = kEnbVmd_DmaProgAddr_Direct;
            mode_byte = 7U;
            break;
        case 8U:
            dma_prog = kEnbVmd_DmaProgAddr_Split;
            mode_byte = 6U;
            break;
        case 9U:
            dma_prog = kEnbVmd_DmaProgAddr_Batch;
            mode_byte = 3U;
            break;
        case 10U:
            dma_prog = kEnbVmd_DmaProgAddr_Env;
            mode_byte = 8U;
            break;
        default:
            if (gEnbVmd_EnablePrepass != 0U) {
                s32 keep = EnbDebug_AssertPrompt(kEnbStr_EN3_Vmd_cpp, 0xCBD, kEnbStr_VmdNoDrawFmt);
                gEnbVmd_EnablePrepass = (keep != 0) ? 1U : 0U;
            }
            goto dispatch_draw;
    }

    *gEnbVmd_ActiveDmaModePtr = mode_byte;
    enb_vmd_push_dma_call(cursor, dma_prog);

dispatch_draw:
    if (gEnbVmd_UseBatchPassFlag != 0) {
        s32 bone_cnt = (s32)hdr->bone_count;
        s32 i;
        for (i = 0; i < bone_cnt; i++) {
            const void *dst_mat = enb_vmd_const_ptr_add(bone_mats, i * 4);
            void *src_bone = EnbPtr_AdvanceBytes(hdr->bones, i * 0x40);
            EnbVmdPacketCursor mat_cursor;
            u32 copied_ptr = 0U;

            CRT__memcpy(&copied_ptr, dst_mat, sizeof(copied_ptr));
            mat_cursor.base_ptr = (u64 *)(uintptr_t)copied_ptr;
            mat_cursor.write_ptr = (u64 *)(uintptr_t)copied_ptr;
            mat_cursor.limit_ptr = (u64 *)(uintptr_t)0xFFFFFFF0U;
            mat_cursor.owned = 0U;
            ctrl->vtable->apply_bone_matrix(ctrl, &mat_cursor, src_bone);
        }
    }

    ctrl->vtable->select_draw_mode(ctrl, render_ctx, cursor, 2);
    ctrl->vtable->begin_draw(ctrl, render_ctx, cursor);

    draw_mode = ctrl->render_flags & 0xFFFU;
    {
        void *obj_raw = ctrl;
        EnbVmdObject *obj = obj_raw;
        void *cnt_mut = enb_vmd_uptr_to_ptr((uintptr_t)(u32)mat_count);

        if (draw_mode == 1U) {
            EnbVmd_EmitSplitBatches(obj, render_ctx, bone_mats, cnt_mut, 0);
        } else if (draw_mode == 2U) {
            EnbVmd_EmitDrawBatches(obj, render_ctx, bone_mats, cnt_mut, 1);
        }
    }

    ctrl->vtable->end_draw(ctrl, render_ctx, cursor);
}

void EnbVmd_EmitSplitPrim(
    EnbVmdCtrlObject *ctrl,
    EnbRenderContext *render_ctx,
    EnbGifStreamCursor *cursor,
    const void *prim_raw) {
    const EnbVmdPrimNode *prim = prim_raw;
    const EnbVmdDrawMaterial *mat = prim->mat;
    const EnbMaterialBlendData *blend_data = mat->blend_data;
    u32 arg_word1 = 0U;
    u32 flag_word2 = 1U;
    const void *prim_bytes_raw = prim;
    const u8 *prim_bytes = prim_bytes_raw;
    u8 prim_flag = prim_bytes[0x0CU];
    f32 prim_depth = 0.0f;

    (void)render_ctx;
    if (blend_data != NULL) {
        /* 0x3C on EnbMaterialBlendData holds an optional auxiliary handle pointer */
        const void *blend_raw = blend_data;
        const u8 *blend_bytes = blend_raw;
        const void *aux_ptr = NULL;
        CRT__memcpy(&aux_ptr, &blend_bytes[0x3CU], sizeof(aux_ptr));
        if (aux_ptr != NULL) {
            CRT__memcpy(&arg_word1, aux_ptr, sizeof(arg_word1));
        }
    }

    if (prim_flag != 0U && gEnbVmd_RenderStage2Flag != 0) {
        flag_word2 |= 2U;
    }
    if (prim_flag != 0U && gEnbVmd_RenderStage3Flag != 0) {
        flag_word2 |= 4U;
    }
    if (gEnbVmd_EnableFogProjScale != 0 &&
        blend_data != NULL &&
        blend_data->env_mat_10 != NULL) {
        flag_word2 |= 8U;
    }

    if (gEnbVmd_Aa1Mode == 2) {
        enb_vmd_emit_split_prim_packet(ctrl, cursor, arg_word1, flag_word2);
        return;
    }

    CRT__memcpy(&prim_depth, &prim_bytes[0x08U], sizeof(prim_depth));
    if (gEnbVmd_Aa1Mode == 1) {
        f32 dist = prim_depth - EnbVmd_GetMeshDepthOffset(ctrl->vmd_data, 0);
        if (dist >= gEnbVmd_Aa1StripDist) {
            enb_vmd_emit_split_prim_packet(ctrl, cursor, arg_word1, flag_word2);
        }
        return;
    }

    {
        const void *blend_raw = blend_data;
        const u8 *blend_bytes = blend_raw;
        const u8 *sub_bytes = NULL;
        u32 sub_mode = 0U;

        if (blend_bytes != NULL) {
            CRT__memcpy(&sub_bytes, &blend_bytes[0x2CU], sizeof(sub_bytes));
        }
        if (sub_bytes == NULL) {
            enb_vmd_emit_split_prim_packet(ctrl, cursor, arg_word1, flag_word2);
            return;
        }
        CRT__memcpy(&sub_mode, &sub_bytes[0x0CU], sizeof(sub_mode));
        if (sub_mode == 1U) {
            f32 dist = prim_depth - EnbVmd_GetMeshDepthOffset(ctrl->vmd_data, 0);
            if (dist >= gEnbVmd_Aa1StripDist) {
                enb_vmd_emit_split_prim_packet(ctrl, cursor, arg_word1, flag_word2);
            }
            return;
        }
    }

    enb_vmd_emit_split_prim_packet(ctrl, cursor, arg_word1, flag_word2);
}

void EnbVmd_EmitRenderPassHeader(
    EnbVmdCtrlObject *ctrl,
    EnbRenderContext *render_ctx,
    EnbGifStreamCursor *cursor,
    const void *mesh_raw,
    const void *skin_mats) {
    const EnbVmdMeshExt *mesh = mesh_raw;
    const void *mesh_bytes_raw = mesh;
    const u8 *mesh_bytes = mesh_bytes_raw;
    s16 idx_count = 0;
    const u16 *idx_table = NULL;
    u32 sub_mode = 0U;
    u32 *hdr_words;
    void *hdr_raw;
    s32 i;

    (void)render_ctx;
    CRT__memcpy(&idx_count, &mesh_bytes[0x3AU], sizeof(idx_count));
    CRT__memcpy(&idx_table, &mesh_bytes[0x3CU], sizeof(idx_table));

    enb_vmd_push_vif_cnt_hi(cursor, 1U, 0x6C010000U | ctrl->vu1.addr_04);
    hdr_raw = cursor->write_ptr;
    hdr_words = hdr_raw;
    hdr_words[0] = (u32)(s32)idx_count;
    hdr_words[1] = 0U;
    hdr_words[2] = 0U;
    hdr_words[3] = 0U;
    cursor->write_ptr += 2;

    if (ctrl->vmd_data != NULL &&
        ctrl->vmd_data->header != NULL &&
        ctrl->vmd_data->header->model_magic_ptr != NULL) {
        sub_mode = *ctrl->vmd_data->header->model_magic_ptr;
    }

    if (sub_mode == 3U || sub_mode == 10U) {
        if (idx_count >= 5 && gEnbVmd_DebugClipObjFlag != 0U) {
            s32 keep = EnbDebug_AssertPrompt(kEnbStr_EN3_Vmd_cpp, 0xBCE, kEnbStr_VmdMatrixOverflow4Fmt);
            gEnbVmd_DebugClipObjFlag = (keep != 0) ? 1U : 0U;
        }
    } else if (sub_mode == 6U) {
        if (idx_count >= 9 && gEnbVmd_DebugClipPrimFlag != 0U) {
            s32 keep = EnbDebug_AssertPrompt(kEnbStr_EN3_Vmd_cpp, 0xBD3, kEnbStr_VmdMatrixOverflow8Fmt);
            gEnbVmd_DebugClipPrimFlag = (keep != 0) ? 1U : 0U;
        }
    }

    {
        const u8 *skin_bytes = skin_mats;
        u32 vu_base = ctrl->vu1.addr_00;
        for (i = 0; i < (s32)idx_count; i++) {
            const void *mat_src = &skin_bytes[((u32)idx_table[i]) << 6];
            enb_vmd_push_vif_ref_hi(
                cursor,
                4U,
                (u32)(uintptr_t)mat_src,
                0x6C040000U | (vu_base + ((u32)i << 2)));
        }
    }

    enb_vmd_push_qword(cursor, 0x10000000ULL, 0x15000002ULL << 32);
}

void *EnbVmd_EmitViewportMatrixBlock(
    EnbVmdCtrlObject *ctrl,
    EnbRenderContext *render_ctx,
    EnbGifStreamCursor *cursor,
    const EnbVmdData *vmd_data,
    void *bone_mats,
    s32 mat_count) {
    s32 hdr_bones = (s32)vmd_data->header->bone_count;
    void *ret_ptr = cursor->write_ptr + 2;
    u32 next_addr = (u32)(uintptr_t)ret_ptr + ((u32)hdr_bones << 6);
    s32 copy_count;
    s32 i;

    (void)ctrl;
    (void)render_ctx;
    enb_vmd_push_qword(cursor, 0x20000000ULL | (((u64)next_addr) << 32), 0ULL);

    copy_count = (mat_count < hdr_bones) ? mat_count : hdr_bones;
    for (i = 0; i < copy_count; i++) {
        void *src_mat = EnbPtr_AdvanceBytes(bone_mats, i * 0x40);
        void *dst_mat = cursor->write_ptr;

        cursor->write_ptr += 8;
        sceVu0CopyMatrix(dst_mat, src_mat);
    }

    return ret_ptr;
}

void EnbVmd_EmitScaleVectorPacket(
    EnbVmdCtrlObject *ctrl,
    EnbRenderContext *render_ctx,
    EnbGifStreamCursor *cursor) {
    EnbVec4f fade_vec;
    f32 scale_20 = 0.0f;
    f32 inv_scale;
    u32 *dst_words;
    void *dst_raw;

    EnbVmd_TransformScreenFadeVector(&fade_vec, render_ctx, ctrl->vmd_data);
    CRT__memcpy(&scale_20, ctrl->vmd_data->header->reserved_20, sizeof(scale_20));
    inv_scale = 1.0f / scale_20;

    enb_vmd_push_vif_cnt_hi(cursor, 1U, 0x6C010000U | ctrl->vu1.addr_08);
    dst_raw = cursor->write_ptr;
    dst_words = dst_raw;
    dst_words[0] = EnbBits_F32ToU32(inv_scale);
    dst_words[1] = 0x3C010204U;
    dst_words[2] = EnbBits_F32ToU32(fade_vec.z);
    dst_words[3] = EnbBits_F32ToU32(fade_vec.w);
    cursor->write_ptr += 2;
}

void EnbVmd_EmitLightSetupPacket(
    EnbVmdCtrlObject *ctrl,
    EnbRenderContext *render_ctx,
    EnbGifStreamCursor *cursor) {
    const void *light_list_raw = NULL;
    const u8 *light_list_bytes;
    s32 light_count = 0;
    const u8 *entries_base = NULL;
    s32 i;

    light_list_raw = render_ctx->light_list;
    if (light_list_raw == NULL) {
        return;
    }

    light_list_bytes = light_list_raw;
    CRT__memcpy(&entries_base, &light_list_bytes[4], sizeof(entries_base));
    CRT__memcpy(&light_count, &light_list_bytes[8], sizeof(light_count));
    if (light_count >= 6) {
        light_count = 5;
    }

    enb_vmd_push_vif_cnt_hi(
        cursor,
        (u32)light_count,
        0x6C000000U | (((u32)light_count) << 16) | ctrl->vu1.addr_28);

    for (i = 0; i < light_count; i++) {
        const u8 *entry = &entries_base[i * 0x30];
        EnbVec4f vec;

        CRT__memcpy(&vec.x, &entry[0x0CU], sizeof(vec.x));
        CRT__memcpy(&vec.y, &entry[0x10U], sizeof(vec.y));
        vec.z = 0.0f;
        CRT__memcpy(&vec.w, &entry[0x1CU], sizeof(vec.w));
        CRT__memcpy(cursor->write_ptr, &vec, sizeof(vec));
        cursor->write_ptr += 2;
    }
}

void EnbVmd_EmitEnvLightMatrixPacket(
    EnbVmdCtrlObject *ctrl,
    EnbRenderContext *render_ctx,
    EnbGifStreamCursor *cursor,
    const EnbVmdData *vmd_data,
    const void *model_mat) {
    EnbVec4f ambient_out;
    const EnbVmdHeader *hdr = vmd_data->header;
    u32 sub_mode = 0U;
    EnbVec4f dir_rows[3];
    EnbVec4f spec_dirs[4];
    EnbVec4f light_colors[4];
    EnbVec4f light_specs[4];
    EnbVec4f half_rows[4];
    EnbVec4f obj_center = { 0.0f, 0.0f, 0.0f, 1.0f };

    ambient_out = render_ctx->ambient_vec;
    CRT__memset(dir_rows, 0, sizeof(dir_rows));
    CRT__memset(spec_dirs, 0, sizeof(spec_dirs));
    CRT__memset(light_colors, 0, sizeof(light_colors));
    CRT__memset(light_specs, 0, sizeof(light_specs));
    CRT__memset(half_rows, 0, sizeof(half_rows));

    if (hdr->model_magic_ptr != NULL) {
        sub_mode = *hdr->model_magic_ptr;
    }

    if (sub_mode == 1U || sub_mode == 2U) {
        const void *hdr_raw = hdr;
        const u8 *hdr_bytes = hdr_raw;
        s16 light_cnt_s16 = 0;
        s32 light_cnt;

        CRT__memcpy(&light_cnt_s16, &hdr_bytes[0x2CU], sizeof(light_cnt_s16));
        light_cnt = (s32)light_cnt_s16;
        if (light_cnt > 0) {
            const void *light_arr_raw = NULL;
            const u8 *light_arr_base = NULL;
            const u8 *light_arr_bytes;
            s32 i;

            enb_vmd_push_vif_cnt_hi(
                cursor,
                (u32)light_cnt,
                0x6C000000U | (((u32)light_cnt) << 16) | ctrl->vu1.vu1_material_addr);

            light_arr_raw = render_ctx->light_array;
            light_arr_bytes = light_arr_raw;
            CRT__memcpy(&light_arr_base, light_arr_bytes, sizeof(light_arr_base));

            for (i = 0; i < light_cnt; i++) {
                const u8 *l_entry = &light_arr_base[i * 0x50];
                f32 intensity = 0.0f;
                f32 amb_00 = 0.0f;
                f32 amb_04 = 0.0f;
                f32 amb_08 = 0.0f;

                CRT__memcpy(cursor->write_ptr, &l_entry[0x10U], 0x10U);
                cursor->write_ptr += 2;

                CRT__memcpy(&intensity, &l_entry[0x44U], sizeof(intensity));
                amb_00 = render_ctx->ambient_vec.x;
                amb_04 = render_ctx->ambient_vec.y;
                amb_08 = render_ctx->ambient_vec.z;
                ambient_out.x -= amb_00 * intensity;
                ambient_out.y -= amb_04 * intensity;
                ambient_out.z -= amb_08 * intensity;
                if (ambient_out.x < 0.0f) {
                    ambient_out.x = 0.0f;
                }
                if (ambient_out.y < 0.0f) {
                    ambient_out.y = 0.0f;
                }
                if (ambient_out.z < 0.0f) {
                    ambient_out.z = 0.0f;
                }
            }
        }
    } else if (sub_mode == 3U || sub_mode == 4U || sub_mode == 6U || sub_mode == 7U || sub_mode == 10U) {
        void *light_mgr_raw = NULL;
        const s16 *packed_center;
        const void *hdr_raw = hdr;
        const u8 *hdr_bytes = hdr_raw;
        EnbVec3f scaled_center;
        EnbVec4f world_center;
        EnbMat44 world_mat;
        EnbMat44 view_mat;
        s16 bound_half_06 = 0;
        f32 render_scale_04 = 0.0f;
        f32 proj_radius;
        const void *light_ptrs_raw = NULL;
        const u8 *const *light_ptrs;
        s32 i;

        light_mgr_raw = render_ctx->render_target;
        packed_center = enb_vmd_const_ptr_add(hdr, 0x30);
        EnbVmd_ScalePackedVec3i(vmd_data, &scaled_center, packed_center);

        obj_center.x = scaled_center.x;
        obj_center.y = scaled_center.y;
        obj_center.z = scaled_center.z;
        obj_center.w = 1.0f;
        CRT__memcpy(&world_mat, model_mat, sizeof(world_mat));
        enb_vmd_transform_mat44_vec4_out(&obj_center, &world_mat, &obj_center);

        world_center.x = obj_center.x;
        world_center.y = obj_center.y;
        world_center.z = obj_center.z;
        world_center.w = 1.0f;

        render_scale_04 = render_ctx->render_scale_04;
        CRT__memcpy(&bound_half_06, &hdr_bytes[0x06U], sizeof(bound_half_06));
        proj_radius = EnbBits_U32ToF32(0x3F36DB6EU) * (f32)bound_half_06 * render_scale_04;
        light_ptrs_raw = EnbShadow_ProjectPassVolume(
            light_mgr_raw,
            &world_center,
            &render_ctx->proj_matrix,
            proj_radius);
        light_ptrs = light_ptrs_raw;

        for (i = 0; i < 4; i++) {
            const u8 *light_entry = (light_ptrs != NULL) ? light_ptrs[i] : NULL;
            f32 lx = 0.0f;
            f32 ly = 0.0f;
            f32 lz = 0.0f;
            f32 cx = 0.0f;
            f32 cy = 0.0f;
            f32 cz = 0.0f;
            f32 sx = 0.0f;
            f32 sy = 0.0f;
            f32 sz = 0.0f;
            const u8 *att_target = NULL;

            if (light_entry == NULL) {
                break;
            }
            CRT__memcpy(&lx, &light_entry[0x10U], sizeof(lx));
            CRT__memcpy(&ly, &light_entry[0x14U], sizeof(ly));
            CRT__memcpy(&lz, &light_entry[0x18U], sizeof(lz));
            (&dir_rows[0].x)[i] = lx;
            (&dir_rows[1].x)[i] = ly;
            (&dir_rows[2].x)[i] = lz;

            spec_dirs[i].x = lx;
            spec_dirs[i].y = ly;
            spec_dirs[i].z = lz;
            spec_dirs[i].w = (gEnbVmd_EnableSpecLighting != 0) ? 1.0f : 0.0f;

            CRT__memcpy(&cx, &light_entry[0x20U], sizeof(cx));
            CRT__memcpy(&cy, &light_entry[0x24U], sizeof(cy));
            CRT__memcpy(&cz, &light_entry[0x28U], sizeof(cz));
            light_colors[i].x = cx;
            light_colors[i].y = cy;
            light_colors[i].z = cz;
            light_colors[i].w = 0.0f;

            CRT__memcpy(&sx, &light_entry[0x30U], sizeof(sx));
            CRT__memcpy(&sy, &light_entry[0x34U], sizeof(sy));
            CRT__memcpy(&sz, &light_entry[0x38U], sizeof(sz));
            light_specs[i].x = sx;
            light_specs[i].y = sy;
            light_specs[i].z = sz;
            light_specs[i].w = 0.0f;

            CRT__memcpy(&att_target, &light_entry[0x40U], sizeof(att_target));
            if (att_target != NULL) {
                f32 att = 0.0f;
                f32 amb_00 = 0.0f;
                f32 amb_04 = 0.0f;
                f32 amb_08 = 0.0f;

                CRT__memcpy(&att, &att_target[0x44U], sizeof(att));
                amb_00 = render_ctx->ambient_vec.x;
                amb_04 = render_ctx->ambient_vec.y;
                amb_08 = render_ctx->ambient_vec.z;
                ambient_out.x -= amb_00 * att;
                ambient_out.y -= amb_04 * att;
                ambient_out.z -= amb_08 * att;
                if (ambient_out.x < 0.0f) {
                    ambient_out.x = 0.0f;
                }
                if (ambient_out.y < 0.0f) {
                    ambient_out.y = 0.0f;
                }
                if (ambient_out.z < 0.0f) {
                    ambient_out.z = 0.0f;
                }
            }
        }

        if (gEnbVmd_EnableSpecLighting < 2) {
            EnbVec4f view_pos;
            s32 j;

            CRT__memcpy(&view_mat, &render_ctx->proj_matrix, sizeof(view_mat));
            for (j = 0; j < 4; j++) {
                f32 dx;
                f32 dy;
                f32 dz;
                f32 hx;
                f32 hy;
                f32 hz;

                if (light_ptrs == NULL || light_ptrs[j] == NULL) {
                    break;
                }
                enb_vmd_transform_mat44_vec4_out(&view_pos, &view_mat, &obj_center);
                dx = view_pos.x;
                dy = view_pos.y;
                dz = view_pos.z;
                enb_vmd_normalize_vec3(&dx, &dy, &dz);

                hx = (&dir_rows[0].x)[j] - dx;
                hy = (&dir_rows[1].x)[j] - dy;
                hz = (&dir_rows[2].x)[j] - dz;
                enb_vmd_normalize_vec3(&hx, &hy, &hz);

                (&half_rows[0].x)[j] = hx;
                (&half_rows[1].x)[j] = hy;
                (&half_rows[2].x)[j] = hz;
                (&half_rows[3].x)[j] = 1.0f;
            }
            enb_vmd_push_vif_cnt_hi(cursor, 0xFU, 0x6C0F0000U | ctrl->vu1.addr_5c);
            CRT__memcpy(cursor->write_ptr, dir_rows, sizeof(dir_rows));
            cursor->write_ptr += 6;
            CRT__memcpy(cursor->write_ptr, half_rows, sizeof(half_rows));
            cursor->write_ptr += 8;
        } else {
            enb_vmd_push_vif_cnt_hi(cursor, 0xFU, 0x6C0F0000U | ctrl->vu1.addr_5c);
            CRT__memcpy(cursor->write_ptr, dir_rows, sizeof(dir_rows));
            cursor->write_ptr += 6;
            CRT__memcpy(cursor->write_ptr, spec_dirs, sizeof(spec_dirs));
            cursor->write_ptr += 8;
        }

        CRT__memcpy(cursor->write_ptr, light_colors, sizeof(light_colors));
        cursor->write_ptr += 8;
        CRT__memcpy(cursor->write_ptr, light_specs, sizeof(light_specs));
        cursor->write_ptr += 8;

        {
            void *snap_raw = &gEnbVmd_DebugLightSnapshot;
            sceVu0CopyMatrix(EnbPtr_AdvanceBytes(snap_raw, 0x20), dir_rows);
            sceVu0CopyMatrix(EnbPtr_AdvanceBytes(snap_raw, 0x60), spec_dirs);
            sceVu0CopyMatrix(EnbPtr_AdvanceBytes(snap_raw, 0xA0), light_colors);
            sceVu0CopyMatrix(EnbPtr_AdvanceBytes(snap_raw, 0xE0), light_specs);
            CRT__memcpy(EnbPtr_AdvanceBytes(snap_raw, 0x120), &ambient_out, sizeof(ambient_out));
        }
    }

    if (sub_mode == 7U && gEnbScene_DefaultEnvRootPtr != NULL) {
        const void *env_root_raw = gEnbScene_DefaultEnvRootPtr;
        const u8 *env_root_bytes = env_root_raw;
        const u8 *env_ctrl = NULL;
        const u8 *amb_cfg = NULL;
        s32 amb_6c = 0;
        f32 amb_add;

        CRT__memcpy(&env_ctrl, &env_root_bytes[0x04U], sizeof(env_ctrl));
        if (env_ctrl != NULL) {
            CRT__memcpy(&amb_cfg, &env_ctrl[0x24U], sizeof(amb_cfg));
            if (amb_cfg != NULL) {
                CRT__memcpy(&amb_6c, &amb_cfg[0x6CU], sizeof(amb_6c));
                amb_add = (f32)amb_6c / 255.0f;
                ambient_out.x += amb_add;
                ambient_out.y += amb_add;
                ambient_out.z += amb_add;
            }
        }
    }

    enb_vmd_push_vif_cnt_hi(cursor, 1U, 0x6C010000U | ctrl->vu1.addr_70);
    CRT__memcpy(cursor->write_ptr, &ambient_out, sizeof(ambient_out));
    cursor->write_ptr += 2;
}

void EnbVmd_EmitRenderModeFlag(
    EnbVmdCtrlObject *ctrl,
    EnbRenderContext *render_ctx,
    EnbGifStreamCursor *cursor,
    const void *unused_arg0,
    const void *unused_arg1,
    u8 mode_flag) {
    u32 tex_all = (u32)gEnbVmd_EnableTexTransferAll;
    u32 *dst_words;
    void *dst_raw;

    (void)render_ctx;
    (void)unused_arg0;
    (void)unused_arg1;
    enb_vmd_push_qword(
        cursor,
        0x10000000ULL | (u64)tex_all,
        ((u64)((ctrl->vu1.addr_14 | 0x4000U) | (tex_all << 16) | 0x6C000000U)) << 32);

    dst_raw = cursor->write_ptr;
    dst_words = dst_raw;
    dst_words[0] = (mode_flag == 1U) ? 3U : 2U;
    dst_words[1] = 0U;
    dst_words[2] = 0U;
    dst_words[3] = 0U;
    cursor->write_ptr += 2;
}

void EnbVmd_EmitTexClampRegister(
    EnbVmdCtrlObject *ctrl,
    EnbRenderContext *render_ctx,
    EnbGifStreamCursor *cursor) {
    u64 texclamp_val = enb_vmd_pack_texclamp_reg(render_ctx);

    (void)ctrl;
    enb_vmd_push_qword(cursor, 0x10000002ULL, 0x50000002ULL << 32);
    enb_vmd_push_qword(cursor, 0x1000000000008001ULL, 0xEULL);
    enb_vmd_push_u64(cursor, texclamp_val);
    enb_vmd_push_u64(cursor, 0x4CULL);
}

void EnbVmd_EndDrawNoop(void) {
}

void EnbVmd_EmitViewportClipPlanes(
    EnbVmdCtrlObject *ctrl,
    EnbRenderContext *render_ctx,
    EnbGifStreamCursor *cursor) {
    u64 texclamp_base = enb_vmd_pack_texclamp_reg(render_ctx);
    f32 clip_rect[4];
    EnbVec4f clip_vec;

    enb_vmd_emit_texclamp_vif(cursor, ctrl->vu1.addr_18, texclamp_base);
    enb_vmd_emit_texclamp_vif(
        cursor,
        ctrl->vu1.addr_1c,
        texclamp_base | 0x00FFFFFF00000000ULL);
    enb_vmd_emit_texclamp_vif(
        cursor,
        ctrl->vu1.addr_20,
        texclamp_base | 0xFF00000000000000ULL);

    CRT__memcpy(clip_rect, render_ctx->clip_rect, sizeof(clip_rect));
    if (ctrl->dry_run_flag == 1U) {
        enb_vmd_emit_clip_pair(clip_rect[2], clip_rect[3], &clip_vec.x, &clip_vec.y);
        enb_vmd_emit_clip_pair(clip_rect[0], clip_rect[1], &clip_vec.z, &clip_vec.w);
    } else {
        clip_vec.x = 0.0f;
        clip_vec.y = 0.0f;
        clip_vec.z = 0.0f;
        clip_vec.w = 0.0f;
    }

    enb_vmd_push_vif_cnt_hi(cursor, 1U, 0x6C010000U | ctrl->vu1.addr_24);
    CRT__memcpy(cursor->write_ptr, &clip_vec, sizeof(clip_vec));
    cursor->write_ptr += 2;
}

void EnbVmd_EmitTexGroupDmaCall(
    EnbVmdCtrlObject *ctrl,
    EnbRenderContext *render_ctx,
    EnbGifStreamCursor *cursor,
    u8 pass_slot) {
    (void)render_ctx;
    if (gEnbVmd_EnableTexTransferAllFlag == 0) {
        return;
    }
    if ((ctrl->render_flags & 0x4000U) != 0U) {
        return;
    }

    if (pass_slot == 2U) {
        enb_vmd_push_dma_call(cursor, ctrl->render_state_20);
        gEnbVmd_LastUploadedTexGroup = (s32)ctrl->render_state_20;
    } else {
        const void *ctrl_raw = ctrl;
        const u8 *ctrl_bytes = ctrl_raw;
        u32 slot_addr = 0U;

        CRT__memcpy(&slot_addr, &ctrl_bytes[0x24U + ((u32)pass_slot << 2)], sizeof(slot_addr));
        if ((s32)slot_addr != gEnbVmd_LastUploadedTexGroup) {
            enb_vmd_push_dma_call(cursor, slot_addr);
            gEnbVmd_LastUploadedTexGroup = (s32)slot_addr;
        }
    }
}
