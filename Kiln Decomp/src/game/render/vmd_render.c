/* VMD map/alt rendering passes, fog span VIF packets, HUD texture overrides, and dry-run sizing. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif
#include "game_protos.h"
#include "render/vmd_render.h"

static void enb_vmd_push_qword(EnbGifStreamCursor *cursor, u64 low, u64 high) {
    u64 *wp = cursor->write_ptr;

    wp[0] = low;
    wp[1] = high;
    cursor->write_ptr = wp + 2;
}

static void enb_vmd_push_u64(EnbGifStreamCursor *cursor, u64 val) {
    u64 *wp = cursor->write_ptr;

    wp[0] = val;
    cursor->write_ptr = wp + 1;
}

static void enb_vmd_push_vec4f(EnbGifStreamCursor *cursor, const EnbVec4f *vec) {
    void *raw_dst = cursor->write_ptr;
    EnbVec4f *dst = raw_dst;

    *dst = *vec;
    cursor->write_ptr += 2;
}

static void enb_vmd_push_dma_call(EnbGifStreamCursor *cursor, s32 table_idx, u8 mode_val) {
    u64 addr = (u64)gEnbVmd_DmaMicroprogramTable[table_idx];

    enb_vmd_push_qword(cursor, (addr << 32) | 0x50000000ULL, 0ULL);
    *gEnbVmd_ActiveDmaModePtr = mode_val;
}

static void enb_vmd_push_vif_cnt(EnbGifStreamCursor *cursor, u32 qwc, u32 vu1_addr, u8 use_direct) {
    u64 dma_cnt = 0x10000000ULL | (u64)qwc;
    u32 vif_cmd;

    if (use_direct == 0U) {
        vif_cmd = 0x6C00C000U | ((qwc & 0xFFU) << 16) | (vu1_addr & 0x3FFFU);
    } else {
        vif_cmd = 0x50000000U | (qwc & 0xFFFFU);
    }
    enb_vmd_push_qword(cursor, dma_cnt, (u64)vif_cmd << 32);
}

static s32 enb_vmd_calc_packet_size_with_vtable(
    void *model_pos,
    void *render_opts,
    const void *target_vtable) {
    EnbHeapScopeGuard outer_guard;
    EnbHeapScopeGuard inner_guard;
    EnbVmdDryRunObject dry_obj;
    const EnbVmdVtable *vt;
    s32 pkt_size = 0;

    EnbHeapScopeGuard_Init(&outer_guard, 4, 1);
    dry_obj.vtable = kEnbVmdTempObject_Vtable;
    dry_obj.start_addr = 0U;
    dry_obj.end_addr = 0U;
    dry_obj.reserved_14 = 0U;
    dry_obj.owned_18 = 0U;
    dry_obj.reserved_2c = 0U;
    dry_obj.reserved_30 = 0U;
    dry_obj.owned_34 = 0U;
    dry_obj.scratch_buf_38.vtable = NULL;
    dry_obj.scratch_buf_38.data = NULL;
    dry_obj.scratch_buf_38.size = 0U;
    dry_obj.scratch_buf_38.owned = 0U;
    dry_obj.reserved_48 = 0U;
    dry_obj.reserved_4c = 0U;
    dry_obj.owned_50 = 0U;
    EnbVmd_InitDefaultRenderOpts(dry_obj.render_opts);
    dry_obj.dry_run_flag = 1U;

    vt = dry_obj.vtable;
    vt->apply_bone_matrix(&dry_obj, NULL, NULL);

    EnbHeapScopeGuard_Init(&inner_guard, 4, 1);
    dry_obj.vtable = target_vtable;
    if (EnbVmd_BuildGifPacketDryRun(&dry_obj, model_pos, render_opts, 0x80000) != 0) {
        s32 diff = (s32)dry_obj.end_addr - (s32)dry_obj.start_addr;
        pkt_size = (diff >= 0) ? (diff >> 4) << 4 : ((diff + 15) >> 4) << 4;
    }

    EnbHeapScopeGuard_Destroy(&inner_guard, -1);
    dry_obj.vtable = target_vtable;
    EnbVmdObject_Destroy(&dry_obj, 0);
    EnbHeapScopeGuard_Destroy(&outer_guard, -1);
    return pkt_size;
}

static EnbRenderPassEnv *enb_vmd_get_active_pass(EnbRenderContext *ctx, s32 *out_hud_slot) {
    EnbRenderTarget *rt = ctx->render_target;
    s32 idx;

    if (rt->force_primary_only != 0U) {
        idx = 0;
    } else {
        idx = (rt->primary_active != 0U) ? 1 : 0;
    }
    *out_hud_slot = idx;
    return &rt->passes[idx];
}

static void enb_vmd_transform_bones_if_enabled(EnbVmdObject *obj, EnbRenderContext *ctx) {
    EnbVmdHeader *hdr = obj->vmd_data->header;
    s32 i;

    if (gEnbVmd_UseBatchPassFlag == 0) {
        return;
    }
    for (i = 0; i < hdr->bone_count; i++) {
        EnbMat44 *dst_mat = obj->bone_matrices[i];
        void *bone_ptr = EnbPtr_AdvanceBytes(hdr->bones, i * 0x40);
        u32 mat_arg[18];

        mat_arg[0] = (u32)(uptr)dst_mat;
        mat_arg[1] = (u32)(uptr)dst_mat;
        mat_arg[2] = 0xFFFFFFF0U;
        mat_arg[3] = 0U;
        obj->vtable->apply_bone_matrix(obj, mat_arg, bone_ptr);
    }
    (void)ctx;
}

static void enb_vmd_emit_fog_env_packets(
    EnbVmdObject *obj,
    EnbRenderContext *ctx,
    EnbRenderPassEnv *pass) {
    EnbGifStreamCursor *cursor = ctx->gif_cursor;
    EnbSpanController *span = &pass->fog_span;
    void *pass_raw = pass;
    EnbRenderPassEnvRegs *pass_regs = pass_raw;
    EnbVec4f vec;
    u32 fog_flag_words[4];
    u32 flag_mask;
    EnbVmdHeader *hdr = obj->vmd_data->header;

    enb_vmd_push_vif_cnt(cursor, 1U, obj->vu1_fog_near_addr, 0U);
    vec.x = EnbSpanCtrl_GetFirstEndOverRange(span);
    vec.y = EnbSpanCtrl_GetFirstInvRange(span);
    vec.z = EnbSpanCtrl_GetFirstRatioStartToRange(span);
    vec.w = EnbSpanCtrl_GetActiveScalar(span);
    enb_vmd_push_vec4f(cursor, &vec);

    enb_vmd_push_vif_cnt(cursor, 4U, obj->vu1_fog_mat_addr, 0U);
    sceVu0CopyMatrix(cursor->write_ptr, span);
    cursor->write_ptr += 8;

    enb_vmd_push_vif_cnt(cursor, 1U, obj->vu1_fog_color_addr, 0U);
    vec.x = pass_regs->fog_rgb[0];
    vec.y = pass_regs->fog_rgb[1];
    vec.z = pass_regs->fog_rgb[2];
    vec.w = 1.0f;
    enb_vmd_push_vec4f(cursor, &vec);

    enb_vmd_push_vif_cnt(cursor, 1U, obj->vu1_fog_far_addr, 0U);
    vec.x = EnbSpanCtrl_GetUnitScale();
    vec.y = EnbSpanCtrl_GetSpanSecondaryA(span);
    vec.z = EnbSpanCtrl_GetSpanSecondaryB(span);
    vec.w = (span->is_active != 0U) ? (pass_regs->fog_light_params[0] * span->active_scalar) : 0.0f;
    enb_vmd_push_vec4f(cursor, &vec);

    enb_vmd_push_vif_cnt(cursor, 2U, obj->vu1_fog_light_addr, 0U);
    vec.x = pass_regs->fog_light_params[1];
    vec.y = pass_regs->fog_light_params[2];
    vec.z = pass_regs->fog_light_params[3];
    vec.w = (span->is_active != 0U) ? (pass_regs->fog_light_params[4] * span->active_scalar) : 0.0f;
    enb_vmd_push_vec4f(cursor, &vec);
    vec.x = 0.0f;
    vec.y = 0.0f;
    vec.z = 0.0f;
    vec.w = 0.0f;
    enb_vmd_push_vec4f(cursor, &vec);

    flag_mask = ((pass->pass_flags & 2U) != 0U && span->is_active != 0U) ? 7U : 1U;
    if (hdr->bones != NULL && gEnbVmd_EnableFogProjScale != 0) {
        EnbMaterialBlendData *env_ref = hdr->bones;
        if (env_ref->env_mat_10 != NULL) {
            flag_mask |= 8U;
        }
    }
    enb_vmd_push_vif_cnt(cursor, 1U, obj->vu1_fog_flags_addr, 0U);
    fog_flag_words[0] = flag_mask;
    fog_flag_words[1] = 0U;
    fog_flag_words[2] = 0U;
    fog_flag_words[3] = 0U;
    CRT__memcpy(&vec, fog_flag_words, sizeof(vec));
    enb_vmd_push_vec4f(cursor, &vec);

    enb_vmd_push_vif_cnt(cursor, 3U, obj->vu1_env_vecs_addr, 0U);
    enb_vmd_push_vec4f(cursor, &pass_regs->env_vec0);
    enb_vmd_push_vec4f(cursor, &pass_regs->env_vec1);
    vec.x = span->axis_vec.x;
    vec.y = span->axis_vec.y;
    vec.z = span->axis_vec.z;
    vec.w = 1.0f;
    enb_vmd_push_vec4f(cursor, &vec);

    enb_vmd_push_vif_cnt(cursor, 1U, obj->vu1_fog_proj_addr, 0U);
    vec.x = (f32)ctx->fog_origin_i[0];
    vec.y = (f32)ctx->fog_origin_i[1];
    vec.z = (f32)ctx->fog_origin_i[2];
    vec.w = EnbRender_CalcFogProjScale(ctx);
    enb_vmd_push_vec4f(cursor, &vec);
}

static void enb_vmd_select_map_program(
    EnbVmdObject *obj,
    EnbGifStreamCursor *cursor,
    s32 check_v2_first) {
    EnbVmdHeader *hdr = obj->vmd_data->header;
    u32 magic = hdr->model_magic;
    u32 sub_tag = (hdr->model_magic_ptr != NULL) ? *hdr->model_magic_ptr : 0U;

    if (magic == ENB_VMD_MODEL_MAGIC_V3 || magic == ENB_VMD_MODEL_MAGIC_V2 || magic == ENB_VMD_MODEL_MAGIC_V1) {
        if (magic == ENB_VMD_MODEL_MAGIC_V1 && sub_tag == 6U) {
            enb_vmd_push_dma_call(cursor, 3, 3U);
        } else if ((magic == ENB_VMD_MODEL_MAGIC_V1 && sub_tag == 3U) || magic == 0x0000000AU) {
            if (gEnbVmd_EnableSpecLighting < 2) {
                enb_vmd_push_dma_call(cursor, 2, 2U);
            }
        } else if (sub_tag == 1U) {
            enb_vmd_push_dma_call(cursor, 0, 0U);
        } else if (sub_tag == 2U) {
            enb_vmd_push_dma_call(cursor, 1, 1U);
        }
    } else if (check_v2_first != 0 && sub_tag == 2U) {
        enb_vmd_push_dma_call(cursor, 1, 1U);
    }
}

static u64 enb_vmd_pack_gs_alpha(const EnbVmdDrawMaterial *mat) {
    u64 base = mat->gs_alpha_64;
    u32 low_byte = (u32)(base & 0xFFU);
    u32 a = low_byte & 3U;
    u32 b = (low_byte >> 2) & 3U;
    u32 c = (low_byte >> 4) & 3U;
    s32 fix = (s32)(((f32)mat->blend_alpha_byte / 100.0f) * 128.0f);
    u64 packed_low = (u64)(a | (b << 2) | (c << 6) | 0x20U);

    return packed_low | ((u64)(u32)fix << 32);
}

static void enb_vmd_emit_gs_tex_regs(
    EnbGifStreamCursor *cursor,
    const EnbSceneResourceEntry *tex_slot,
    u64 tex0_val,
    u64 test1_val,
    u64 alpha1_val,
    u64 clamp1_val,
    u64 fba1_val,
    u64 zbuf_or_prim_reg,
    u64 zbuf_or_prim_val) {
    enb_vmd_push_u64(cursor, 0ULL);
    enb_vmd_push_u64(cursor, 0x3FULL);
    enb_vmd_push_u64(cursor, tex_slot->tex1_or_pal_reg);
    enb_vmd_push_u64(cursor, 0x14ULL);
    enb_vmd_push_u64(cursor, tex0_val);
    enb_vmd_push_u64(cursor, 0x06ULL);
    enb_vmd_push_u64(cursor, alpha1_val);
    enb_vmd_push_u64(cursor, 0x42ULL);
    enb_vmd_push_u64(cursor, test1_val);
    enb_vmd_push_u64(cursor, 0x47ULL);
    enb_vmd_push_u64(cursor, clamp1_val);
    enb_vmd_push_u64(cursor, 0x08ULL);
    enb_vmd_push_u64(cursor, fba1_val);
    enb_vmd_push_u64(cursor, 0x4AULL);
    enb_vmd_push_u64(cursor, zbuf_or_prim_val);
    enb_vmd_push_u64(cursor, zbuf_or_prim_reg);
}

static s32 enb_vmd_is_hud_texture(const char *tex_name, const EnbSceneResourceEntry *tex_slot) {
    if (strcmp(tex_name, gEnbVmd_HudTexName_Monitor) == 0 ||
        strcmp(tex_name, gEnbVmd_HudTexName_Heart) == 0 ||
        strcmp(tex_name, gEnbVmd_HudTexName_Battery) == 0 ||
        strcmp(tex_slot->name, gEnbVmd_HudTexName_Flash) == 0 ||
        strcmp(tex_name, gEnbVmd_HudTexName_EventSfx) == 0) {
        return 1;
    }
    return 0;
}

static void enb_vmd_apply_hud_tex0_override(const char *tex_name, EnbSceneResourceEntry *tex_slot) {
    if (strcmp(tex_name, gEnbVmd_HudTexName_Monitor) == 0) {
        CRT__memcpy(&tex_slot->tex0_reg, &kEnbVmd_HudTex0_Monitor, sizeof(u64));
    } else if (strcmp(tex_name, gEnbVmd_HudTexName_Heart) == 0) {
        CRT__memcpy(&tex_slot->tex0_reg, &kEnbVmd_HudTex0_Heart, sizeof(u64));
    } else if (strcmp(tex_name, gEnbVmd_HudTexName_Battery) == 0) {
        CRT__memcpy(&tex_slot->tex0_reg, &kEnbVmd_HudTex0_Battery, sizeof(u64));
    } else if (strcmp(tex_slot->name, gEnbVmd_HudTexName_Flash) == 0) {
        CRT__memcpy(&tex_slot->tex0_reg, &kEnbVmd_HudTex0_Flash, sizeof(u64));
    } else if (strcmp(tex_name, gEnbVmd_HudTexName_EventSfx) == 0) {
        CRT__memcpy(&tex_slot->tex0_reg, &kEnbVmd_HudTex0_EventSfx, sizeof(u64));
    }
}

/* 0x001635F0 */
s32 EnbVmdObject_CalcPacketSize(EnbVmdObject *obj, void *model_pos, void *render_opts) {
    (void)obj;
    return enb_vmd_calc_packet_size_with_vtable(model_pos, render_opts, &kEnbVmdObject_Vtable);
}

/* 0x00163760 */
void EnbVmdMapObject_Render(
    EnbVmdObject *obj,
    EnbRenderContext *ctx,
    void *model_pos,
    void *render_opts) {
    s32 hud_slot = 0;
    EnbRenderPassEnv *pass = enb_vmd_get_active_pass(ctx, &hud_slot);
    EnbGifStreamCursor *cursor = ctx->gif_cursor;
    EnbVmdHeader *hdr;
    u32 pass_kind;

    if ((pass->pass_flags & 1U) == 0U) {
        return;
    }
    enb_vmd_transform_bones_if_enabled(obj, ctx);

    if (obj->vmd_data == NULL) {
        return;
    }
    hdr = obj->vmd_data->header;
    if (hdr->model_magic_ptr != NULL && *hdr->model_magic_ptr == 6U) {
        EnbVmd_SubmitHudOverlayTextures(gEnbScene_MapEnvSystemPtr->hud_env_base + 4, ctx, 1U);
    }

    enb_vmd_emit_fog_env_packets(obj, ctx, pass);
    enb_vmd_select_map_program(obj, cursor, 0);

    obj->vtable->begin_draw(obj, ctx, ctx->gif_cursor);
    pass_kind = obj->render_flags & 0xFFFU;
    if (pass_kind == 1U) {
        EnbVmd_EmitDrawBatches(obj, ctx, model_pos, render_opts, 1);
    } else if (pass_kind == 2U) {
        EnbVmd_EmitSplitBatches(obj, ctx, model_pos, render_opts, 0);
    }
    obj->vtable->end_draw(obj, ctx, ctx->gif_cursor);
}

/* 0x00164170 */
void EnbVmdMapObject_RenderShadowPass(
    EnbVmdObject *obj,
    EnbRenderContext *ctx,
    void *model_pos,
    void *render_opts,
    u32 shadow_arg0,
    u32 shadow_arg1,
    u32 shadow_arg2,
    u32 shadow_arg3) {
    s32 hud_slot = 0;
    EnbRenderPassEnv *pass = enb_vmd_get_active_pass(ctx, &hud_slot);
    EnbGifStreamCursor *cursor = ctx->gif_cursor;
    EnbVmdHeader *hdr;

    if ((pass->pass_flags & 1U) == 0U) {
        return;
    }
    enb_vmd_transform_bones_if_enabled(obj, ctx);

    if (obj->vmd_data == NULL) {
        return;
    }
    hdr = obj->vmd_data->header;
    if (hdr->model_magic_ptr == NULL || *hdr->model_magic_ptr != 6U) {
        EnbVmd_SubmitHudOverlayTextures(gEnbScene_MapEnvSystemPtr->hud_env_base + 4, ctx, 0U);
    }

    enb_vmd_emit_fog_env_packets(obj, ctx, pass);
    enb_vmd_select_map_program(obj, cursor, 1);

    obj->vtable->select_draw_mode(obj, ctx, model_pos, 1);
    EnbVmd_EmitMapBatches(
        obj,
        ctx,
        model_pos,
        render_opts,
        shadow_arg0,
        shadow_arg1,
        shadow_arg2,
        shadow_arg3);
}

/* 0x00164AD0 */
void EnbVmdMapObject_BindMaterialGsPacket(
    EnbVmdObject *obj,
    EnbGifStreamCursor *cursor,
    EnbVmdDrawMaterial *mat,
    u8 slot_tag,
    u8 prim_flag) {
    EnbVmdHeader *hdr = obj->vmd_data->header;
    EnbSceneResourceEntry *tex_slot = NULL;
    u32 qwc;
    u64 tex0_val;
    u64 alpha_val;
    u64 test_val;
    u64 fba_val;
    u64 prim_val;

    if (mat->tex_name_ptr == NULL) {
        return;
    }
    tex_slot = EnbSceneResourceDatabase_FindByStem(obj->tex_bank, *mat->tex_name_ptr, NULL);
    if (tex_slot == NULL && gEnbVmd_IgnoreMissingTexPrompt != 0U) {
        s32 confirm = EnbDebug_AssertPrompt(
            kEnbStr_EN3_Vmd_cpp,
            0x12CE,
            "%s\n%s\x82\xaa\x8c\xa9\x82\xc2\x82\xa9\x82\xe7\x82\xc8\x82\xa2\n",
            EnbStr_AdvanceBytes(hdr->bone_names, 0xD),
            *mat->tex_name_ptr);
        gEnbVmd_IgnoreMissingTexPrompt = ((u8)confirm != 0U) ? 1U : 0U;
    }

    qwc = (tex_slot != NULL) ? 8U : 0U;
    enb_vmd_push_vif_cnt(cursor, qwc + 1U, obj->vu1_tex_addr, prim_flag);
    enb_vmd_push_qword(cursor, (u64)qwc | ((u64)prim_flag << 15) | (0x10000000ULL << 32), 0x0EULL);
    if (tex_slot == NULL) {
        return;
    }

    tex0_val = (tex_slot->tex0_reg & ~(0xE1ULL << 56)) | (0x20ULL << 56);
    if (mat->blend_data != NULL && mat->blend_data->active_flag == 1) {
        alpha_val = mat->gs_alpha_64;
        test_val = 0x5000FULL;
    } else {
        alpha_val = enb_vmd_pack_gs_alpha(mat);
        test_val = 0x50000ULL;
    }
    if (gEnbVmd_FogOverrideFlag != 0U) {
        fba_val = (gEnbVmd_FogOverrideCount > 0) ? 1ULL : 0ULL;
    } else {
        fba_val = (mat->blend_data == NULL || mat->blend_data->fade_count == 0) ? 0ULL : 1ULL;
    }
    prim_val = 0x7CULL;
    if (mat->fade_disable_flag == 0U && (mat->blend_data == NULL || mat->blend_data->env_mat_10 == NULL)) {
        prim_val &= ~(0x20ULL);
    }
    enb_vmd_emit_gs_tex_regs(cursor, tex_slot, tex0_val, test_val, alpha_val, 0ULL, fba_val, 0ULL, prim_val);

    enb_vmd_push_vif_cnt(cursor, qwc + 1U, obj->vu1_tex_alt2_addr, prim_flag);
    enb_vmd_push_qword(cursor, (u64)qwc | ((u64)prim_flag << 15) | (0x10000000ULL << 32), 0x0EULL);
    if (hdr->model_magic_ptr != NULL && *hdr->model_magic_ptr == 3U) {
        tex0_val = (tex0_val & ~(0x7ULL << 34)) | (1ULL << 35);
    }
    enb_vmd_emit_gs_tex_regs(
        cursor,
        tex_slot,
        tex0_val,
        (mat->blend_data != NULL && mat->blend_data->active_flag == 1) ? 0x50011ULL : 0x5000CULL,
        (mat->blend_data != NULL && mat->blend_data->active_flag == 1) ? 0x58ULL : 0x68ULL,
        0x08ULL,
        fba_val,
        0x4CULL,
        0ULL);

    if (hdr->model_magic_ptr != NULL && *hdr->model_magic_ptr == 6U) {
        EnbSceneSlotRecord *hud_rec = EnbSceneSlotContainer_GetRecord(gEnbScene_DefaultEnvRootPtr, 0xC);
        void *hud_rec_raw = hud_rec;
        EnbSceneResourceEntry *hud_slot_ptr = hud_rec_raw;
        u32 hud_qwc = (hud_slot_ptr != NULL) ? 5U : 0U;

        enb_vmd_push_vif_cnt(cursor, hud_qwc + 1U, obj->vu1_tex_alt3_addr, prim_flag);
        enb_vmd_push_qword(cursor, (u64)hud_qwc | ((u64)prim_flag << 15) | (0x10000000ULL << 32), 0x0EULL);
        if (hud_slot_ptr != NULL) {
            u64 hud_tex0 = (hud_slot_ptr->tex0_reg & ~(0xE1ULL << 56)) | (0x20ULL << 56);
            enb_vmd_emit_gs_tex_regs(
                cursor,
                hud_slot_ptr,
                hud_tex0,
                0x50011ULL,
                0x48ULL,
                0x08ULL,
                0ULL,
                0ULL,
                prim_val);
        }
    }
    (void)slot_tag;
}

/* 0x00165840 */
void EnbVmdMapObject_BuildMeshMask(EnbVmdObject *obj, EnbRenderContext *ctx) {
    EnbGifStreamCursor *cursor = ctx->gif_cursor;
    EnbVmdHeader *hdr;
    EnbVmdDrawMaterial *mats;
    s32 mat_count;
    u32 seen_mask[4];
    s32 i;

    obj->render_state_20 = 0U;
    obj->render_state_24 = (u32)(uptr)cursor->write_ptr;

    if ((obj->render_flags & 0x4000U) != 0U) {
        enb_vmd_push_qword(cursor, 0x60000000ULL, 0ULL);
        obj->render_state_28 = (u32)(uptr)cursor->write_ptr;
        return;
    }

    hdr = obj->vmd_data->header;
    mats = hdr->bones;
    mat_count = hdr->bone_count;

    for (i = 0; i < 4; i++) {
        seen_mask[i] = 0U;
    }
    for (i = 0; i < mat_count; i++) {
        EnbVmdDrawMaterial *mat = &mats[i];
        s32 tex_idx = 0;
        EnbSceneResourceEntry *tex_slot;
        u32 word_idx;
        u32 bit_mask;

        if (mat->tex_name_ptr == NULL || *mat->tex_name_ptr == NULL) {
            continue;
        }
        tex_slot = EnbSceneResourceDatabase_FindByStem(obj->tex_bank, *mat->tex_name_ptr, &tex_idx);
        if (tex_slot == NULL) {
            continue;
        }
        word_idx = (u32)tex_idx >> 5;
        bit_mask = 1U << ((u32)tex_idx & 0x1FU);
        if ((seen_mask[word_idx] & bit_mask) == 0U) {
            seen_mask[word_idx] |= bit_mask;
            enb_vmd_apply_hud_tex0_override(*mat->tex_name_ptr, tex_slot);
            if (mat->fade_disable_flag == 0U) {
                EnbGsTex_UploadImageAndClut(cursor, &tex_slot->raw_data_ptr, 0U);
            }
        }
    }

    enb_vmd_push_qword(cursor, 0x60000000ULL, 0ULL);
    obj->render_state_28 = (u32)(uptr)cursor->write_ptr;

    for (i = 0; i < 4; i++) {
        seen_mask[i] = 0U;
    }
    for (i = 0; i < mat_count; i++) {
        EnbVmdDrawMaterial *mat = &mats[i];
        s32 tex_idx = 0;
        EnbSceneResourceEntry *tex_slot;

        if (mat->tex_name_ptr == NULL || *mat->tex_name_ptr == NULL) {
            continue;
        }
        tex_slot = EnbSceneResourceDatabase_FindByStem(obj->tex_bank, *mat->tex_name_ptr, &tex_idx);
        if (tex_slot != NULL &&
            enb_vmd_is_hud_texture(*mat->tex_name_ptr, tex_slot) != 0 &&
            mat->fade_disable_flag == 1U) {
            u32 word_idx = (u32)tex_idx >> 5;
            u32 bit_mask = 1U << ((u32)tex_idx & 0x1FU);
            if ((seen_mask[word_idx] & bit_mask) == 0U) {
                seen_mask[word_idx] |= bit_mask;
                EnbGsTex_UploadImageAndClut(cursor, &tex_slot->raw_data_ptr, 0U);
            }
        }
    }
    enb_vmd_push_qword(cursor, 0x60000000ULL, 0ULL);
}

/* 0x00165C40 */
s32 EnbVmdMapObject_CalcPacketSize(EnbVmdObject *obj, void *model_pos, void *render_opts) {
    (void)obj;
    return enb_vmd_calc_packet_size_with_vtable(model_pos, render_opts, &kEnbVmdMapObject_Vtable);
}

/* 0x00165DB0 */
void EnbVmdAltObject_Render(
    EnbVmdObject *obj,
    EnbRenderContext *ctx,
    void *model_pos,
    void *render_opts) {
    EnbGifStreamCursor *cursor = ctx->gif_cursor;
    EnbVmdHeader *hdr;
    u32 magic;
    u32 pass_kind;

    if (obj->vmd_data == NULL) {
        return;
    }
    hdr = obj->vmd_data->header;
    magic = hdr->model_magic;
    if (magic != ENB_VMD_MODEL_MAGIC_MAP &&
        magic != ENB_VMD_MODEL_MAGIC_V3 &&
        magic != ENB_VMD_MODEL_MAGIC_V2 &&
        magic != 0x060097A5U &&
        magic != ENB_VMD_MODEL_MAGIC_V1) {
        enb_vmd_push_dma_call(cursor, 10, 0x0AU);
    } else if (gEnbVmd_EnableAlphaSplit != 0) {
        obj->vtable->select_draw_mode(obj, ctx, model_pos, 2);
    }

    obj->vtable->begin_draw(obj, ctx, ctx->gif_cursor);
    pass_kind = obj->render_flags & 0xFFFU;
    if (pass_kind == 1U) {
        EnbVmd_EmitDrawBatches(obj, ctx, model_pos, render_opts, 0);
    } else if (pass_kind == 2U) {
        EnbVmd_EmitSplitBatches(obj, ctx, model_pos, render_opts, 0);
    }
    obj->vtable->end_draw(obj, ctx, ctx->gif_cursor);
}

/* 0x00165F80 */
s32 EnbVmdAltObject_CalcPacketSize(EnbVmdObject *obj, void *model_pos, void *render_opts) {
    (void)obj;
    return enb_vmd_calc_packet_size_with_vtable(model_pos, render_opts, &kEnbVmdAltObject_Vtable);
}
