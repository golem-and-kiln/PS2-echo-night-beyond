#include "render/shadow_map.h"
#include "game_protos.h"
#include "globals.h"
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

static s32 enb_shadow_div64_ceil(s32 width) {
    s32 rem = width & 0x3F;
    s32 q;

    if (width < 0 && rem != 0) {
        rem -= 0x40;
    }
    q = (width >= 0) ? (width >> 6) : ((width + 0x3F) >> 6);
    return q + ((rem != 0) ? 1 : 0);
}

static s32 enb_shadow_log2_ceil(s32 size) {
    s32 shift = 0;
    s32 pow2 = 1;

    while (pow2 < size) {
        pow2 <<= 1;
        shift += 1;
    }
    return shift;
}

static s32 enb_shadow_read_bss_s32(const u8 *buf) {
    s32 val = 0;

    CRT__memcpy(&val, buf, sizeof(val));
    return val;
}

static const char *enb_shadow_pass_ro_str(const u32 *tbl) {
    const void *raw = tbl;

    return raw;
}

static void enb_shadow_push_vif_cmd(EnbGifStreamCursor *cursor, u64 lo_word, u32 hi_word3) {
    u64 *wp = cursor->write_ptr;
    void *wp_raw = wp;
    u32 *words = wp_raw;

    wp[0] = lo_word;
    words[2] = 0U;
    words[3] = hi_word3;
    cursor->write_ptr = wp + 2;
}

static void enb_shadow_push_qword_u64(EnbGifStreamCursor *cursor, u64 lo_word, u64 hi_word) {
    u64 *wp = cursor->write_ptr;

    wp[0] = lo_word;
    wp[1] = hi_word;
    cursor->write_ptr = wp + 2;
}

static void enb_shadow_push_reg_pair(EnbGifStreamCursor *cursor, u64 val, u64 reg) {
    u64 *wp = cursor->write_ptr;

    wp[0] = val;
    wp[1] = reg;
    cursor->write_ptr = wp + 2;
}

static void enb_shadow_push_dma_cnt_ret(EnbGifStreamCursor *cursor, u16 qwc) {
    u32 ret_tag = 0U;
    u64 cnt_tag = 0ULL;
    void *cursor_raw = cursor;
    EnbPacketCursor *pkt_cursor = cursor_raw;

    DmaPacket_WriteRetTag(&ret_tag, qwc);
    DmaPacket_WriteCntTag(&cnt_tag, (u32)qwc);
    GifPacket_PushQuad(pkt_cursor, &ret_tag, &cnt_tag);
}

static u64 enb_shadow_pack_tex0_bytes(u64 base_tex0, u8 tcc_zero_tfx_one) {
    u8 bytes[8];

    CRT__memcpy(bytes, &base_tex0, sizeof(bytes));
    if (tcc_zero_tfx_one != 0U) {
        bytes[4] = (u8)((bytes[4] & 0xE3U) | 0x08U);
    }
    bytes[7] = (u8)((bytes[7] & 0x1FU) | 0x20U);
    CRT__memcpy(&base_tex0, bytes, sizeof(base_tex0));
    return base_tex0;
}

static void enb_shadow_push_tex_gif_slot(
    EnbGifStreamCursor *cursor,
    u32 vu1_tex_addr,
    u8 slot_tag,
    u8 prim_flag,
    s32 extra_regs) {
    u32 qwc_or_nloop = (u32)extra_regs + 1U;
    u64 gif_lo = (0x10000000ULL << 32) | ((u64)slot_tag << 15) | (u64)(u32)extra_regs;

    if (prim_flag == 0U) {
        u32 vif_cmd = (vu1_tex_addr | 0xC000U) | (0x6C000000U | (qwc_or_nloop << 16));

        enb_shadow_push_vif_cmd(cursor, 0x10000000ULL | (u64)qwc_or_nloop, vif_cmd);
    } else {
        enb_shadow_push_vif_cmd(cursor, 0x10000000ULL | (u64)qwc_or_nloop, 0x50000000U | (qwc_or_nloop & 0xFFFFU));
    }
    enb_shadow_push_qword_u64(cursor, gif_lo, 0xEULL);
}

static void enb_shadow_push_alpha_for_mat(EnbGifStreamCursor *cursor, const EnbVmdDrawMaterial *mat) {
    u64 alpha_reg = mat->gs_alpha_64;
    u8 bytes[8];

    CRT__memcpy(bytes, &alpha_reg, sizeof(bytes));
    if (bytes[4] >= 0xFAU) {
        enb_shadow_push_reg_pair(cursor, alpha_reg, 0x42ULL);
    } else {
        u32 abcd = (u32)(bytes[0] & 3U) | ((u32)((bytes[0] >> 2) & 3U) << 2) | 0x20U | ((u32)((bytes[0] >> 4) & 3U) << 6);
        f32 alpha_f = 128.0f * ((f32)mat->blend_alpha_byte / 100.0f);
        s32 fix_i = (s32)alpha_f;
        u64 packed = (u64)abcd | ((u64)(u32)fix_i << 32);

        enb_shadow_push_reg_pair(cursor, packed, 0x42ULL);
    }
}

static void enb_shadow_push_fba_and_prim_flags(
    EnbGifStreamCursor *cursor,
    const EnbVmdDrawMaterial *mat,
    u32 base_prim_flags) {
    u32 prim_flags = base_prim_flags;

    if (gEnbVmd_FogOverrideFlag != 0U) {
        enb_shadow_push_reg_pair(cursor, (gEnbVmd_ReflMapBlurFlag > 0) ? 1ULL : 0ULL, 0x4AULL);
    } else if (mat->blend_data == NULL || mat->blend_data->mat_vec_08 == NULL) {
        enb_shadow_push_reg_pair(cursor, 0ULL, 0x4AULL);
    } else {
        enb_shadow_push_reg_pair(cursor, 1ULL, 0x4AULL);
    }

    if (mat->fade_disable_flag != 0U) {
        prim_flags |= 0x40U;
    }
    if (mat->blend_data != NULL && mat->blend_data->env_mat_10 == NULL) {
        prim_flags &= (u32)(~0x20U);
    }
    enb_shadow_push_reg_pair(cursor, (u64)prim_flags, 0ULL);
}

/* 0x001D88F0 */
void EnbShadowVmd_EmitPrimGsTail(
    void *obj_raw,
    EnbGifStreamCursor *cursor,
    EnbVmdDrawMaterial *mat,
    u8 slot_tag,
    u8 prim_flag) {
    EnbVmdCtrlObject *ctrl = obj_raw;
    EnbVmdObject *obj = obj_raw;
    u64 gif_lo = (0x10000000ULL << 32) | ((u64)slot_tag << 15) | 0x4ULL;

    if (prim_flag == 0U) {
        enb_shadow_push_vif_cmd(cursor, 0x10000005ULL, (obj->vu1_tex_addr | 0xC000U) | 0x6C050000U);
    } else {
        enb_shadow_push_vif_cmd(cursor, 0x10000005ULL, 0x50000005U);
    }
    enb_shadow_push_qword_u64(cursor, gif_lo, 0xEULL);
    enb_shadow_push_reg_pair(cursor, 0x28ULL, 0x42ULL);
    enb_shadow_push_reg_pair(cursor, (mat->fade_disable_flag != 0U) ? 0x5000EULL : 0x50000ULL, 0x47ULL);
    enb_shadow_push_reg_pair(cursor, 0ULL, 0x4AULL);
    enb_shadow_push_reg_pair(cursor, 0xCULL, 0ULL);

    ctrl->vtable->emit_prim_gs_tail(ctrl, cursor, mat, slot_tag, prim_flag);
}

/* 0x001D8AA0 */
s32 EnbShadowVmd_CalcPacketSize(void *ctrl_raw, void *model_pos, void *render_opts, s32 max_bytes) {
    EnbVmdDryRunObject dry_obj;
    void *dry_raw = &dry_obj;
    EnbVmdCtrlObject *dry_ctrl = dry_raw;
    const void *base_vt = kEnbVmdAltMesh_Vtable;
    const void *vmd_temp_vt = kEnbVmdTempObject_Vtable;
    const void *buf_vt = kEnbPrintOwnedBufSub_Vtable;
    s32 size_bytes;

    (void)ctrl_raw;
    (void)max_bytes;

    CRT__memset(&dry_obj, 0, sizeof(dry_obj));
    dry_ctrl->vtable = vmd_temp_vt;
    dry_ctrl->scratch_buf_38.vtable = buf_vt;
    EnbVmd_InitDefaultRenderOpts(&dry_obj.render_opts[0]);
    dry_ctrl->dry_run_flag = 1U;
    if (dry_ctrl->vtable != NULL && dry_ctrl->vtable->reset_state != NULL) {
        dry_ctrl->vtable->reset_state(dry_ctrl);
    }
    dry_ctrl->vtable = base_vt;

    size_bytes = EnbVmd_CalcPacketSizeForCtrl(dry_ctrl, model_pos, render_opts);
    dry_ctrl->vtable = base_vt;
    EnbVmdObject_Destroy(dry_ctrl, 0);
    return size_bytes;
}

/* 0x001D8BC0 */
void EnbShadowVmd_PushTexSetup(const void *obj_raw, EnbGifStreamCursor *cursor) {
    s32 width = (s32)kEnbRoData_Table_525[0];
    s32 height = (s32)kEnbRoData_Table_526[0];
    s32 bw = enb_shadow_div64_ceil(width);
    s32 tw = enb_shadow_log2_ceil(width);
    s32 th = enb_shadow_log2_ceil(height);
    s32 psm = (s32)kEnbRoData_Table_527[0];
    s32 tbp0;
    s32 cbp;
    u64 tex0_val;

    (void)obj_raw;
    gEnbBss_Buffer_355 = bw;
    tbp0 = (s32)((u32)(psm << 11)) >> 6;
    cbp = gEnbBss_Buffer_354;

    enb_shadow_push_vif_cmd(cursor, 0x10000009ULL, kEnbRoData_Table_539[0] | 0x6C090000U);
    enb_shadow_push_qword_u64(cursor, 0x8008ULL | (0x10000009ULL << 32), 0xEULL);

    tex0_val = (u64)(u32)tbp0
        | ((u64)(u32)bw << 14)
        | ((u64)(u32)cbp << 20)
        | ((u64)(u32)tw << 26)
        | ((u64)(u32)th << 30)
        | ((u64)0xCULL << 32);

    enb_shadow_push_reg_pair(cursor, 0ULL, 0x3FULL);
    enb_shadow_push_reg_pair(cursor, 0x60ULL, 0x14ULL);
    enb_shadow_push_reg_pair(cursor, tex0_val, 0x06ULL);
    enb_shadow_push_reg_pair(cursor, (u64)0x80ULL << 32, 0x42ULL);
    enb_shadow_push_reg_pair(cursor, ((u64)(u32)gEnbVmd_ShadowId << 4) | 0x5000DULL, 0x47ULL);
    enb_shadow_push_reg_pair(cursor, 0x5ULL, 0x08ULL);
    enb_shadow_push_reg_pair(cursor, 0ULL, 0x4AULL);
    enb_shadow_push_reg_pair(cursor, 0x6CULL, 0ULL);

    enb_shadow_push_vif_cmd(cursor, 0x10000005ULL, kEnbRoData_Table_540[0] | 0x6C050000U);
    enb_shadow_push_qword_u64(cursor, 0x8004ULL | (0x10000005ULL << 32), 0xEULL);
    enb_shadow_push_reg_pair(cursor, 0xA1ULL | ((u64)0x80ULL << 32), 0x42ULL);
    enb_shadow_push_reg_pair(cursor, ((u64)(u32)gEnbVmd_ShadowId << 4) | 0x5000CULL, 0x47ULL);
    enb_shadow_push_reg_pair(
        cursor,
        (((u64)(u32)(width - 1) << 14) | 0xAULL) | ((u64)(u32)(height - 1) << 34),
        0x08ULL);
    enb_shadow_push_reg_pair(cursor, 0x7CULL, 0ULL);
}

/* 0x001D9000 */
void EnbShadowVmd_DrawCaster(
    void *obj_raw,
    EnbRenderContext *render_ctx,
    void *bone_mats,
    s32 mat_count) {
    EnbVmdCtrlObject *ctrl = obj_raw;
    EnbVmdObject *obj = obj_raw;
    EnbRenderTarget *rt = render_ctx->render_target;
    EnbRenderPassEnv *pass = &rt->passes[0];
    EnbSpanController *span = &pass->fog_span;
    void *pass_raw = pass;
    EnbRenderPassEnvRegs *pass_regs = pass_raw;
    EnbGifStreamCursor *cursor;
    EnbVec4f vec;
    u32 model_magic;
    s32 pass_mode;
    u32 *wp_words;
    void *wp_raw;
    s32 width = (s32)kEnbRoData_Table_525[0];
    s32 height = (s32)kEnbRoData_Table_526[0];
    s32 tw;
    s32 th;
    f32 z_range;
    u32 fog_flag;

    if (obj->vmd_data == NULL || (pass->pass_flags & 1U) == 0U) {
        return;
    }

    if (gEnbVmd_UseBatchPassFlag != 0) {
        EnbVmd_EmitBoneTransformVectors(ctrl, render_ctx->gif_cursor);
    }

    cursor = render_ctx->gif_cursor;
    enb_shadow_push_vif_cmd(cursor, 0x10000001ULL, obj->vu1_fog_near_addr | 0x6C010000U);
    vec.x = EnbSpanCtrl_GetFirstEndOverRange(span);
    vec.y = EnbSpanCtrl_GetFirstInvRange(span);
    vec.z = EnbSpanCtrl_GetFirstRatioStartToRange(span);
    vec.w = EnbSpanCtrl_GetActiveScalar(span);
    CRT__memcpy(cursor->write_ptr, &vec, sizeof(vec));
    cursor->write_ptr += 2;

    enb_shadow_push_vif_cmd(cursor, 0x10000004ULL, obj->vu1_fog_mat_addr | 0x6C040000U);
    sceVu0CopyMatrix(cursor->write_ptr, span);
    cursor->write_ptr += 8;

    enb_shadow_push_vif_cmd(cursor, 0x10000001ULL, obj->vu1_fog_color_addr | 0x6C010000U);
    vec.x = pass_regs->fog_rgb[0];
    vec.y = pass_regs->fog_rgb[1];
    vec.z = pass_regs->fog_rgb[2];
    vec.w = 1.0f;
    CRT__memcpy(cursor->write_ptr, &vec, sizeof(vec));
    cursor->write_ptr += 2;

    fog_flag = ((pass->pass_flags & 2U) != 0U && span->is_active != 0U) ? 7U : 1U;
    enb_shadow_push_vif_cmd(cursor, 0x10000001ULL, obj->vu1_fog_flags_addr | 0x6C010000U);
    wp_raw = cursor->write_ptr;
    wp_words = wp_raw;
    wp_words[0] = fog_flag;
    wp_words[1] = 0U;
    wp_words[2] = 0U;
    wp_words[3] = 0U;
    cursor->write_ptr += 2;

    cursor = render_ctx->gif_cursor;
    EnbShadowVmd_PushTexSetup(obj, cursor);

    model_magic = obj->vmd_data->header->model_magic;
    if (model_magic == 0x97A5U) {
        pass_mode = 4;
    } else if (model_magic == 0x9997A5U) {
        pass_mode = 10;
    } else if (model_magic == 0x997A5U) {
        pass_mode = 6;
    } else {
        return;
    }

    EnbVmdRenderMode_SetDmaTableTag(gEnbVmd_ActiveDmaModePtr, cursor, 9);

    enb_shadow_push_vif_cmd(cursor, 0x10000001ULL, 0x6C01001AU);
    z_range = gEnbVmd_ShadowFarDist - gEnbVmd_ShadowNearDist;
    vec.x = gEnbVmd_ShadowFarDist;
    vec.y = (f32)(gEnbVmd_ShadowMaxZ - gEnbVmd_ShadowMinZ) / z_range;
    vec.z = (f32)gEnbVmd_ShadowMinZ;
    vec.w = (f32)gEnbVmd_ShadowBias;
    CRT__memcpy(cursor->write_ptr, &vec, sizeof(vec));
    cursor->write_ptr += 2;

    tw = enb_shadow_log2_ceil(width);
    th = enb_shadow_log2_ceil(height);
    enb_shadow_push_vif_cmd(cursor, 0x10000001ULL, 0x6C01001BU);
    wp_raw = cursor->write_ptr;
    wp_words = wp_raw;
    {
        f32 scale_x = (f32)width / (f32)Crt_InternalHelper_765(2.0f, (f32)tw);
        f32 scale_y = (f32)height / (f32)Crt_InternalHelper_765(2.0f, (f32)th);

        wp_words[0] = (u32)pass_mode;
        CRT__memcpy(&wp_words[1], &scale_x, sizeof(f32));
        CRT__memcpy(&wp_words[2], &scale_y, sizeof(f32));
        wp_words[3] = 0U;
    }
    cursor->write_ptr += 2;

    EnbVmd_DrawWithCallbacks(ctrl, render_ctx, bone_mats, mat_count, 0U);
}

/* 0x001D9540 */
void EnbShadowVmd_BindMaterialGsPacket(
    void *ctrl_raw,
    EnbGifStreamCursor *cursor,
    EnbVmdDrawMaterial *mat,
    u8 slot_tag,
    u8 prim_flag) {
    EnbVmdObject *obj = ctrl_raw;
    const char **tex_name = mat->tex_name_ptr;
    EnbSceneResourceEntry *entry;

    if (tex_name != NULL) {
        s32 extra_regs = 8;

        entry = EnbSceneResourceDatabase_FindByStem(obj->tex_bank, *tex_name, NULL);
        if (entry == NULL) {
            if ((u8)kEnbRoData_Table_541[0] != 0U) {
                s32 keep = EnbDebug_AssertPrompt(
                    kEnbStr_EN3_ShadowMap_cpp,
                    0x396,
                    enb_shadow_pass_ro_str(kEnbRoData_Table_2159),
                    *tex_name);
                kEnbRoData_Table_541[0] = (keep != 0) ? 1U : 0U;
            }
            extra_regs = 0;
        }
        enb_shadow_push_tex_gif_slot(cursor, obj->vu1_tex_addr, slot_tag, prim_flag, extra_regs);
        if (entry != NULL) {
            u64 tex0 = enb_shadow_pack_tex0_bytes(entry->tex0_reg, 0U);

            enb_shadow_push_reg_pair(cursor, 0ULL, 0x3FULL);
            enb_shadow_push_reg_pair(cursor, entry->tex1_or_pal_reg, 0x14ULL);
            enb_shadow_push_reg_pair(cursor, tex0, 0x06ULL);
            enb_shadow_push_alpha_for_mat(cursor, mat);
            enb_shadow_push_reg_pair(cursor, 0x50000ULL, 0x47ULL);
            enb_shadow_push_reg_pair(cursor, 0ULL, 0x08ULL);
            enb_shadow_push_fba_and_prim_flags(cursor, mat, 0x1CU);
        }
    }

    if (tex_name != NULL) {
        s32 extra_regs = 8;

        entry = EnbSceneResourceDatabase_FindByStem(obj->tex_bank, *tex_name, NULL);
        if (entry == NULL) {
            if ((u8)kEnbRoData_Table_542[0] != 0U) {
                s32 keep = EnbDebug_AssertPrompt(
                    kEnbStr_EN3_ShadowMap_cpp,
                    0x429,
                    enb_shadow_pass_ro_str(kEnbRoData_Table_2159),
                    *tex_name);
                kEnbRoData_Table_542[0] = (keep != 0) ? 1U : 0U;
            }
            extra_regs = 0;
        }
        enb_shadow_push_tex_gif_slot(cursor, obj->vu1_tex_alt1_addr, slot_tag, prim_flag, extra_regs);
        if (entry != NULL) {
            EnbSceneSlotRecord *rec = EnbSceneSlotContainer_GetRecord(gEnbScene_DefaultEnvRootPtr, 3);
            u64 tex0_rec = 0ULL;
            u64 tex1_rec = 0ULL;

            CRT__memcpy(&tex0_rec, &rec->slot_bytes[0x20], sizeof(tex0_rec));
            CRT__memcpy(&tex1_rec, &rec->slot_bytes[0x28], sizeof(tex1_rec));
            tex0_rec = enb_shadow_pack_tex0_bytes(tex0_rec, 0U);

            enb_shadow_push_reg_pair(cursor, 0ULL, 0x3FULL);
            enb_shadow_push_reg_pair(cursor, tex1_rec, 0x14ULL);
            enb_shadow_push_reg_pair(cursor, tex0_rec, 0x06ULL);
            enb_shadow_push_reg_pair(cursor, 0x88ULL, 0x42ULL);
            enb_shadow_push_reg_pair(cursor, 0x5000CULL, 0x47ULL);
            enb_shadow_push_reg_pair(cursor, 0x5ULL, 0x08ULL);
            enb_shadow_push_fba_and_prim_flags(cursor, mat, 0x5CU);
        }
    }

    if (tex_name != NULL) {
        s32 extra_regs = 8;

        entry = EnbSceneResourceDatabase_FindByStem(obj->tex_bank, *tex_name, NULL);
        if (entry == NULL) {
            if ((u8)kEnbRoData_Table_543[0] != 0U) {
                s32 keep = EnbDebug_AssertPrompt(
                    kEnbStr_EN3_ShadowMap_cpp,
                    0x4AB,
                    enb_shadow_pass_ro_str(kEnbRoData_Table_2159),
                    *tex_name);
                kEnbRoData_Table_543[0] = (keep != 0) ? 1U : 0U;
            }
            extra_regs = 0;
        }
        enb_shadow_push_tex_gif_slot(cursor, obj->vu1_tex_alt2_addr, slot_tag, prim_flag, extra_regs);
        if (entry != NULL) {
            s32 width = (s32)kEnbRoData_Table_525[0];
            s32 height = (s32)kEnbRoData_Table_526[0];
            s32 bw = enb_shadow_div64_ceil(width);
            s32 tw = enb_shadow_log2_ceil(width);
            s32 th = enb_shadow_log2_ceil(height);
            s32 psm = (s32)kEnbRoData_Table_527[0];
            s32 tbp0 = (s32)((u32)(psm << 11)) >> 6;
            s32 cbp = gEnbBss_Buffer_354;
            u64 tex0_val = (u64)(u32)tbp0
                | ((u64)(u32)bw << 14)
                | ((u64)(u32)cbp << 20)
                | ((u64)(u32)tw << 26)
                | ((u64)(u32)th << 30)
                | ((u64)0xCULL << 32);

            gEnbBss_Buffer_355 = bw;
            enb_shadow_push_reg_pair(cursor, 0ULL, 0x3FULL);
            enb_shadow_push_reg_pair(cursor, tex0_val, 0x06ULL);
            enb_shadow_push_reg_pair(cursor, (u64)0x80ULL << 32, 0x42ULL);
            enb_shadow_push_reg_pair(cursor, ((u64)(u32)gEnbVmd_ShadowId << 4) | 0x5000DULL, 0x47ULL);
            enb_shadow_push_reg_pair(
                cursor,
                (((u64)(u32)(width - 1) << 14) | 0xAULL) | ((u64)(u32)(height - 1) << 34),
                0x08ULL);
            enb_shadow_push_reg_pair(cursor, 0x6CULL, 0ULL);
        }
    }

    if (tex_name != NULL) {
        s32 extra_regs = 8;

        entry = EnbSceneResourceDatabase_FindByStem(obj->tex_bank, *tex_name, NULL);
        if (entry == NULL) {
            if ((u8)kEnbRoData_Table_544[0] != 0U) {
                s32 keep = EnbDebug_AssertPrompt(
                    kEnbStr_EN3_ShadowMap_cpp,
                    0x540,
                    enb_shadow_pass_ro_str(kEnbRoData_Table_2159),
                    *tex_name);
                kEnbRoData_Table_544[0] = (keep != 0) ? 1U : 0U;
            }
            extra_regs = 0;
        }
        enb_shadow_push_tex_gif_slot(cursor, obj->vu1_tex_alt2_addr, slot_tag, prim_flag, extra_regs);
        if (entry != NULL) {
            u64 tex0 = entry->tex0_reg;
            u32 *magic_ptr = obj->vmd_data->header->model_magic_ptr;

            tex0 = enb_shadow_pack_tex0_bytes(tex0, (magic_ptr != NULL && *magic_ptr == 3U) ? 1U : 0U);
            enb_shadow_push_reg_pair(cursor, tex0, 0x06ULL);
            enb_shadow_push_reg_pair(cursor, 0x58ULL, 0x42ULL);
            enb_shadow_push_reg_pair(cursor, 0x5000CULL, 0x47ULL);
            enb_shadow_push_reg_pair(cursor, 0x8ULL, 0x08ULL);
            enb_shadow_push_fba_and_prim_flags(cursor, mat, 0x6CU);
        }
    }

    if (tex_name != NULL) {
        s32 extra_regs = 3;

        enb_shadow_push_tex_gif_slot(cursor, obj->vu1_tex_alt3_addr, slot_tag, prim_flag, extra_regs);
        enb_shadow_push_reg_pair(cursor, 0xA4ULL | ((u64)0x80ULL << 32), 0x42ULL);
        enb_shadow_push_reg_pair(cursor, ((u64)(u32)gEnbVmd_ShadowId << 4) | 0x5000CULL, 0x47ULL);
        {
            u32 flags = 0x7CU;

            if (mat->fade_disable_flag != 0U) {
                flags |= 0x40U;
            }
            if (mat->blend_data != NULL && mat->blend_data->env_mat_10 == NULL) {
                flags &= (u32)(~0x20U);
            }
            enb_shadow_push_reg_pair(cursor, (u64)flags, 0ULL);
        }
    }
}

/* 0x001DA610 */
void EnbShadowVmd_PushEndPacket(void *obj_raw, EnbGifStreamCursor *cursor) {
    EnbVmdObject *obj = obj_raw;
    void *write_raw = cursor->write_ptr;

    obj->render_state_20 = (u32)(uptr)write_raw;
    enb_shadow_push_vif_cmd(cursor, 0ULL, 0x60000000U);
}

/* 0x001DA640 */
void EnbShadowVmd_ResetState(void *ctrl_raw) {
    EnbVmdObject *obj = ctrl_raw;

    EnbVmdTempObject_ResetState(ctrl_raw);
    obj->render_flags = 0x10000U;
}

/* 0x001DA670 */
void EnbShadowMap_SubmitModelSlot(void *caster_raw, EnbDrawViewport *viewport) {
    EnbShadowCasterHandle *caster = caster_raw;
    u8 *slot_bytes;
    EnbMat44 *src_mat;
    EnbMat44 *work_mat;
    EnbMat44 mul_mat;
    EnbMat44 norm_mat;
    EnbMat44 rot3x3;
    EnbMat44 final_mat;
    void *slot_raw;
    s32 row;

    if (enb_shadow_read_bss_s32(gEnbBss_Buffer_362) == 0 || kEnbRoData_Table_530[0] == 0U) {
        return;
    }

    slot_bytes = caster->slot_data;
    slot_raw = slot_bytes + 0xD0;
    src_mat = slot_raw;

    EnbVu0_CopyMat44(&viewport->work_mat_120, src_mat);
    work_mat = EnbDrawViewport_GetWorkMatrixPtr(viewport);
    EnbVu0_MulMatrices(&mul_mat, &viewport->work_mat_120, work_mat);
    EnbVu0_CopyMat44(&viewport->work_mat_160, &mul_mat);
    EnbVu0_LoadWorkMatrix(EnbVu0_IdentityMatPtr(&viewport->work_mat_160));

    EnbVu0_ApplyTransformToMat(&norm_mat, src_mat);
    for (row = 0; row < 3; row++) {
        EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&norm_mat, row));
    }
    EnbVec4_Set(EnbVu0_GetMatRow(&norm_mat, 3), 0.0f, 0.0f, 0.0f, 1.0f);

    slot_raw = &viewport->camera.cam_mat;
    EnbVu0_CopyMat3x3Rows(&rot3x3, slot_raw);
    EnbVu0_MulMatrices(&final_mat, &norm_mat, &rot3x3);
    EnbVu0_CopyMat44(&viewport->work_mat_1a0, &final_mat);

    slot_raw = slot_bytes + 0x20;
    viewport->render_target = slot_raw;
    slot_raw = slot_bytes + 0x2C;
    EnbModelMatrixSlot_SubmitVmdSlot(slot_raw, 3, viewport);
}

/* 0x001DA7D0 */
void EnbShadowMap_GToAConvertPass(void *unused_obj, EnbDrawViewport *viewport) {
    const EnbScreenTexDesc *tex_desc = viewport->tex_stack_top;
    EnbGifStreamCursor *cursor = viewport->gif_cursor;
    s32 width = (s32)kEnbRoData_Table_525[0];
    s32 fbp = (s32)kEnbRoData_Table_527[0];
    s32 tex_w = (s32)kEnbRoData_Table_528[0];
    s32 tex_h = (s32)kEnbRoData_Table_529[0];
    s32 bw = enb_shadow_div64_ceil(width);
    u64 reg_copy;
    EnbRect4i box;
    const void *vp_rect;
    s32 val_a;
    s32 val_b;
    s32 x0_clamp;
    s32 x1_clamp;
    s32 y0_vp;
    s32 y1_vp;
    s32 sx0;
    s32 sy0;
    s32 sx1;
    s32 sy1;
    u32 rgba_bits;
    EnbRgbaByteColor rgba_color;
    EnbGifTag prim_tag;
    void *tag_raw = &prim_tag;
    const EnbQuadWordBlock *tag_quad = tag_raw;
    void *cursor_raw = cursor;
    s32 strips;
    s32 x;
    s32 tbp0;
    s32 tw;
    s32 th;
    u32 dst_fbp;
    u64 tex0_val;
    u64 frame_restore;
    EnbRect4i dst_rect;

    (void)unused_obj;
    enb_shadow_push_dma_cnt_ret(cursor, 6U);
    EnbGifStream_PushAdTag(cursor, 1U, 5);

    reg_copy = ((u64)(u32)fbp) | ((u64)(u32)bw << 16) | ((u64)0x3FFFULL << 32);
    EnbGsFrameReg_CopyWord(&reg_copy, &reg_copy);
    EnbShadowGs_PushFrame1(cursor, &reg_copy);

    reg_copy = ((u64)(u32)(tex_desc->width & 0x1FF)) | 0x32000000ULL | (1ULL << 32);
    EnbGsZbufReg_Copy(&reg_copy, &reg_copy);
    EnbShadowGs_PushZbuf1(cursor, &reg_copy);

    reg_copy = 0x30000ULL;
    EnbGsTestReg_Copy(&reg_copy, &reg_copy);
    EnbShadowGs_PushTest1(cursor, &reg_copy);

    reg_copy = 0ULL;
    EnbGsAlphaReg_Copy(&reg_copy, &reg_copy);
    EnbShadowGs_PushAlpha1(cursor, &reg_copy);

    reg_copy = 0ULL;
    EnbGsClampReg_Copy(&reg_copy, &reg_copy);
    EnbShadowGs_PushClamp1(cursor, &reg_copy);

    box.x0 = 0;
    box.y0 = 0;
    box.x1 = tex_w;
    box.y1 = tex_h;
    cursor = viewport->gif_cursor;
    cursor_raw = cursor;

    vp_rect = EnbDrawViewport_GetCurrentViewportRect(viewport);
    val_a = EnbRect4i_GetX0(&box);
    val_b = EnbRect4i_GetX0(vp_rect);
    x0_clamp = *EnbMath_MaxS32Ptr(&val_b, &val_a);

    val_a = EnbRect4i_GetX1(&box);
    val_b = EnbRect4i_GetX1(vp_rect);
    x1_clamp = *EnbMath_MinS32Ptr(&val_b, &val_a);

    y0_vp = EnbRect4i_GetY0(EnbDrawViewport_GetCurrentViewportRect(viewport));
    y1_vp = EnbRect4i_GetY1(EnbDrawViewport_GetCurrentViewportRect(viewport));

    sx0 = EnbGs_PixelToSubpixel(viewport->gs_offset_x + EnbRect4i_GetX0(&box));
    sx1 = EnbGs_PixelToSubpixel(viewport->gs_offset_x + EnbRect4i_GetX1(&box));
    sy0 = EnbGs_PixelToSubpixel(viewport->gs_offset_y + EnbRect4i_GetY0(&box));
    sy1 = EnbGs_PixelToSubpixel(viewport->gs_offset_y + EnbRect4i_GetY1(&box));

    rgba_bits = (1U << 31);
    EnbGsRgbaqReg_Pack(
        &reg_copy,
        (s32)(rgba_bits & 0xFFU),
        (s32)((rgba_bits >> 8) & 0xFFU),
        (s32)((rgba_bits >> 16) & 0xFFU),
        (s32)((rgba_bits >> 24) & 0xFFU),
        0);
    EnbGifStream_PushRgbaqPacket(cursor, &reg_copy);
    (void)rgba_color;

    strips = (((x1_clamp + 0x3F) & ~0x3F) - (x0_clamp & ~0x3F)) >> 6;
    enb_shadow_push_dma_cnt_ret(cursor, (u16)((strips * 3) + 1));
    EnbGifTag_Pack3RegPrim(&prim_tag, 1U, strips, 6, 0xEU, 5U, 5U);
    EnbGifStream_PushQuadword(cursor_raw, tag_quad);

    for (x = x0_clamp; x < x1_clamp;) {
        s32 x_end = ((x + 0x40) & ~0x3F) - 1;
        u64 sc_reg = (u64)(u16)x
            | ((u64)(u16)x_end << 16)
            | ((u64)(u16)y0_vp << 32)
            | ((u64)(u16)(y1_vp - 1) << 48);

        EnbGifStream_PushRegAd(cursor, 0x40, sc_reg);
        EnbQuadWriter_PushTriple(cursor_raw, (u32)sx0, (u32)sy0, 0x7FFF0U);
        EnbQuadWriter_PushTriple(cursor_raw, (u32)sx1, (u32)sy1, 0x7FFF0U);
        x = x_end + 1;
    }

    {
        EnbQuadWordBlock cur_rect;
        const void *vp_cur_rect = EnbScreenTexDesc_GetViewportRect(EnbDrawViewport_GetCurrentTexDesc(viewport));
        s32 cx0;
        s32 cx1;
        s32 cy0;
        s32 cy1;

        EnbQuadWordBlock_Copy(&cur_rect, vp_cur_rect);
        cx0 = EnbRect4i_GetX0(&cur_rect);
        cx1 = EnbRect4i_GetX1(&cur_rect) - 1;
        cy0 = EnbRect4i_GetY0(&cur_rect);
        cy1 = EnbRect4i_GetY1(&cur_rect) - 1;
        EnbGsScissorReg_Pack(&reg_copy, cx0, cx1, cy0, cy1);
        EnbGifStream_PushScissor1Packet(cursor, &reg_copy);
    }

    cursor = viewport->gif_cursor;
    dst_fbp = (u32)(tex_desc->tex0 & 0x1FFULL);
    tbp0 = (s32)((u32)(dst_fbp << 13) + 0xFFU) >> 8;
    bw = enb_shadow_div64_ceil(tex_w);
    tw = enb_shadow_log2_ceil(tex_w);
    th = enb_shadow_log2_ceil(tex_h * 2);

    tex0_val = (u64)(u32)tbp0
        | ((u64)(u32)bw << 14)
        | 0x200000ULL
        | ((u64)(u32)tw << 26)
        | ((u64)(u32)th << 30)
        | ((u64)0xCULL << 32);

    enb_shadow_push_dma_cnt_ret(cursor, 9U);
    EnbGifStream_PushAdTag(cursor, 1U, 8);

    reg_copy = ((u64)(u32)fbp) | ((u64)(u32)bw << 16) | 0x02000000ULL | ((u64)0x3FFFULL << 32);
    EnbGsFrameReg_CopyWord(&reg_copy, &reg_copy);
    EnbShadowGs_PushFrame1(cursor, &reg_copy);

    reg_copy = ((u64)(u32)(tex_desc->width & 0x1FF)) | 0x32000000ULL | (1ULL << 32);
    EnbGsZbufReg_Copy(&reg_copy, &reg_copy);
    EnbShadowGs_PushZbuf1(cursor, &reg_copy);

    reg_copy = 0ULL;
    EnbGsTexFlushReg_Copy(&reg_copy, &reg_copy);
    EnbShadowGs_PushTexFlush(cursor, &reg_copy);

    reg_copy = (u64)0x80ULL << 32;
    EnbWord64_Copy(&reg_copy, &reg_copy);
    EnbShadowGs_PushTexa(cursor, &reg_copy);

    reg_copy = 0ULL;
    EnbGsTex1Reg_Copy(&reg_copy, &reg_copy);
    EnbShadowGs_PushTex1_1(cursor, &reg_copy);

    EnbGsTex0Reg_Copy(&reg_copy, &tex0_val);
    EnbShadowGs_PushTex0_1(cursor, &reg_copy);

    reg_copy = 0x30000ULL;
    EnbGsTestReg_Copy(&reg_copy, &reg_copy);
    EnbShadowGs_PushTest1(cursor, &reg_copy);

    reg_copy = 0ULL;
    EnbGsAlphaReg_Copy(&reg_copy, &reg_copy);
    EnbShadowGs_PushAlpha1(cursor, &reg_copy);

    enb_shadow_push_dma_cnt_ret(cursor, 2U);
    EnbGifStream_PushAdTag(cursor, 1U, 1);
    reg_copy = 0ULL;
    EnbGsClampReg_Copy(&reg_copy, &reg_copy);
    EnbShadowGs_PushClamp1(cursor, &reg_copy);

    dst_rect.x0 = 0;
    dst_rect.y0 = 0;
    dst_rect.x1 = tex_w;
    dst_rect.y1 = tex_h * 2;
    EnbDrawViewport_SetScissorRect(viewport, &dst_rect);

    {
        s32 double_h = tex_h * 2;
        s32 tile_y;

        for (tile_y = 0; tile_y < double_h; tile_y += 64) {
            s32 v_end = tile_y + 64;
            s32 v1_src = tile_y + 65;
            s32 tile_x;

            for (tile_x = 0; tile_x < tex_w; tile_x += 16) {
                EnbRect4i tile_rect;
                u32 tile_rgba = (1U << 31) | 0x00808080U;
                u32 tile_rgba_out = 0U;
                s32 prim_code = ((tile_rgba >> 24) < 0x80U) ? 0x156 : 0x116;
                u64 gif_words[2];
                const void *gif_raw = gif_words;
                s32 tx0;
                s32 ty0;
                s32 tx1;
                s32 ty1;

                tile_rect.x0 = tile_x + 8;
                tile_rect.y0 = tile_y;
                tile_rect.x1 = tile_x + 16;
                tile_rect.y1 = v_end;

                {
                    void *vp_raw = viewport;

                    cursor = EnbRenderContext_GetGifCursor(vp_raw);
                }
                cursor_raw = cursor;
                enb_shadow_push_dma_cnt_ret(cursor, 6U);

                EnbGifTag_Pack3RegPrim(&prim_tag, 1U, 1, prim_code, 1U, 5U, 3U);
                (void)prim_tag;
                gif_words[0] = ((u64)(u32)prim_code << 47) | ((u64)1ULL << 46) | ((u64)1ULL << 58) | ((u64)5ULL << 60) | 1ULL;
                gif_words[1] = 0x351ULL;
                EnbGifStream_PushQuadword(cursor_raw, gif_raw);

                EnbWordValue_Assign(&tile_rgba_out, &tile_rgba);
                CRT__memcpy(&rgba_color, &tile_rgba_out, sizeof(rgba_color));
                EnbQuadStreamWriter_PushRgba(cursor_raw, &rgba_color);

                EnbGifStream_PushQuadPair32(cursor, EnbGs_PixelToSubpixel(tile_x), EnbGs_PixelToSubpixel(tile_y));
                tx0 = EnbGs_PixelToSubpixel(viewport->gs_offset_x + EnbRect4i_GetX0(&tile_rect));
                ty0 = EnbGs_PixelToSubpixel(viewport->gs_offset_y + EnbRect4i_GetY0(&tile_rect));
                EnbQuadWriter_PushTriple(cursor_raw, (u32)tx0, (u32)ty0, 0x7FFFU);

                EnbGifStream_PushQuadPair32(cursor, EnbGs_PixelToSubpixel(tile_x + 9), EnbGs_PixelToSubpixel(v1_src));
                tx1 = EnbGs_PixelToSubpixel(viewport->gs_offset_x + EnbRect4i_GetX1(&tile_rect));
                ty1 = EnbGs_PixelToSubpixel(viewport->gs_offset_y + EnbRect4i_GetY1(&tile_rect));
                EnbQuadWriter_PushTriple(cursor_raw, (u32)tx1, (u32)ty1, 0x7FFFU);
            }
        }
    }

    cursor = viewport->gif_cursor;
    frame_restore = (tex_desc->tex0 & 0x1FFULL) | (((tex_desc->tex0 >> 16) & 0x3FULL) << 16);
    enb_shadow_push_dma_cnt_ret(cursor, 2U);
    EnbGifStream_PushAdTag(cursor, 1U, 1);
    EnbGsFrameReg_CopyWord(&reg_copy, &frame_restore);
    EnbShadowGs_PushFrame1(cursor, &reg_copy);
}
