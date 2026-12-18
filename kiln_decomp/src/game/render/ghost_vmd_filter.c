#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif

#include "render/ghost_vmd_filter.h"
#include "render/ghost_render_pass.h"
#include "game_protos.h"
#include "globals.h"

static u8 enb_ghost_vmd_read_ro_u8(const u32 *ro_word) {
    const void *raw = ro_word;
    const u8 *bytes = raw;
    return bytes[0];
}

static void enb_ghost_vmd_load_default_keys(const EnbGhostEnvMetrics134 *metrics) {
    gEnbGhost_VmdKey0ScaleA = 0.0f;
    gEnbGhost_VmdKey0ScaleB = metrics->k0_scale_b_2c;
    gEnbGhost_VmdKey0ScaleC = 0.0f;
    gEnbBss_Buffer_189 = 0x3F800000;
    gEnbGhost_VmdKey0IntA = metrics->k0_int_a_24;
    gEnbGhost_VmdKey0IntB = metrics->k0_int_b_20;
    gEnbGhost_VmdKey0ScaleD = metrics->k0_scale_d_30;
    gEnbGhost_VmdKey0ScaleE = metrics->k0_scale_e_28;

    gEnbBss_Buffer_194 = 0;
    gEnbBss_Buffer_195 = metrics->k1_scale_b_40;
    gEnbBss_Buffer_196 = 0;
    gEnbBss_Buffer_197 = 0x3F800000;
    gEnbBss_Buffer_198 = metrics->k1_int_a_38;
    gEnbBss_Buffer_199 = metrics->k1_int_b_34;
    gEnbBss_Buffer_200 = metrics->k1_scale_d_44;
    gEnbBss_Buffer_201 = metrics->k1_scale_e_3c;

    gEnbBss_Buffer_202 = 0;
    gEnbBss_Buffer_203 = metrics->k2_scale_b_54;
    gEnbBss_Buffer_204 = 0;
    gEnbBss_Buffer_205 = 0x3F800000;
    gEnbBss_Buffer_206 = metrics->k2_int_a_4c;
    gEnbBss_Buffer_207 = metrics->k2_int_b_48;
    gEnbBss_Buffer_208 = metrics->k2_scale_d_58;
    gEnbBss_Buffer_209 = metrics->k2_scale_e_50;
}

static void enb_ghost_vmd_get_preset_key(s32 idx, EnbGhostVmdPresetKey *out) {
    if (idx <= 0) {
        out->scale_a = gEnbGhost_VmdKey0ScaleA;
        out->scale_b = gEnbGhost_VmdKey0ScaleB;
        out->scale_c = gEnbGhost_VmdKey0ScaleC;
        out->tag_word = gEnbBss_Buffer_189;
        out->int_a = gEnbGhost_VmdKey0IntA;
        out->int_b = gEnbGhost_VmdKey0IntB;
        out->scale_d = gEnbGhost_VmdKey0ScaleD;
        out->scale_e = gEnbGhost_VmdKey0ScaleE;
    } else if (idx == 1) {
        out->scale_a = 0.0f;
        out->scale_b = gEnbBss_Buffer_195;
        out->scale_c = 0.0f;
        out->tag_word = gEnbBss_Buffer_197;
        out->int_a = gEnbBss_Buffer_198;
        out->int_b = gEnbBss_Buffer_199;
        out->scale_d = gEnbBss_Buffer_200;
        out->scale_e = gEnbBss_Buffer_201;
    } else {
        out->scale_a = 0.0f;
        out->scale_b = gEnbBss_Buffer_203;
        out->scale_c = 0.0f;
        out->tag_word = gEnbBss_Buffer_205;
        out->int_a = gEnbBss_Buffer_206;
        out->int_b = gEnbBss_Buffer_207;
        out->scale_d = gEnbBss_Buffer_208;
        out->scale_e = gEnbBss_Buffer_209;
    }
}

static void enb_ghost_vmd_interp_vec_key(EnbGhostVmdVecKey *dst, const EnbGhostVmdVecKey *a, const EnbGhostVmdVecKey *b, f32 t) {
    dst->x = a->x + ((b->x - a->x) * t);
    dst->y = a->y + ((b->y - a->y) * t);
    dst->z = a->z + ((b->z - a->z) * t);
    dst->tag = (s32)((f32)a->tag + (((f32)(b->tag - a->tag)) * t));
}

static void enb_ghost_vmd_write_zbuf_restore(EnbGifStreamCursor *cursor, const EnbScreenTexDesc *tex_desc) {
    u32 ret_tag[4] = { 0U, 0U, 0U, 0U };
    u64 cnt_tag[2] = { 0ULL, 0ULL };
    u64 z_src = (tex_desc->clut_or_misc & 0x1FFULL)
        | (((tex_desc->clut_or_misc >> 24) & 0xFULL) << 24)
        | (1ULL << 32);
    u64 z_reg = 0ULL;
    void *pkt_cursor = cursor;

    DmaPacket_WriteRetTag(&ret_tag[0], 2U);
    DmaPacket_WriteCntTag(&cnt_tag[0], 2U);
    GifPacket_PushQuad(pkt_cursor, &ret_tag[0], &cnt_tag[0]);
    EnbGifStream_PushAdTag(cursor, 1U, 1);
    EnbGifAd_WriteZbuf1(cursor, EnbGsZbufReg_Copy(&z_reg, &z_src));
}

static void enb_ghost_vmd_draw_quad_strip(EnbDrawViewport *vp, const EnbRect4i *dst, const EnbPoint2i *uv0, const EnbPoint2i *uv1, u32 rgba, s32 strip_h) {
    void *rgba_raw = &rgba;
    EnbScreenQuad_DrawTexturedGridPixels(vp, dst, uv0, uv1, rgba_raw, 0, 1U, 0x40, strip_h);
}

static u32 enb_ghost_vmd_float_to_byte(f32 val) {
    if (val >= 2147483648.0f) {
        return ((u32)(s32)(val - 2147483648.0f) | 0x80000000U) & 0xFFU;
    }
    return ((u32)(s32)val) & 0xFFU;
}

void EnbGhostVmdFilter_StepEnvelope(EnbGhostVmdEnvelope *filter, f32 dt) {
    const void *env_raw = gEnbScene_DefaultEnvRootPtr->env_view;
    const EnbGhostEnvView *ghost_env = env_raw;
    const EnbGhostEnvMetrics134 *metrics;
    s32 seg_idx;
    f32 seg_t = 0.0f;

    if (filter->preset_id < 0) {
        filter->out_key.scale_a = 0.0f;
        filter->out_key.scale_b = 0.0f;
        filter->out_key.scale_c = 0.0f;
        filter->out_key.int_a = 0;
        filter->out_key.int_b = 0;
        filter->out_key.scale_d = 0.0f;
        filter->out_key.scale_e = 0.0f;
        return;
    }

    metrics = ghost_env->metrics_134;
    enb_ghost_vmd_load_default_keys(metrics);
    filter->time_70 += dt;

    if (gEnbBss_Buffer_231 == 0) {
        gEnbBss_Buffer_230 = metrics->gate_a_78;
        gEnbBss_Buffer_231 = 1;
    }
    if (gEnbBss_Buffer_233 == 0) {
        gEnbBss_Buffer_232 = metrics->gate_b_7c;
        gEnbBss_Buffer_233 = 1;
    }
    if (gEnbBss_Buffer_235 == 0) {
        gEnbBss_Buffer_234 = metrics->gate_c_80;
        gEnbBss_Buffer_235 = 1;
    }
    if (gEnbBss_Buffer_237 == 0) {
        gEnbBss_Buffer_236 = metrics->gate_d_84;
        gEnbBss_Buffer_237 = 1;
    }

    if (filter->time_70 < metrics->thr_b_14) {
        if (filter->time_70 < metrics->thr_a_0c) {
            seg_idx = 0;
            if (filter->time_70 >= metrics->init_val_0c) {
                seg_t = (filter->time_70 - metrics->init_val_0c) / (metrics->thr_a_0c - metrics->init_val_0c);
            }
        } else {
            seg_idx = 1;
            seg_t = (filter->time_70 - metrics->thr_a_0c) / (metrics->thr_b_14 - metrics->thr_a_0c);
        }
    } else {
        if (filter->time_70 >= metrics->thr_c_18) {
            filter->time_70 = metrics->thr_c_18;
        }
        seg_idx = 2;
        seg_t = (filter->time_70 - metrics->thr_b_14) / (metrics->thr_c_18 - metrics->thr_b_14);
    }

    if (filter->state_7c == 1U && filter->time_70 >= metrics->gate_a_78) {
        u32 fade_color = ENB_TIMER_FADE_WHITE;
        filter->state_7c = 2U;
        EnbColorLerp_Start(gEnbWorld_StepTimerState, &fade_color, 0U, metrics->gate_b_7c - metrics->gate_a_78, metrics->gate_rate_88);
    } else if (filter->time_70 >= metrics->gate_c_80 && filter->state_7c == 2U) {
        const void *pair_raw = &gEnbScene_MapEnvSystemPtr->reserved_00[0x344];
        if (EnbScalarPair_IsFirstAtOrAboveSecond(pair_raw) != 0) {
            u32 fade_color = 0x00FFFFFFU;
            filter->state_7c = 3U;
            EnbColorLerp_Start(gEnbWorld_StepTimerState, &fade_color, 0U, metrics->gate_d_84 - metrics->gate_c_80, 2.5f);
        }
    } else if (filter->state_7c == 3U) {
        if (EnbColorLerp_IsFinished(gEnbWorld_StepTimerState) != 0) {
            filter->state_7c = 4U;
        }
    }

    if (seg_idx == 0) {
        filter->out_key.scale_a = gEnbGhost_VmdKey0ScaleA;
        filter->out_key.scale_b = gEnbGhost_VmdKey0ScaleB;
        filter->out_key.scale_c = gEnbGhost_VmdKey0ScaleC;
        filter->out_key.tag_word = 0x3F800000;
        filter->out_key.int_a = gEnbGhost_VmdKey0IntA;
        filter->out_key.int_b = gEnbGhost_VmdKey0IntB;
        filter->out_key.scale_d = gEnbGhost_VmdKey0ScaleD;
        filter->out_key.scale_e = gEnbGhost_VmdKey0ScaleE;
    } else {
        EnbGhostVmdPresetKey prev_k;
        EnbGhostVmdPresetKey cur_k;
        s32 prev_idx = (seg_idx - 1 >= 0) ? (seg_idx - 1) : 0;

        enb_ghost_vmd_get_preset_key(prev_idx, &prev_k);
        enb_ghost_vmd_get_preset_key(seg_idx, &cur_k);
        filter->out_key.scale_a = prev_k.scale_a + ((cur_k.scale_a - prev_k.scale_a) * seg_t);
        filter->out_key.scale_b = prev_k.scale_b + ((cur_k.scale_b - prev_k.scale_b) * seg_t);
        filter->out_key.scale_c = prev_k.scale_c + ((cur_k.scale_c - prev_k.scale_c) * seg_t);
        filter->out_key.int_a = (s32)((f32)prev_k.int_a + (((f32)(cur_k.int_a - prev_k.int_a)) * seg_t));
        filter->out_key.int_b = (s32)((f32)prev_k.int_b + (((f32)(cur_k.int_b - prev_k.int_b)) * seg_t));
        filter->out_key.scale_d = prev_k.scale_d + ((cur_k.scale_d - prev_k.scale_d) * seg_t);
        filter->out_key.scale_e = prev_k.scale_e + ((cur_k.scale_e - prev_k.scale_e) * seg_t);
    }
}

void EnbGhostVmdFilter_ResetEnvelope(EnbGhostVmdEnvelope *filter) {
    const void *env_raw = gEnbScene_DefaultEnvRootPtr->env_view;
    const EnbGhostEnvView *ghost_env = env_raw;
    const EnbGhostEnvMetrics134 *metrics = ghost_env->metrics_134;
    u32 timer_cfg = 0U;

    enb_ghost_vmd_load_default_keys(metrics);
    filter->out_key.scale_a = 0.0f;
    filter->out_key.scale_b = 0.0f;
    filter->out_key.scale_c = 0.0f;
    filter->out_key.int_a = 1;
    filter->out_key.int_b = 3;
    filter->out_key.scale_d = 0.0f;
    filter->out_key.scale_e = 0.0f;
    filter->preset_id = -1;
    filter->time_78 = 0.0f;
    filter->time_70 = 0.0f;
    filter->init_val_74 = metrics->init_val_0c;
    filter->state_7c = 0U;
    EnbGhostVmdFilter_StepEnvelope(filter, 0.0f);
    EnbColorLerp_SetImmediate(gEnbWorld_StepTimerState, &timer_cfg);
}

void EnbGhostVmdFilter_SetPreset(EnbGhostVmdInterp *filter, s32 mode, f32 duration) {
    const void *env_raw = gEnbScene_DefaultEnvRootPtr->env_view;
    const EnbGhostEnvView *ghost_env = env_raw;
    const EnbGhostEnvFilterCfg *cfg = ghost_env->filter_cfg_94;
    s32 toggle;

    filter->toggle_idx_88 ^= 1;
    toggle = filter->toggle_idx_88;
    filter->keys[toggle + 1] = cfg->key_18;
    if ((mode & 0xFF) == 2) {
        filter->keys[toggle + 4] = cfg->key_28;
    } else {
        filter->keys[toggle + 4] = cfg->key_18;
    }

    if (duration == 0.0f) {
        filter->mode_00 = (u8)mode;
        filter->interp_t_20 = 1.0f;
        filter->interp_dur_24 = 1.0f;
    } else {
        filter->interp_t_20 = duration;
        filter->interp_dur_24 = duration;
    }

    filter->b_end_1c = filter->b_start_18;
    filter->a_end_10 = filter->a_start_0c;
    filter->a_start_0c = 1.0f;

    switch (mode & 0xFF) {
    case 2:
        filter->b_start_18 = (enb_ghost_vmd_read_ro_u8(kEnbRoData_Table_425) != 0U)
            ? cfg->mode2_val_70
            : 1.0f;
        break;
    case 3:
        filter->b_start_18 = cfg->mode3_val_6c;
        break;
    case 4:
        filter->b_start_18 = cfg->mode4_val_ac;
        if (filter->interp_t_20 != 0.0f) {
            filter->interp_dur_24 = kEnbRoData_Table_432;
            filter->interp_t_20 = kEnbRoData_Table_432;
        }
        break;
    case 5:
        filter->b_start_18 = cfg->mode5_val_b0;
        filter->a_start_0c = 0.0f;
        if (filter->interp_t_20 != 0.0f) {
            f32 dur = ghost_env->metrics_134->dur_default_00;
            filter->interp_dur_24 = dur;
            filter->interp_t_20 = dur;
        }
        break;
    default:
        break;
    }

    if (duration == 0.0f) {
        filter->phase_flag_04 = 0;
        EnbGhostVmdFilter_UpdateInterp(filter, 1.0f);
    }
}

void EnbGhostVmdFilter_UpdateInterp(EnbGhostVmdInterp *filter, f32 step_dt) {
    f32 remaining = filter->interp_t_20 - step_dt;

    if (remaining < 0.0f) {
        filter->interp_t_20 = 0.0f;
    } else {
        filter->interp_t_20 = remaining;
    }

    if (filter->mode_00 == 5U && filter->phase_flag_04 == 0 && filter->interp_t_20 == 0.0f) {
        const void *env_raw = gEnbScene_DefaultEnvRootPtr->env_view;
        const EnbGhostEnvView *ghost_env = env_raw;
        f32 p5_dur = ghost_env->metrics_134->phase5_dur_04;
        filter->interp_dur_24 = p5_dur;
        filter->interp_t_20 = p5_dur;
        filter->phase_flag_04 += 1;
        return;
    }

    {
        f32 t = filter->interp_t_20 / filter->interp_dur_24;
        f32 inv_t = 1.0f - t;
        s32 toggle = filter->toggle_idx_88;

        filter->cur_val_14 = (inv_t * filter->b_start_18) + (t * filter->b_end_1c);
        filter->cur_val_08 = (inv_t * filter->a_start_0c) + (t * filter->a_end_10);
        enb_ghost_vmd_interp_vec_key(&filter->keys[0], &filter->keys[toggle + 1], &filter->keys[2 - toggle], t);
        enb_ghost_vmd_interp_vec_key(&filter->keys[3], &filter->keys[toggle + 4], &filter->keys[5 - toggle], t);
    }
}

void EnbGhostVmdPass_FlushDefault(void *adapter_raw, void *viewport_raw) {
    EnbGhostPassAdapter *adapter = adapter_raw;
    EnbDrawViewportView *viewport = viewport_raw;
    EnbGhostVmdEffect_Render(adapter->owner_04, viewport, 1.0f);
}

void EnbGhostVmdEffect_Init(EnbGhostRenderNode *node) {
    const void *env_raw = gEnbScene_DefaultEnvRootPtr->env_view;
    const EnbGhostEnvView *ghost_env = env_raw;
    const EnbGhostEnvFilterCfg *cfg = ghost_env->filter_cfg_94;
    void *flag_a_raw = kEnbRoData_Table_411;
    void *flag_b_raw = kEnbRoData_Table_412;
    u8 *flag_a = flag_a_raw;
    u8 *flag_b = flag_b_raw;

    node->model_ptr_330 = NULL;
    node->pass_state_b = 0;
    node->pass_state_a = 0;
    node->scale_464 = 1.0f;
    *flag_a = 0U;
    *flag_b = 0U;
    node->param_f_33c = 10.0f;
    node->param_f_340 = 9.5f;
    node->param_f_344 = 9.2f;
    node->param_f_348 = 9.0f;
    node->param_f_34c = 8.5f;
    gEnbBss_Buffer_174 = 0;
    gEnbBss_Buffer_175 = 0x3F800000;
    gEnbBss_Buffer_176 = 0;
    gEnbBss_Buffer_170 = 0x3F800000;
    gEnbBss_Buffer_171 = 0x3F800000;
    gEnbBss_Buffer_172 = 0x3F800000;
    EnbVmdCtrl_SetAlphaBlendMode(node, 1U, 0.0f);
    node->color_410.z = cfg->init_color_74.z;
    node->color_410.w = cfg->init_color_74.w;
    node->color_410.x = cfg->init_color_74.x;
    node->color_410.y = cfg->init_color_74.y;
}

void EnbVmdCtrl_TriggerAction(void *vmd_ctrl, s32 action_id) {
    u8 *ctrl_bytes = vmd_ctrl;
    void *anim_raw = ctrl_bytes + 4;
    EnbAnimCtrl_PlayClip(anim_raw, action_id, 0.0f);
}

void EnbGhostVmdEffect_Render(void *node_raw, void *viewport_raw, f32 intensity) {
    EnbGhostRenderNode *node = node_raw;
    EnbDrawViewportView *viewport = viewport_raw;
    void *sub14_raw = &node->sub14_head;

    if (enb_ghost_vmd_read_ro_u8(kEnbRoData_Table_403) != 0U && (s32)kEnbRoData_Table_418[0] > 0) {
        const void *env_raw = gEnbScene_DefaultEnvRootPtr->env_view;
        const EnbGhostEnvView *ghost_env = env_raw;
        const EnbGhostEnvFilterCfg *cfg = ghost_env->filter_cfg_94;
        EnbVec4f tint_color;
        s32 loop_max = (s32)kEnbRoData_Table_418[0];
        s32 i;

        tint_color.x = cfg->tint_r_58;
        tint_color.y = cfg->tint_g_5c;
        tint_color.z = cfg->tint_b_60;
        tint_color.w = 0.0f;
        for (i = 0; i < loop_max; i++) {
            u8 *tex_slot = (enb_ghost_vmd_read_ro_u8(kEnbRoData_Table_412) == 1U)
                ? node->model_ptr_330->tex_slot_d90
                : node->model_ptr_330->tex_slot_af8;
            EnbVmdHit_DrawUnitBounds(tex_slot, viewport, sub14_raw, &tint_color);
        }
    }

    if (enb_ghost_vmd_read_ro_u8(kEnbRoData_Table_406) == 0U) {
        return;
    }

    {
        u32 total_bytes;
        u32 tbp0;
        EnbGhostQuadBlitCmd cmd;

        enb_ghost_vmd_write_zbuf_restore(viewport->gif_cursor, viewport->tex_stack_top);

        total_bytes = EnbGs_CalcDepthBufferSize(512U, 448U, 0x3AU)
            + (EnbGs_CalcColorBufferSize(512U, 448U, 0U) << 1)
            + EnbGs_CalcColorBufferSize(256U, 224U, 0U)
            + EnbGs_CalcDepthBufferSize(256U, 256U, 0x3AU);
        tbp0 = (total_bytes + 0xFFU) >> 8;

        cmd.tex_w_or_page = (s32)(viewport->tex_stack_top->tex0 & 0x1FFULL);
        cmd.tex_h_or_psm = (s32)((viewport->tex_stack_top->tex0 >> 16) & 0x3FULL);
        cmd.mode_08 = 0;
        cmd.pad_0c = 0;
        cmd.tex0_10 = (0xEULL << 32) | 0x24014000ULL | (u64)tbp0;
        cmd.reg_60_18 = 0x60ULL;
        cmd.test_reg_20 = (enb_ghost_vmd_read_ro_u8(kEnbRoData_Table_409) != 0U) ? 0x3000DULL : 0x7000DULL;
        cmd.alpha_reg_28 = ((u64)(u32)(128.0f * intensity) << 32) | 0x64ULL;
        cmd.reserved_30 = 0ULL;
        cmd.mono_flag = 0U;
        cmd.pad_39[0] = 0U;
        cmd.pad_39[1] = 0U;
        cmd.pad_39[2] = 0U;
        cmd.rgba_3c = ENB_GS_RGBA_NEUTRAL(0x80U);
        cmd.z_40 = node->tex_z_370;
        cmd.v0_pos_44.x = node->disp_rect_360.x0;
        cmd.v0_pos_44.y = node->disp_rect_360.y0;
        cmd.v1_pos_4c.x = node->disp_rect_360.x1;
        cmd.v1_pos_4c.y = node->disp_rect_360.y1;
        cmd.uv0_54.x = node->tex_rect_350.x0;
        cmd.uv0_54.y = node->tex_rect_350.y0;
        cmd.uv1_5c.x = node->tex_rect_350.x1;
        cmd.uv1_5c.y = node->tex_rect_350.y1;
        cmd.clip0_64.x = node->tex_rect_350.x0;
        cmd.clip0_64.y = node->tex_rect_350.y0;
        cmd.clip1_6c.x = node->tex_rect_350.x1;
        cmd.clip1_6c.y = node->tex_rect_350.y1;

        if (node->alt_env_flag_c8 == 0U) {
            u32 blit_out[4];
            EnbScreenQuad_DrawStripOverlay(&blit_out[0], viewport, &cmd);
        } else {
            EnbGifStreamCursor *cursor = viewport->gif_cursor;
            const EnbDrawDispEnv *disp = (viewport->active_field_idx != 0)
                ? &viewport->disp_env_pair->field_odd
                : &viewport->disp_env_pair->field_even;
            u64 frame_src = ((u64)(u32)cmd.tex_w_or_page)
                | (((u64)(u32)cmd.tex_h_or_psm) << 16)
                | (((u64)(u32)cmd.mode_08) << 24);
            u64 frame_reg = 0ULL;
            u64 flush_reg = 0ULL;
            u64 tex1_reg = 0ULL;
            u64 tex0_reg = 0ULL;
            u64 alpha_reg = 0ULL;
            u64 test_reg = 0ULL;
            u32 ret_tag[4] = { 0U, 0U, 0U, 0U };
            u64 cnt_tag[2] = { 0ULL, 0ULL };
            void *pkt_cursor = cursor;
            void *vp_raw = viewport;
            s32 disp_w = node->disp_rect_360.x1 - node->disp_rect_360.x0;
            s32 disp_h = node->disp_rect_360.y1 - node->disp_rect_360.y0;
            s32 strip_h = node->tex_rect_350.y1 - node->tex_rect_350.y0;
            s32 off_x = (s32)kEnbRoData_Table_440[0];
            s32 off_y = (s32)kEnbRoData_Table_441[0];
            u32 alpha_byte = enb_ghost_vmd_float_to_byte(64.0f * intensity);
            u32 quad_rgba = ENB_GS_RGBA_NEUTRAL(alpha_byte);
            EnbPoint2i uv_start;
            EnbPoint2i uv_end;

            (void)disp;
            cmd.tex0_10 = (6ULL << 32) | 0x24014000ULL | (u64)tbp0;
            cmd.alpha_reg_28 = ((u64)(u32)(64.0f * intensity) << 32) | 0x64ULL;

            DmaPacket_WriteRetTag(&ret_tag[0], 7U);
            DmaPacket_WriteCntTag(&cnt_tag[0], 7U);
            GifPacket_PushQuad(pkt_cursor, &ret_tag[0], &cnt_tag[0]);
            EnbGifStream_PushAdTag(cursor, 1U, 6);
            EnbGsReg_PushFrame1(cursor, EnbGsFrameReg_CopyWord(&frame_reg, &frame_src));
            EnbGsReg_PushTexFlush(cursor, EnbGsTexFlushReg_Copy(&flush_reg, &cmd.reserved_30));
            EnbGsReg_PushTex1_1(cursor, EnbGsTex1Reg_Copy(&tex1_reg, &cmd.reg_60_18));
            EnbGsReg_PushTex0_1(cursor, EnbGsTex0Reg_Copy(&tex0_reg, &cmd.tex0_10));
            EnbGifAd_WriteAlpha1(cursor, EnbGsAlphaReg_Copy(&alpha_reg, &cmd.alpha_reg_28));
            EnbGifAd_WriteTest1(cursor, EnbGsTestReg_Copy(&test_reg, &cmd.test_reg_20));

            uv_start.x = 0;
            uv_start.y = 0;
            uv_end.x = disp_w;
            uv_end.y = disp_h;
            enb_ghost_vmd_draw_quad_strip(vp_raw, &node->tex_rect_350, &uv_start, &uv_end, quad_rgba, strip_h);

            uv_start.x = off_x;
            uv_start.y = 0;
            uv_end.x = off_x + disp_w;
            uv_end.y = disp_h;
            enb_ghost_vmd_draw_quad_strip(vp_raw, &node->tex_rect_350, &uv_start, &uv_end, quad_rgba, strip_h);

            uv_start.x = 0;
            uv_start.y = off_y;
            uv_end.x = disp_w;
            uv_end.y = off_y + disp_h;
            enb_ghost_vmd_draw_quad_strip(vp_raw, &node->tex_rect_350, &uv_start, &uv_end, quad_rgba, strip_h);

            uv_start.x = off_x;
            uv_start.y = off_y;
            uv_end.x = off_x + disp_w;
            uv_end.y = off_y + disp_h;
            enb_ghost_vmd_draw_quad_strip(vp_raw, &node->tex_rect_350, &uv_start, &uv_end, quad_rgba, strip_h);
        }

        enb_ghost_vmd_write_zbuf_restore(viewport->gif_cursor, viewport->tex_stack_top);
    }
}

#if defined(__clang__)
#pragma clang diagnostic pop
#endif
