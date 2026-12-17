/* Player suit visor HUD waveform, tweaker panel, GS render, and ghost/item lookup tables. */

#include <stdarg.h>
#include <string.h>

#include "player/suit_visor.h"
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

extern void EnbGhostHud_DrawTrailRibbon(void *hud_raw, void *ctx_raw, const void *trail_raw);
extern f32 EnbGhostHud_EvalScrollRate(void *hud_raw, const void *pt_a_raw, const void *pt_b_raw);

static f32 enb_visor_read_f32(const void *p) {
    f32 val;
    memcpy(&val, p, sizeof(val));
    return val;
}

static void enb_visor_write_f32(void *p, f32 val) {
    memcpy(p, &val, sizeof(val));
}

static s32 enb_visor_read_s32(const void *p) {
    s32 val;
    memcpy(&val, p, sizeof(val));
    return val;
}

static void enb_visor_write_s32(void *p, s32 val) {
    memcpy(p, &val, sizeof(val));
}

static u32 enb_visor_next_rand15(EnbSuitVisorState *visor) {
    visor->rng_seed = visor->rng_seed * 0x41C64E6DU + 0x3039U;
    return ((u32)((s32)visor->rng_seed >> 16)) & 0x7FFFU;
}

static EnbVisorSlotNodeView *enb_visor_get_slot(EnbSuitVisorState *visor, s32 idx) {
    void **slot_ptr = EnbPtrArray_IndexU32(visor->vp_block.ptr_array_7c, idx);
    if (*slot_ptr != NULL) {
        slot_ptr = EnbPtrArray_IndexU32(visor->vp_block.ptr_array_7c, idx);
        return *slot_ptr;
    }
    return (void *)gEnbBss_Buffer_451;
}

static void enb_visor_ensure_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbBss_Buffer_671);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void enb_visor_add_tweaker_combo(EnbTweakerFolder *folder, const void *label, const void *target_ptr) {
    EnbTweakerComboBox *combo;

    enb_visor_ensure_arena();
    combo = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x74, kEnbStr_ComboBox_3);
    if (combo != NULL) {
        const void *vt = kEnbTweakerComboS32_Vtable;
        void *mutable_target = (void *)target_ptr;
        s32 target_val = enb_visor_read_s32(target_ptr);
        s32 found_idx = -1;
        s32 idx;

        EnbTweakerIntItem_Init(combo, label, &combo->selected_idx, 0, 1, 1, 1);
        combo->base.vtable = vt;
        combo->target_ptr = mutable_target;
        combo->options = kEnbVmdOpt_OffOn;

        for (idx = 0; idx <= combo->base.max_val; idx++) {
            if (target_val == combo->options[idx].value) {
                found_idx = idx;
                break;
            }
        }
        combo->selected_idx = found_idx;
    }
    folder->vtable->add_item(folder, combo, 1);
}

static void enb_visor_add_tweaker_int(
    EnbTweakerFolder *folder,
    const void *label,
    void *target_ptr,
    s32 max_val) {
    void *item;

    enb_visor_ensure_arena();
    item = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x68, kEnbStr_Tweaker_3);
    if (item != NULL) {
        EnbTweakerIntItem_Init(item, label, target_ptr, 0, max_val, 1, 1);
    }
    folder->vtable->add_item(folder, item, 1);
}

static void enb_visor_add_tweaker_float(EnbTweakerFolder *folder, const void *label, void *target_ptr) {
    void *item;

    enb_visor_ensure_arena();
    item = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x68, kEnbStr_Tweaker_2);
    if (item != NULL) {
        EnbTweakerFloatItem_Init(item, label, target_ptr, 0, 0.0f, 1.0f, 0.01f);
    }
    folder->vtable->add_item(folder, item, 1);
}

static void enb_visor_push_quad_pair(
    EnbGifStreamCursor *cursor,
    u64 gif_lo,
    u64 gif_hi,
    u64 prim_lo,
    u64 reg_c_word,
    s32 half_x,
    s32 half_y,
    u32 tex_packed,
    s32 with_tex_reg) {
    u64 *wp = cursor->write_ptr;

    wp[0] = gif_lo;
    wp[1] = gif_hi;
    wp += 2;

    if (with_tex_reg != 0) {
        wp[0] = ((u64)0x30034000U << 32) | 0x8001U;
        wp[1] = 0x551ULL;
        wp += 2;
        wp[0] = 0x31001ULL;
        wp += 1;
        wp[0] = 0x4CULL;
        wp += 1;
        wp[0] = ((u64)0xFFFFFFU << 32) | (u64)tex_packed;
        wp += 1;
        wp[0] = 0x47ULL;
        wp += 1;
        wp[0] = prim_lo;
        wp[1] = 0x551ULL;
        wp += 2;
        wp[0] = 0ULL;
        wp[1] = reg_c_word;
        wp += 2;
    } else {
        wp[0] = ((u64)0x30034000U << 32) | 0x8001U;
        wp[1] = 0x551ULL;
        wp += 2;
        wp[0] = 0x31003ULL;
        wp += 1;
        wp[0] = 0x47ULL;
        wp += 1;
        wp[0] = prim_lo;
        wp[1] = 0x551ULL;
        wp += 2;
        wp[0] = 0ULL;
        wp[1] = 0ULL;
        wp += 2;
    }

    wp[0] = (u64)(u32)((0x800 - half_x) << 4) | ((u64)(u32)((0x800 - half_y) << 4) << 32);
    wp[1] = 0ULL;
    wp += 2;
    wp[0] = (u64)(u32)((0x800 + half_x) << 4) | ((u64)(u32)((0x800 + half_y) << 4) << 32);
    wp[1] = 0ULL;
    wp += 2;
    cursor->write_ptr = wp;
}

static void enb_visor_push_blur_sprite(EnbGifStreamCursor *cursor, u32 tex_packed, s32 w, s32 h) {
    u64 *wp = cursor->write_ptr;

    wp[0] = ((u64)0x30034000U << 32) | 0x8001U;
    wp[1] = 0x551ULL;
    wp += 2;
    wp[0] = 0x31001ULL;
    wp += 1;
    wp[0] = 0x4CULL;
    wp += 1;
    wp[0] = ((u64)0xFFFFFFU << 32) | (u64)tex_packed;
    wp += 1;
    wp[0] = 0x47ULL;
    wp += 1;
    wp[0] = ((u64)0x10000007U << 32) | 0x8002U;
    wp[1] = 0x551ULL;
    wp += 2;
    wp[0] = 0ULL;
    wp[1] = 0x80ULL;
    wp += 2;
    wp[0] = (u64)(u32)((0x800 - (w / 2)) << 4) | ((u64)(u32)((0x800 - (h / 2)) << 4) << 32);
    wp[1] = 0ULL;
    wp += 2;
    wp[1] = (u64)(u32)((w << 4) | 0) | ((u64)(u32)(h << 4) << 32);
    wp += 2;
    cursor->write_ptr = wp;
}

static u32 enb_visor_pack_tex0_lo(const void *tex_desc_raw) {
    const u8 *b = tex_desc_raw;
    u16 h0;
    u32 tbp;
    u32 tbw;
    u32 psm;

    memcpy(&h0, b, sizeof(h0));
    tbp = (u32)(h0 & 0x1FFU);
    tbw = (u32)(b[2] & 0x3FU);
    psm = (u32)(b[3] & 0x3FU);
    return tbp | (tbw << 16) | (psm << 24);
}

static void enb_visor_format_alloc_tag(char *tag_buf, const char *fmt, va_list args) {
    char *nul_slot;

    CRT__strncpy(tag_buf, kEnbStr_Empty, 0x1F);
    nul_slot = Crt_InternalHelper_091(tag_buf, 0x1F);
    *nul_slot = '\0';

    if (fmt != NULL) {
        SCE__vsnprintf(tag_buf, 0x20, fmt, args);
        nul_slot = Crt_InternalHelper_091(tag_buf, 0x1F);
        *nul_slot = '\0';
    } else {
        nul_slot = Crt_InternalHelper_091(tag_buf, 0);
        *nul_slot = '\0';
    }
}

/* 0x00238060 */
void EnbSuitVisor_SyncAlertTier(void *visor_raw) {
    EnbSuitVisorState *visor = visor_raw;
    s32 alert = visor->alert_value;

    if (alert == 0) {
        visor->alert_tier = 0;
    } else if (alert < 0x96) {
        visor->alert_tier = 1;
    } else if (alert < 0x12C) {
        visor->alert_tier = 2;
    } else {
        visor->alert_tier = 3;
    }
}

/* 0x002380C0 */
void EnbSuitVisor_StepWaveform(void *visor_raw, f32 dt) {
    EnbSuitVisorState *visor = visor_raw;
    f32 linear_t = EnbMenu_EaseLinear(visor->alert_norm);
    f32 quad_in_t = EnbMenu_EaseQuadIn(visor->alert_norm);
    f32 ease_out_t = EnbMenu_EaseOutQuad(visor->alert_norm);
    f32 ease_table[3];
    s32 clamped_alert;

    ease_table[0] = linear_t;
    ease_table[1] = quad_in_t;
    ease_table[2] = ease_out_t;

    clamped_alert = visor->alert_value;
    if (clamped_alert < 0) {
        clamped_alert = 0;
    } else if (clamped_alert > 0x168) {
        clamped_alert = 0x168;
    }
    visor->alert_norm = (f32)clamped_alert / 360.0f;

    if (visor->scan_phase == 0) {
        visor->cursor_x += visor->vel_x * dt;
        visor->cursor_y += visor->vel_y * dt;
        if (visor->cursor_x > 400.0f) {
            visor->cursor_x = 400.0f;
            EnbSuitVisor_ClearScanTrace(visor);
            return;
        }
        visor->edge_strip.points[visor->edge_strip.point_count - 1].x = visor->cursor_x;
        visor->edge_strip.points[visor->edge_strip.point_count - 1].y = visor->cursor_y;
        return;
    }

    if (visor->scan_phase == 1) {
        s32 base_rate = enb_visor_read_s32(kEnbRoData_Table_1088);
        s32 span = enb_visor_read_s32(kEnbRoData_Table_1090);
        s32 mult = enb_visor_read_s32(kEnbRoData_Table_1091);
        s32 mode_idx = enb_visor_read_s32(kEnbRoData_Table_1092);
        s32 mode_out = enb_visor_read_s32(gEnbBss_Buffer_660);
        f32 scale_in = ease_table[mode_idx];
        f32 scale_out = ease_table[mode_out];
        s32 max_jitter = (s32)((f32)span * scale_in);
        u32 rand_u = enb_visor_next_rand15(visor);
        s32 jitter = (s32)(((f32)(2 * max_jitter + 1) * (f32)rand_u) * (1.0f / 32768.0f)) - max_jitter;
        f32 raw_amp = (f32)base_rate + ((f32)mult * scale_out) + (f32)jitter;
        f32 clamped_amp = *EnbMath_ClampF32Ptr(
            (const void *)kEnbRoData_Table_1101,
            &raw_amp,
            (const void *)kEnbRoData_Table_1102);

        visor->max_amp = clamped_amp;
        visor->min_amp = -clamped_amp;
        if (clamped_amp < visor->cursor_y) {
            visor->max_amp = visor->cursor_y + 1.0f;
            visor->min_amp = -visor->max_amp;
        } else if (visor->cursor_y < -clamped_amp) {
            visor->min_amp = visor->cursor_y - 1.0f;
            visor->max_amp = -visor->min_amp;
        }

        if (visor->alert_tier == 1 || visor->alert_tier == 2 || visor->alert_tier == 3) {
            u32 r_val = enb_visor_next_rand15(visor);
            f32 speed = 10.0f + 5.0f * visor->alert_norm + 6.0f * (f32)r_val * (1.0f / 32768.0f);
            visor->vel_y = visor->max_amp * speed;
        }

        visor->edge_strip.points[visor->edge_strip.point_count].x = visor->cursor_x;
        visor->edge_strip.points[visor->edge_strip.point_count].y = visor->cursor_y;
        visor->edge_strip.point_count++;
        visor->scan_phase = 2;
    }

    if (visor->alert_value == 0) {
        s32 count = visor->edge_strip.point_count;
        f32 candidate;
        f32 clamped;

        visor->edge_strip.points[count - 1].x = visor->cursor_x;
        visor->edge_strip.points[count - 1].y = visor->cursor_y;
        visor->edge_strip.points[count].x = visor->cursor_x;
        visor->edge_strip.points[count].y = visor->cursor_y;
        visor->edge_strip.point_count++;

        count = visor->edge_strip.point_count;
        visor->edge_strip.points[count - 1].x = visor->cursor_x;
        visor->edge_strip.points[count - 1].y = 0.0f;
        visor->edge_strip.points[count].x = visor->cursor_x;
        visor->edge_strip.points[count].y = 0.0f;
        visor->edge_strip.point_count++;

        candidate = visor->cursor_x + visor->vel_x * dt;
        visor->cursor_x = candidate;
        visor->cursor_y += visor->vel_y * dt;
        clamped = *EnbMath_ClampF32Ptr(
            (const void *)kEnbRoData_Table_1103,
            &visor->cursor_x,
            (const void *)kEnbRoData_Table_1104);
        visor->cursor_x = clamped;
        visor->scan_phase = 0;
        visor->cursor_y = 0.0f;
        visor->vel_y = 0.0f;
        return;
    }

    {
        s32 hit = 0;

        while (hit == 0) {
            EnbVisorPoint2f next_pt;
            f32 step_dt;

            next_pt.x = visor->cursor_x + visor->vel_x * dt;
            next_pt.y = visor->cursor_y + visor->vel_y * dt;
            step_dt = EnbGhostHud_EvalScrollRate(visor, &next_pt, &visor->cursor_x);

            if (step_dt == 0.0f) {
                visor->cursor_x = next_pt.x;
                visor->cursor_y = next_pt.y;
                hit = 1;
            }
            dt -= step_dt;
            if (dt < 0.0f) {
                hit = 1;
            }

            if (visor->clip_edge_hit != 0) {
                visor->cursor_x += visor->vel_x * step_dt;
                visor->cursor_y += visor->vel_y * step_dt;
                if (visor->clip_edge_hit == 2) {
                    visor->vel_y = -visor->vel_y;
                    if (visor->max_amp <= 10.0f) {
                        visor->scan_phase = 3;
                    }
                    {
                        const f32 *tier_pair = (const void *)kEnbRoData_Table_1094;
                        s32 pair_idx = (visor->alert_tier - 1) * 4;
                        f32 tier_x = tier_pair[pair_idx];
                        f32 tier_y = tier_pair[pair_idx + 1];
                        u32 rand_u = enb_visor_next_rand15(visor);
                        f32 cand_x = tier_x + (-tier_y + (2.0f * tier_y) * (f32)rand_u * (1.0f / 32768.0f));
                        f32 scaled;

                        EnbMath_ClampF32Ptr((const void *)kEnbRoData_Table_1105, &cand_x, (const void *)kEnbRoData_Table_1106);
                        scaled = visor->max_amp * tier_x;
                        visor->max_amp = *EnbMath_ClampF32Ptr(
                            (const void *)kEnbRoData_Table_1107,
                            &scaled,
                            (const void *)kEnbRoData_Table_1108);
                    }
                } else if (visor->clip_edge_hit == 1) {
                    visor->vel_y = -visor->vel_y;
                    visor->min_amp = -visor->max_amp;
                } else if (visor->clip_edge_hit == 4) {
                    visor->cursor_y = 0.0f;
                    visor->vel_y = 0.0f;
                    visor->scan_phase = 0;
                } else if (visor->clip_edge_hit == 3) {
                    EnbSuitVisor_ClearScanTrace(visor);
                    hit = 1;
                }

                visor->edge_strip.points[visor->edge_strip.point_count - 1].x = visor->cursor_x;
                visor->edge_strip.points[visor->edge_strip.point_count - 1].y = visor->cursor_y;
                visor->edge_strip.points[visor->edge_strip.point_count].x = visor->cursor_x;
                visor->edge_strip.points[visor->edge_strip.point_count].y = visor->cursor_y;
                visor->edge_strip.point_count++;
            }
        }

        visor->edge_strip.points[visor->edge_strip.point_count - 1].x = visor->cursor_x;
        visor->edge_strip.points[visor->edge_strip.point_count - 1].y = visor->cursor_y;
    }
}

/* 0x002387E0 */
void EnbSuitVisor_UpdateDigitWidgets(void *visor_raw) {
    EnbSuitVisorState *visor = visor_raw;
    s32 val = visor->alert_value;
    s32 digits[3];
    s32 i;

    digits[0] = val / 100;
    digits[1] = (val % 100) / 10;
    digits[2] = (val % 100) % 10;

    if (digits[0] == 0) {
        digits[0] = -1;
        if (digits[1] == 0) {
            digits[1] = -1;
        }
    }

    for (i = 0; i < 3; i++) {
        EnbVisorSlotNodeView *node = enb_visor_get_slot(visor, i + 4);

        if (digits[i] >= 0) {
            s32 tile_wh2i[2];
            s32 cols_pair[2];
            const f32 *vis_pos = (const void *)kEnbRoData_Table_1084;

            node->disp_pos[0] = vis_pos[0];
            node->disp_pos[1] = vis_pos[1];
            node->disp_pos[2] = vis_pos[2];
            cols_pair[0] = 9;
            cols_pair[1] = 2;
            tile_wh2i[0] = 0x0E;
            tile_wh2i[1] = 0x13;
            EnbMenuWidget_SetTileFrame(node, digits[i], tile_wh2i, cols_pair);
        } else {
            const f32 *hide_pos = (const void *)gEnbGp_State_41;

            node->disp_pos[0] = hide_pos[0];
            node->disp_pos[1] = hide_pos[1];
            node->disp_pos[2] = hide_pos[2];
        }
    }
}

/* 0x002389D0 */
void *EnbSuitVisor_Construct(void *visor_raw) {
    EnbSuitVisorState *visor = visor_raw;

    visor->vtable = gEnbData_Table_439;
    EnbGhostWorldRegionNode_Construct(&visor->vp_block);
    *(const void **)&visor->vp_block = gEnbData_Table_147;
    EnbChannelDescriptor_Init((void *)&visor->vp_block.ptr_array_7c);
    EnbInlineByteStream_Init((void *)&visor->vp_block.inline_stream_2a8);
    EnbGhostRegionTable7c_Construct((void *)&visor->vp_block.region_table_3c0);
    EnbGhostCamAuxRect_Init((void *)&visor->vp_block.aux_rect_50c);
    EnbDrawViewport_Construct(&visor->vp_block);

    visor->rng_seed = 0U;
    visor->edge_strip.vtable = gEnbData_Table_437;
    visor->edge_strip.points = visor->edge_strip.points_buf;
    visor->edge_strip.point_count = 0;
    visor->edge_strip.capacity = 0x80;
    visor->edge_strip.vtable = gEnbData_Table_438;

    visor->res_buf_9d4.vtable = kEnbSceneLinkCursor_Vtable;
    visor->res_buf_9d4.buf_data = 0U;
    visor->res_buf_9d4.buf_size = 0U;
    visor->res_buf_9d4.buf_owned = 0U;
    visor->res_buf_9d4.entry_data = 0U;
    visor->res_buf_9d4.entry_count = 0U;
    visor->res_buf_9d4.vtable = &kEnbMiBase_Vtable;
    visor->tween_9ec.vtable = (const void *)kEnbGhostRegionNode_Vtable;
    EnbMenuTween_Init(&visor->tween_9ec);

    EnbSuitVisor_ResetCounters(visor);

    visor->param_9a0 = 0x00010000U;
    visor->tier_tints[0].rgba = (1U << 31) | 0x0080U;
    visor->tier_tints[0].scale = 0.0f;
    visor->tier_tints[0].rate = 0xB4;
    visor->tier_tints[1].rgba = (1U << 31) | 0x8000U;
    visor->tier_tints[1].scale = 0.5f;
    visor->tier_tints[1].rate = 0x64;
    visor->tier_tints[2].rgba = (1U << 31) | 0x8080U;
    visor->tier_tints[2].scale = 0.7f;
    visor->tier_tints[2].rate = 0x0A;
    visor->tier3_rgba = (1U << 31) | 0x0080U;
    visor->tier3_scale = 1.0f;
    return visor;
}

/* 0x00238B60 */
void EnbSuitVisor_RegisterTweaker(void *visor_raw, EnbTweakerFolder *folder) {
    EnbSuitVisorState *visor = visor_raw;
    (void)visor;
    enb_visor_add_tweaker_combo(folder, kEnbRoData_Table_2566, kEnbRoData_Table_1086);
    enb_visor_add_tweaker_combo(folder, kEnbRoData_Table_2567, gEnbBss_Buffer_659);
    enb_visor_add_tweaker_combo(folder, kEnbRoData_Table_2568, gEnbBss_Buffer_658);
    enb_visor_add_tweaker_combo(folder, kEnbRoData_Table_2569, kEnbRoData_Table_1087);
    enb_visor_add_tweaker_int(folder, kEnbRoData_Table_2570, kEnbRoData_Table_1088, 0x64);
    enb_visor_add_tweaker_int(folder, kEnbRoData_Table_2571, kEnbRoData_Table_1089, 0x64);
    enb_visor_add_tweaker_int(folder, kEnbRoData_Table_2572, kEnbRoData_Table_1090, 0x64);
    enb_visor_add_tweaker_int(folder, kEnbRoData_Table_2573, kEnbRoData_Table_1091, 0x64);
    enb_visor_add_tweaker_int(folder, kEnbRoData_Table_2574, gEnbBss_Buffer_660, 1);
    enb_visor_add_tweaker_int(folder, kEnbRoData_Table_2575, kEnbRoData_Table_1092, 1);
    enb_visor_add_tweaker_float(folder, kEnbRoData_Table_2576, (void *)kEnbRoData_Table_1094);
    enb_visor_add_tweaker_float(folder, kEnbRoData_Table_2577, (void *)kEnbRoData_Table_1095);
    enb_visor_add_tweaker_float(folder, kEnbRoData_Table_2578, (void *)kEnbRoData_Table_1096);
    enb_visor_add_tweaker_float(folder, kEnbRoData_Table_2580, (void *)kEnbRoData_Table_1098);
    enb_visor_add_tweaker_float(folder, kEnbRoData_Table_2582, kEnbRoData_Table_1093);
}

/* 0x002398A0 */
void EnbSuitVisor_Render(void *visor_raw, void *viewport_raw) {
    EnbSuitVisorState *visor = visor_raw;
    EnbDrawViewport *vp = viewport_raw;
    EnbVisorSlotNodeView *slot0 = enb_visor_get_slot(visor, 0);
    s32 tex_w = slot0->tex_w;
    s32 tex_h = slot0->tex_half_h;
    s32 pos_x = slot0->pos_x;
    s32 pos_y = slot0->pos_y;
    EnbGifStreamCursor *cursor;

    if (enb_visor_read_s32(kEnbRoData_Table_1086) != 0) {
        EnbScreenTexDesc tex_desc;
        EnbScreenTexDesc popped_desc;
        EnbVec4f origin_vec4;
        EnbVec3f *origin_vec3;
        s32 buf_w;
        s32 buf_h;
        u32 tex_packed;

        cursor = vp->gif_cursor;
        gEnbBss_Buffer_661 = 0x100;
        gEnbBss_Buffer_662 = 0x80;
        gEnbBss_Buffer_667 = 8;
        gEnbBss_Buffer_668 = 7;
        gEnbBss_Buffer_669 = 4;

        EnbGs_CalcColorBufferSize(0x200U, 0x1C0U, 0U);
        EnbGs_CalcDepthBufferSize(0x200U, 0x1C0U, 0x3AU);
        EnbGs_CalcColorBufferSize((u32)gEnbBss_Buffer_661, (u32)gEnbBss_Buffer_662, 0U);

        gEnbBss_Buffer_664 = 0;
        gEnbBss_Buffer_663 = 0x1DC;
        gEnbBss_Buffer_665 = 0x1EC;
        gEnbBss_Buffer_666 = 0x3A;

        EnbScreenTexDesc_Init(
            &tex_desc,
            0x3A0001ECU,
            0,
            gEnbBss_Buffer_661,
            gEnbBss_Buffer_662,
            1ULL);
        *--vp->tex_stack_top = tex_desc;
        EnbDrawViewport_PushRenderTarget(&tex_desc, vp, 0);
        EnbDrawViewport_UpdateProjection(
            vp,
            (f32)gEnbBss_Buffer_661 / 512.0f,
            (f32)gEnbBss_Buffer_662 / 448.0f,
            1.0f);

        buf_w = gEnbBss_Buffer_661;
        buf_h = gEnbBss_Buffer_662;
        enb_visor_push_quad_pair(
            cursor,
            ((u64)0x10000006U << 32) | 0x8001U,
            ((u64)0x50000006U << 32) | 0x0EU,
            ((u64)0x10000006U << 32) | 0x8001U,
            0ULL,
            buf_w / 2,
            buf_h / 2,
            0U,
            0);

        tex_packed = enb_visor_pack_tex0_lo(vp->tex_stack_top);
        enb_visor_push_quad_pair(
            cursor,
            ((u64)0x10000007U << 32) | 0x8001U,
            ((u64)0x50000007U << 32) | 0x0EU,
            ((u64)0x10000002U << 32) | 0x8001U,
            ((u64)0x50000002U << 32) | 0x0EU,
            buf_w / 2,
            buf_h / 2,
            tex_packed,
            1);

        EnbScreenTexDesc_PopCopy(&popped_desc, &vp->tex_stack_top);
        EnbDrawViewport_PushRenderTargetSwapped(vp, EnbScreenTexDescPtr_Deref(&vp->tex_stack_top), 0);
        origin_vec3 = (void *)EnbScreenTexDesc_GetOriginPtr(EnbScreenTexDescPtr_Deref(&vp->tex_stack_top));
        EnbVec4_CopyFromVec3(&origin_vec4, origin_vec3);
        EnbDrawViewport_UpdateProjVec(vp, &origin_vec4);
    }

    if (enb_visor_read_s32(kEnbRoData_Table_1086) != 0) {
        vp->gs_offset_x = 0x800 - (pos_x / 2) - tex_w;
        vp->gs_offset_y = 0x800 - (pos_y / 2) - tex_h;
    }

    if (enb_visor_read_s32(gEnbBss_Buffer_659) == 0) {
        EnbDebugQuad_DrawBox(&visor->vp_block, vp, 0);
        EnbSceneResList_BindSlotTex(&visor->vp_block, vp, 1U);
        EnbGhostHud_DrawTrailRibbon(visor, vp, &visor->edge_strip);
    }

    if (enb_visor_read_s32(kEnbRoData_Table_1086) != 0 &&
        enb_visor_read_s32(kEnbRoData_Table_1087) != 0) {
        u32 tex_packed = enb_visor_pack_tex0_lo(vp->tex_stack_top);
        enb_visor_push_blur_sprite(vp->gif_cursor, tex_packed, gEnbBss_Buffer_661, gEnbBss_Buffer_662);
    }

    if (gEnbBss_Buffer_670 == 0) {
        const char *folder_name = (const void *)kEnbRoData_Table_2583;
        u32 mem_scope = 0U;
        void *folder;

        EnbMemTracker_TagPtr(&mem_scope, folder_name);
        folder = EnbTweakerFolder_Create(gEnbMenu_VmdDebugRootPtr, folder_name);
        EnbSuitVisor_RegisterTweaker(visor, folder);
        gEnbBss_Buffer_670 = 1;
        EnbMemTracker_DetachScope(&mem_scope, -1);
    }

    if (enb_visor_read_s32(gEnbBss_Buffer_658) != 0) {
        EnbVramViewer_Render(gEnbGp_State_76, viewport_raw);
    }
}

/* 0x0023A140 */
void EnbSuitVisor_SetHudHidden(void *visor_raw, s32 hidden) {
    (void)visor_raw;
    enb_visor_write_s32(gEnbBss_Buffer_659, (hidden == 0) ? 1 : 0);
}

/* 0x0023A160 */
void EnbSuitVisor_ResetState(void *visor_raw) {
    EnbSuitVisorState *visor = visor_raw;
    const f32 *tint = (const void *)kEnbRoData_Table_1100;

    EnbMenuTween_Init(&visor->tween_9ec);
    visor->tween_9ec.color_a = (f32)((1U << 31) | 0x00808080U);
    visor->tween_9ec.color_b = 0.0f;
    visor->tween_9ec.flags_06 = (u8)((visor->tween_9ec.flags_06 & (u8)(~4U)) | 4U);
    visor->fade_duration_a40 = enb_visor_read_f32(kEnbRoData_Table_1093);
    visor->tween_9ec.tint_vec[0] = tint[0];
    visor->tween_9ec.tint_vec[1] = tint[1];
    enb_visor_write_f32(&visor->tween_9ec.tint_vec[2], tint[2]);
    visor->tween_9ec.anim_active = 1U;
}

/* 0x0023A200 */
void EnbSuitVisor_Step(void *visor_raw, f32 dt) {
    EnbSuitVisorState *visor = visor_raw;
    EnbVisorSlotNodeView *slot0;

    EnbSuitVisor_StepWaveform(visor, dt);
    EnbSuitVisor_UpdateDigitWidgets(visor);

    if (visor->tween_9ec.anim_active != 0U) {
        u32 cur_rgba = 0U;
        u32 tier_rgba;
        s32 r;
        s32 g;
        s32 b;
        s32 a;
        const s32 *min_p = (const void *)kEnbRoData_Table_1110;
        const s32 *max_p = (const void *)kEnbRoData_Table_1109;
        u32 packed;

        visor->tween_9ec.vtable->step_tween(&visor->tween_9ec, dt);
        visor->tween_9ec.vtable->get_rgba(&visor->tween_9ec, &cur_rgba);
        tier_rgba = visor->tier_tints[visor->alert_tier].rgba;

        r = (s32)((cur_rgba & 0xFFU) + (tier_rgba & 0xFFU));
        g = (s32)(((cur_rgba >> 8) & 0xFFU) + ((tier_rgba >> 8) & 0xFFU));
        b = (s32)(((cur_rgba >> 16) & 0xFFU) + ((tier_rgba >> 16) & 0xFFU));
        a = (s32)(((cur_rgba >> 24) & 0xFFU) + ((tier_rgba >> 24) & 0xFFU));

        a = *EnbMath_ClampS32Ptr(min_p, &a, max_p);
        b = *EnbMath_ClampS32Ptr(min_p, &b, max_p);
        g = *EnbMath_ClampS32Ptr(min_p, &g, max_p);
        r = *EnbMath_ClampS32Ptr(min_p, &r, max_p);

        packed = ((u32)(a & 0xFF) << 24) |
                 ((u32)(b & 0xFF) << 16) |
                 ((u32)(g & 0xFF) << 8) |
                 (u32)(r & 0xFF);
        slot0 = enb_visor_get_slot(visor, 0);
        slot0->rgba_14 = packed;
        return;
    }

    slot0 = enb_visor_get_slot(visor, 0);
    slot0->rgba_14 = visor->tier_tints[visor->alert_tier].rgba;
}

/* 0x0023A430 */
void EnbWorldGraphB_ReleaseNodes(void *graph_b) {
    EnbSuitVisorState *visor = graph_b;

    EnbSceneResList_Cleanup(&visor->vp_block);
    EnbSceneResHeader_ResetBuf(&visor->res_buf_9d4);
}

/* 0x0023A460 */
void EnbSuitVisor_ClearScanTrace(void *visor_raw) {
    EnbSuitVisorState *visor = visor_raw;
    s32 idx;

    visor->scan_phase = 0;
    visor->clip_edge_hit = 0;
    visor->cursor_x = 0.0f;
    visor->cursor_y = 0.0f;
    visor->vel_y = 0.0f;
    visor->max_amp = 0.0f;
    visor->min_amp = 0.0f;
    visor->edge_strip.point_count = 0;

    for (idx = 0; idx < 2; idx++) {
        visor->edge_strip.points[visor->edge_strip.point_count].x = 0.0f;
        visor->edge_strip.points[visor->edge_strip.point_count].y = 0.0f;
        visor->edge_strip.point_count++;
    }
}

/* 0x0023A4D0 */
void EnbSuitVisor_ResetCounters(void *visor_raw) {
    EnbSuitVisorState *visor = visor_raw;
    visor->alert_value = 0;
    visor->alert_norm = 0.0f;
    visor->viewport_w_f = 0.0f;
    visor->viewport_half_h_f = 0.0f;
    visor->tex_w = 0;
    visor->tex_half_h = 0;
    visor->vel_x = 0.0f;
    visor->vel_y = 0.0f;
    visor->alert_tier = 0;
    EnbSuitVisor_ClearScanTrace(visor);
}

/* 0x0023A500 */
void EnbSuitVisor_Init(void *visor_raw) {
    EnbSuitVisorState *visor = visor_raw;
    char path_buf[256];
    char cfg_buf[256];
    const char *formatted;
    EnbVisorSlotNodeView *slot0;
    s32 tex_w;
    s32 tex_h;
    s32 pos_x;
    s32 pos_y;
    s32 tmp_val;
    f32 tmp_f;
    f32 *tier_pair;
    s32 i;

    EnbSuitVisor_ResetCounters(visor);

    formatted = EnbPathStatic_Format(path_buf, 1, kEnbStr_pQ);
    EnbSceneResList_LoadFromPath(&visor->vp_block, formatted, 0);
    formatted = EnbPathStatic_Format(cfg_buf, 1, *(const void *const *)(const void *)kEnbRoData_Table_1085);
    EnbSceneResList_LoadPackedBuf(&visor->res_buf_9d4, formatted);

    slot0 = enb_visor_get_slot(visor, 0);
    tex_w = slot0->tex_w;
    tex_h = slot0->tex_half_h;
    slot0 = enb_visor_get_slot(visor, 0);
    pos_x = slot0->pos_x;
    pos_y = slot0->pos_y;

    visor->tex_w = tex_w;
    visor->tex_half_h = tex_h + (pos_y / 2);
    visor->viewport_w_f = (f32)pos_x;
    visor->viewport_half_h_f = (f32)pos_y / 2.0f;

    EnbSceneResList_CopyVecItemZ(&tmp_val, &visor->res_buf_9d4, 0);
    enb_visor_write_s32(kEnbRoData_Table_1088, tmp_val);
    EnbSceneResList_CopyVecItemZ(&tmp_val, &visor->res_buf_9d4, 1);
    enb_visor_write_s32(kEnbRoData_Table_1089, tmp_val);
    EnbSceneResList_CopyVecItemZ(&tmp_val, &visor->res_buf_9d4, 2);
    enb_visor_write_s32(kEnbRoData_Table_1090, tmp_val);
    EnbSceneResList_CopyVecItemZ(&tmp_val, &visor->res_buf_9d4, 3);
    enb_visor_write_s32(kEnbRoData_Table_1091, tmp_val);
    EnbSceneResList_CopyVecItemZ(&tmp_val, &visor->res_buf_9d4, 4);
    enb_visor_write_s32(gEnbBss_Buffer_660, tmp_val);
    EnbSceneResList_CopyVecItemZ(&tmp_val, &visor->res_buf_9d4, 5);
    enb_visor_write_s32(kEnbRoData_Table_1092, tmp_val);

    tier_pair = (void *)kEnbRoData_Table_1094;
    for (i = 0; i < 3; i++) {
        EnbSceneResList_CopyVecItemZ(&tmp_f, &visor->res_buf_9d4, 6 + i * 2);
        tier_pair[i * 4] = tmp_f;
        EnbSceneResList_CopyVecItemZ(&tmp_f, &visor->res_buf_9d4, 7 + i * 2);
        tier_pair[i * 4 + 1] = tmp_f;
    }

    EnbSceneResList_CopyVecItemZ(&tmp_f, &visor->res_buf_9d4, 12);
    enb_visor_write_f32(kEnbRoData_Table_1093, tmp_f);
}

/* 0x0023A790 */
void EnbSuitVisor_ClearSlotRefs(void *visor_raw) {
    EnbSuitVisorState *visor = visor_raw;
    s32 i;

    for (i = 0; i < 2; i++) {
        void **slot = EnbSuitVisor_GetSlotPtrAt(visor->tween_9ec.slots_4c, i);
        if (*slot != NULL) {
            EnbVisorRootFolderObj *root = gEnbMenu_VmdDebugRootPtr;
            slot = EnbSuitVisor_GetSlotPtrAt(visor->tween_9ec.slots_4c, i);
            root->vtable->remove_item(root, *slot);
        }
    }
    memset(visor->tween_9ec.slots_4c, 0, sizeof(visor->tween_9ec.slots_4c));
}

/* 0x0023A850 */
const EnbGhostManipRouteTable *EnbGhostRouteTable_FindByName(void *data_loader, const char *name_str) {
    const EnbVisorRouteTableData *loader = data_loader;
    s32 target_id = 0;
    const s32 *it = loader->route_ids;
    const s32 *end = it + loader->route_count;
    const EnbGhostManipRouteTable *entry = loader->route_entries;

    SCE__sscanf(name_str, (const void *)kEnbRoData_Table_2588, &target_id);
    while (it != end) {
        const EnbVisorRouteCopyView *view = (const void *)entry;
        if (view->route_id == target_id) {
            return entry;
        }
        it++;
        entry++;
    }
    return (const void *)kEnbRoData_Table_2584;
}

/* 0x0023A8E0 */
const EnbItemTableEntry *EnbItemTable_FindEntry(const void *item_table, s32 item_id) {
    const EnbVisorRouteTableData *loader = item_table;
    s32 key;
    const s32 *begin;
    const s32 *end;
    const s32 *found;

    if (item_id < 0xC8 || item_id >= 0x12C) {
        return (const void *)kEnbRoData_Table_2584;
    }

    key = item_id - 0xC8;
    begin = loader->route_ids;
    end = begin + loader->route_count;
    found = Crt_InternalHelper_094((void *)begin, (void *)end, &key);
    if (found == end || *found != key) {
        return (const void *)kEnbRoData_Table_2584;
    }

    return (const void *)&loader->route_entries[(s32)(found - begin)];
}

/* 0x0023B6A0 */
void *EnbGhostRouteIter_Init(void *iter_raw, void *id_ptr, void *entry_ptr) {
    EnbVisorRouteIter *iter = iter_raw;
    iter->id_ptr = id_ptr;
    iter->entry_ptr = entry_ptr;
    return iter;
}

/* 0x0023B6B0 */
EnbGhostManipRouteTable *EnbGhostRouteVec_Data(void *vec_raw) {
    EnbVisorRouteTableVec *vec = vec_raw;
    return vec->items;
}

/* 0x0023B6C0 */
void EnbGhostRouteVec_InsertAt(void *vec_raw, s32 idx, const EnbGhostManipRouteTable *entry) {
    EnbVisorRouteTableVec *vec = vec_raw;
    s32 i;

    for (i = vec->count; idx < i; i--) {
        EnbGhostRouteEntry_CopyAssign(&vec->items[i], &vec->items[i - 1]);
    }
    EnbGhostRouteEntry_CopyAssign(&vec->items[idx], entry);
    vec->count++;
}

/* 0x0023B780 */
EnbGhostManipRouteTable *EnbGhostRouteEntry_CopyAssign(EnbGhostManipRouteTable *dst, const EnbGhostManipRouteTable *src) {
    EnbVisorRouteCopyView *dst_v = (void *)dst;
    const EnbVisorRouteCopyView *src_v = (const void *)src;
    s32 i;

    CRT__strcpy(dst_v->name, src_v->name);
    dst_v->flags = src_v->flags;
    dst_v->route_id = src_v->route_id;
    for (i = 0; i < 28; i++) {
        dst_v->vals[i] = src_v->vals[i];
    }
    return dst;
}

/* 0x0023B8B0 */
EnbGhostManipRouteTable *EnbGhostRouteVec_At(void *vec_raw, s32 idx) {
    EnbVisorRouteTableVec *vec = vec_raw;
    return &vec->items[idx];
}

/* 0x0023B8D0 */
EnbGhostManipRouteTable *EnbGhostRouteEntry_CopyFields(EnbGhostManipRouteTable *dst, const EnbGhostManipRouteTable *src) {
    EnbVisorRouteCopyView *dst_v = (void *)dst;
    const EnbVisorRouteCopyView *src_v = (const void *)src;
    s32 i;

    for (i = 0; i < 16; i++) {
        dst_v->name[i * 2] = src_v->name[i * 2];
        dst_v->name[i * 2 + 1] = src_v->name[i * 2 + 1];
    }
    dst_v->flags = src_v->flags;
    dst_v->route_id = src_v->route_id;
    for (i = 0; i < 28; i++) {
        dst_v->vals[i] = src_v->vals[i];
    }
    return dst;
}

/* 0x0023BA00 */
void EnbGhostRouteVec_Init(void *vec_raw, s32 capacity) {
    EnbVisorRouteTableVec *vec = vec_raw;
    EnbGhostRouteVec_AllocStorage(&vec->storage, capacity, kEnbStr_TMemory_d_29, capacity);
    if (capacity > 0) {
        vec->items = vec->storage.data;
        vec->count = 0;
        vec->capacity = capacity;
    }
}

/* 0x0023BA60 */
s32 EnbGhostRouteVec_AllocStorage(EnbArrayStorage *arr, s32 count, const char *fmt, ...) {
    char tag_buf[32];
    va_list args;

    if (arr->owned != 0U) {
        if (arr->data != NULL) {
            EnbMemoryArena_Delete((u8 *)arr->data - 0x10);
        }
        arr->owned = 0U;
    }
    arr->data = NULL;
    arr->capacity = 0;

    if (count > 0) {
        void *raw_mem;

        va_start(args, fmt);
        enb_visor_format_alloc_tag(tag_buf, fmt, args);
        va_end(args);

        raw_mem = EnbMemoryArena_OpNew((u32)(count * 0x98 + 0x10), tag_buf);
        arr->data = CRT____construct_new_array(
            raw_mem,
            EnbGhostRouteEntry_Construct,
            NULL,
            0x98,
            count);
        arr->capacity = count;
        arr->owned = 1U;
    }

    return (arr->data != NULL) ? 1 : 0;
}

/* 0x0023BBE0 */
EnbGhostManipRouteTable *EnbGhostRouteEntry_Construct(EnbGhostManipRouteTable *entry) {
    EnbVisorRouteCopyView *view = (void *)entry;
    char *nul_slot;

    CRT__strncpy(view->name, kEnbStr_Empty, 0x1F);
    nul_slot = Crt_InternalHelper_091(view->name, 0x1F);
    *nul_slot = '\0';
    return entry;
}

/* 0x0023BC40 */
void **EnbSuitVisor_GetSlotPtrAt(void **slots, s32 idx) {
    return &slots[idx];
}
