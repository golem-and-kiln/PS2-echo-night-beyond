#include "menu/menu_fade_ctrl.h"
#include "menu/title_viewport_res.h"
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

/* External callees not yet in game_protos.h */
extern void EnbScrollSlot_BeginSlide(void *slot_raw, void *interp_raw);
extern void *EnbMenuPanel_IndexSlot4(void *arr_raw, s32 idx);
extern void EnbMenuWidget_InitState(void *widget_raw, void *anim_state_raw, s32 is_disabled);

static const f32 kMenuZeroF = 0.0f;
static const f32 kMenuOneF = 1.0f;
static const f32 kMenuByteMaxF = 255.0f;

static f32 EnbMenuFade_EvalEase(s32 mode, f32 t) {
    static const EnbMenuEaseFn s_ease_fns[7] = {
        EnbMenu_EaseZero,
        EnbMenu_EaseLinear,
        EnbMenu_EaseQuadIn,
        EnbMenu_EaseInvLinear,
        EnbMenu_EaseOutQuad,
        EnbMenu_EaseZero,
        EnbMenu_EaseOne
    };

    return s_ease_fns[mode](t);
}

static f32 EnbMenuFade_Clamp01(f32 val) {
    f32 local_val = val;
    const f32 *clamped = EnbMath_ClampF32Ptr(&kMenuZeroF, &local_val, &kMenuOneF);

    return *clamped;
}

static u32 EnbMenuFade_LerpRgbaWord(u32 from_rgba, u32 to_rgba, f32 t) {
    u32 shifts[4] = { 0U, 8U, 16U, 24U };
    u32 out_bytes[4];
    s32 i;

    for (i = 0; i < 4; i++) {
        u32 shift = shifts[i];
        s32 a = (s32)((from_rgba >> shift) & 0xFFU);
        s32 b = (s32)((to_rgba >> shift) & 0xFFU);
        f32 f = (f32)a + ((f32)(b - a) * t);
        const f32 *clamped = EnbMath_ClampF32Ptr(&kMenuZeroF, &f, &kMenuByteMaxF);
        out_bytes[i] = ((u32)*clamped) & 0xFFU;
    }

    return out_bytes[0] | (out_bytes[1] << 8) | (out_bytes[2] << 16) | (out_bytes[3] << 24);
}

/* 0x00200D00 */
s32 EnbMenuFade_StepTimer(void *fade_raw, f32 dt) {
    EnbMenuFadeCtrl *fade = fade_raw;

    if (fade->timer == fade->duration) {
        return 0;
    }

    fade->timer += dt;
    if (fade->timer >= fade->duration) {
        fade->timer = fade->duration;
        if (fade->callback_obj != NULL && Sce_InternalHelper_108(&fade->callback) != 0) {
            CRT____ptmf_scall(fade->callback_obj, &fade->callback);
        }
    }

    return 1;
}

/* 0x00200D90 */
void EnbMenuFade_Start(void *fade_raw, void *panel_raw, u32 flags) {
    EnbMenuFadeCtrl *fade = fade_raw;
    EnbSceneResList *panel = panel_raw;
    EnbMenuFadeTarget *target = fade->target;
    s32 node_count;
    u32 mask;
    s32 shift;
    s32 i;
    f32 neg_delay;

    if (target == NULL) {
        return;
    }

    node_count = target->node_count;
    CRT__memset(fade->bound_nodes, 0, 0x100);
    mask = 0U;

    if ((flags & (1U << 31)) != 0U) {
        s32 slot_idx = (s32)((flags & 0x7FFFFFFFU) + 4U);
        mask = 16U << (flags & 0x1FU);
        fade->duration = fade->fade_slots[slot_idx].duration;
        for (i = 0; i < node_count; i++) {
            EnbMenuAnimLayout *layout = fade->states[i].layout;
            if ((mask & layout->flags) != 0U) {
                fade->duration += layout->extra_dur;
                break;
            }
        }
    }

    if (flags == 2U) {
        mask = 2U;
        fade->duration = target->fade_out_dur;
    } else if (flags == 1U) {
        mask = 1U;
        fade->duration = target->fade_in_dur;
    }

    fade->active_flags = flags;
    if (fade->duration == 0.0f) {
        return;
    }

    fade->timer = 0.0f;
    shift = 0;
    {
        s32 bit = 1;
        while (bit < (s32)mask) {
            bit <<= 1;
            shift++;
        }
    }

    neg_delay = -fade->fade_slots[shift].step_delay;
    for (i = 0; i < node_count; i++) {
        EnbMenuAnimState *st = &fade->states[i];
        EnbMenuAnimLayout *layout = st->layout;

        if ((mask & layout->flags) != 0U) {
            s32 reverse_dir = (flags != 1U) && ((layout->flags & 2U) != 0U) && ((layout->flags & 4U) != 0U);
            EnbMenuFade_ResetKeyIndices(st, reverse_dir ? 1 : 0);

            if (layout->grid_slot != -1) {
                void **node_slot = EnbMenuPanel_IndexSlot4(fade->bound_nodes, layout->grid_slot);
                *node_slot = st;
            }

            if (layout->subpanel_slot_idx >= 0) {
                void **child_slot = EnbTitleViewport_IndexPtrSlot(panel->child_slots, layout->subpanel_slot_idx);
                EnbScrollSlot_BeginSlide(*child_slot, st);
            } else if (layout->widget_ref_idx >= 0) {
                void **arr_slot = EnbPtrArray_IndexU32(panel->res_slots, layout->widget_ref_idx);
                void *widget_ptr = (*arr_slot != NULL) ? *arr_slot : gEnbBss_Buffer_451;
                s32 is_disabled = ((layout->active_flags_18 & 1U) == 0U) ? 1 : 0;

                EnbMenuWidget_InitState(widget_ptr, st, is_disabled);
                if ((mask & 6U) != 0U) {
                    u8 *wbytes = (*arr_slot != NULL) ? *arr_slot : gEnbBss_Buffer_451;
                    void *delay_raw = wbytes + 0x64;
                    f32 *delay_ptr = delay_raw;
                    *delay_ptr = neg_delay;
                }
            } else {
                EnbTitleViewport_DispatchListPtmf(panel_raw, 9, st);
            }
        }
    }

    for (i = 0; i < target->trigger_count; i++) {
        EnbMenuFadeTrigger *trig = &fade->triggers_08[i];
        if ((trig->mask_flags & mask) != 0U) {
            void **arr_slot = EnbPtrArray_IndexU32(panel->res_slots, trig->slot_idx);
            u8 *wbytes = (*arr_slot != NULL) ? *arr_slot : gEnbBss_Buffer_451;
            void *delay_raw = wbytes + 0x64;
            f32 *delay_ptr = delay_raw;
            if ((mask & 6U) != 0U) {
                *delay_ptr += trig->value;
            } else {
                *delay_ptr = -trig->value;
            }
        }
    }
}

/* 0x002011B0 */
void EnbMenuFade_ResetKeyIndices(void *state_raw, s32 forward_flag) {
    EnbMenuAnimState *st = state_raw;

    if (forward_flag != 0) {
        EnbMenuAnimLayout *layout = st->layout;
        st->uv_idx = (layout->uv_key_count - 2 >= 0) ? (layout->uv_key_count - 2) : 0;
        st->color1_idx = (layout->color1_key_count - 2 >= 0) ? (layout->color1_key_count - 2) : 0;
        st->color2_idx = (layout->color2_key_count - 2 >= 0) ? (layout->color2_key_count - 2) : 0;
        st->alpha_idx = (layout->alpha_key_count - 2 >= 0) ? (layout->alpha_key_count - 2) : 0;
        st->pos_idx = (layout->pos_key_count - 2 >= 0) ? (layout->pos_key_count - 2) : 0;
        st->rot_idx = (layout->rot_key_count - 2 >= 0) ? (layout->rot_key_count - 2) : 0;
        st->dir_flag = -1;
    } else {
        st->uv_idx = 0;
        st->color1_idx = 0;
        st->color2_idx = 0;
        st->alpha_idx = 0;
        st->pos_idx = 0;
        st->rot_idx = 0;
        st->dir_flag = 1;
    }

    st->timer = 0.0f;
}

/* 0x00201280 */
void EnbMenuFade_DrawDebugInfo(void *state_raw, f32 x, f32 y) {
    EnbMenuAnimState *st = state_raw;
    EnbMenuAnimLayout *layout = st->layout;
    f64 t_cur = SCE__fptodp(st->timer);
    f64 t_dur = SCE__fptodp(st->duration);

    EnbOverlay_DrawStatusText(
        gEnbDebug_OverlayDrawSysPtr,
        kEnbStr_S_2f_2f_d_d_d_d_d_d_d,
        (f64)(x + 50.0f),
        (f64)y,
        t_cur,
        t_dur,
        st->uv_idx,
        layout->uv_key_count,
        st->color1_idx,
        layout->color1_key_count,
        st->color2_idx,
        layout->color2_key_count,
        st->dir_flag);
}

/* 0x00201340 */
s32 EnbMenuFade_HasRotTrack(const void *state_raw) {
    const EnbMenuAnimState *st = state_raw;
    f32 rad;

    if (st->layout->rot_key_count == 0) {
        return 0;
    }

    EnbMenuFade_EvalRotAngle(state_raw, &rad);
    return 1;
}

/* 0x00201380 */
s32 EnbMenuFade_EvalPosRect(const void *state_raw, void *out_rect_raw, const EnbRect4i *src_rect) {
    const EnbMenuAnimState *st = state_raw;
    EnbMenuRectF *out_rect = out_rect_raw;
    EnbMenuRectF tmp_rect;

    if (st->layout->pos_key_count == 0) {
        return 0;
    }

    EnbMenuFade_ComputePosRect(state_raw, &tmp_rect, src_rect);
    out_rect->x0 = tmp_rect.x0;
    out_rect->y0 = tmp_rect.y0;
    out_rect->x1 = tmp_rect.x0 + (tmp_rect.x1 - tmp_rect.x0);
    out_rect->y1 = tmp_rect.y0 + (tmp_rect.y1 - tmp_rect.y0);
    return 1;
}

/* 0x00201400 */
s32 EnbMenuFade_HasColor2Track(const void *state_raw) {
    const EnbMenuAnimState *st = state_raw;
    u32 rgba[2];

    if (st->layout->color2_key_count == 0) {
        return 0;
    }

    EnbMenuFade_EvalColor2(state_raw, rgba);
    return 1;
}

/* 0x00201440 */
s32 EnbMenuFade_HasUvTrack(const void *state_raw) {
    const EnbMenuAnimState *st = state_raw;
    EnbMenuUvPair uv;

    if (st->layout->uv_key_count == 0) {
        return 0;
    }

    EnbMenuFade_EvalUvPair(state_raw, &uv);
    return 1;
}

/* 0x00201480 */
s32 EnbMenuFade_HasAlphaTrack(const void *state_raw) {
    const EnbMenuAnimState *st = state_raw;
    u32 rgba;

    if (st->layout->alpha_key_count == 0) {
        return 0;
    }

    EnbMenuFade_EvalAlpha(state_raw, &rgba);
    return 1;
}

/* 0x002014C0 */
s32 EnbMenuFade_HasColor1Track(const void *state_raw) {
    const EnbMenuAnimState *st = state_raw;
    u32 rgba;

    if (st->layout->color1_key_count == 0) {
        return 0;
    }

    EnbMenuFade_EvalColor1(state_raw, &rgba);
    return 1;
}

/* 0x00201500 */
void EnbMenuFade_EvalRotAngle(const void *state_raw, f32 *out_rad) {
    const EnbMenuAnimState *st = state_raw;
    EnbMenuAnimLayout *layout = st->layout;
    s32 idx = st->rot_idx;
    EnbMenuAnimTrack16 *cur = &layout->rot_keys[idx];
    EnbMenuAnimTrack16 *next;
    f32 cur_t;
    f32 raw_u;
    f32 u;
    f32 deg_to_rad_360;

    *out_rad = 0.0f;
    if (idx == layout->rot_key_count - 1) {
        return;
    }

    next = &layout->rot_keys[idx + 1];
    cur_t = (st->dir_flag > 0) ? st->timer : (st->duration - st->timer);
    raw_u = (cur_t - cur->start_time) / (next->start_time - cur->start_time);
    u = EnbMenuFade_Clamp01(EnbMenuFade_EvalEase(cur->ease_mode, raw_u));
    deg_to_rad_360 = 360.0f * kEnbMath_DegToRadF32;

    if (cur->step_mode == 2) {
        *out_rad = deg_to_rad_360 * (1.0f - u);
    } else if (cur->step_mode == 0) {
        *out_rad = deg_to_rad_360 * u;
    }
}

/* 0x00201690 */
void EnbMenuFade_ComputePosRect(const void *state_raw, void *out_rect_raw, const EnbRect4i *src_rect) {
    const EnbMenuAnimState *st = state_raw;
    EnbMenuRectF *out_rect = out_rect_raw;
    EnbMenuAnimLayout *layout = st->layout;
    s32 idx = st->pos_idx;
    EnbMenuAnimTrack16 *cur = &layout->pos_keys[idx];
    s32 w = src_rect->x1 - src_rect->x0;
    s32 h = src_rect->y1 - src_rect->y0;
    f32 x0 = (f32)src_rect->x0;
    f32 y0 = (f32)src_rect->y0;

    out_rect->x0 = x0;
    out_rect->y0 = y0;
    out_rect->x1 = x0 + (f32)w;
    out_rect->y1 = y0 + (f32)h;

    if (idx == layout->pos_key_count - 1) {
        return;
    }

    {
        EnbMenuAnimTrack16 *next = &layout->pos_keys[idx + 1];
        f32 cur_t = (st->dir_flag > 0) ? st->timer : (st->duration - st->timer);
        f32 raw_u = (cur_t - cur->start_time) / (next->start_time - cur->start_time);
        f32 u = EnbMenuFade_Clamp01(EnbMenuFade_EvalEase(cur->ease_mode, raw_u));
        f32 dx = 0.0f;
        f32 dy = 0.0f;

        if (cur->step_mode == 0) {
            dx = (f32)w * u;
        } else if (cur->step_mode == 1) {
            dy = (f32)h * u;
        } else if (cur->step_mode == 2) {
            dx = (f32)w * (1.0f - u);
        } else if (cur->step_mode == 3) {
            dy = (f32)h * (1.0f - u);
        }

        out_rect->x0 += dx;
        out_rect->x1 += dx;
        out_rect->y0 += dy;
        out_rect->y1 += dy;
    }

    if (out_rect->x0 >= 512.0f) {
        out_rect->x0 -= 512.0f;
        out_rect->x1 -= 512.0f;
    }
    if (out_rect->y0 >= 512.0f) {
        out_rect->y0 -= 512.0f;
        out_rect->y1 -= 512.0f;
    }
}

/* 0x00201A50 */
void EnbMenuFade_EvalColor2(const void *state_raw, u32 *out_rgba) {
    const EnbMenuAnimState *st = state_raw;
    EnbMenuAnimLayout *layout = st->layout;
    s32 idx = st->color2_idx;
    EnbMenuAnimTrack16 *cur = &layout->color2_keys[idx];
    EnbMenuAnimTrack16 *next;
    void *out_raw = out_rgba;
    f32 *out_f = out_raw;
    f32 cur_t;
    f32 raw_u;
    f32 u;

    if (idx == layout->color2_key_count - 1) {
        out_f[0] = cur->vec2[0];
        out_f[1] = cur->vec2[1];
        return;
    }

    next = &layout->color2_keys[idx + 1];
    cur_t = (st->dir_flag > 0) ? st->timer : (st->duration - st->timer);
    raw_u = (cur_t - cur->start_time) / (next->start_time - cur->start_time);
    u = EnbMenuFade_Clamp01(EnbMenuFade_EvalEase(cur->ease_mode, raw_u));
    out_f[0] = cur->vec2[0] + ((next->vec2[0] - cur->vec2[0]) * u);
    out_f[1] = cur->vec2[1] + ((next->vec2[1] - cur->vec2[1]) * u);
}

/* 0x00201B90 */
void EnbMenuFade_EvalAlpha(const void *state_raw, u32 *out_rgba) {
    const EnbMenuAnimState *st = state_raw;
    EnbMenuAnimLayout *layout = st->layout;
    s32 idx = st->alpha_idx;
    EnbMenuAnimTrack16 *cur = &layout->alpha_keys[idx];
    EnbMenuAnimTrack16 *next;
    f32 cur_t;
    f32 raw_u;
    f32 u;

    if (idx == layout->alpha_key_count - 1) {
        *out_rgba = cur->rgba_word;
        return;
    }

    next = &layout->alpha_keys[idx + 1];
    cur_t = (st->dir_flag > 0) ? st->timer : (st->duration - st->timer);
    raw_u = (cur_t - cur->start_time) / (next->start_time - cur->start_time);
    u = EnbMenuFade_Clamp01(EnbMenuFade_EvalEase(cur->ease_mode, raw_u));
    *out_rgba = EnbMenuFade_LerpRgbaWord(cur->rgba_word, next->rgba_word, u);
}

/* 0x00201F20 */
void EnbMenuFade_EvalColor1(const void *state_raw, u32 *out_rgba) {
    const EnbMenuAnimState *st = state_raw;
    EnbMenuAnimLayout *layout = st->layout;
    s32 idx = st->color1_idx;
    EnbMenuAnimTrack16 *cur = &layout->color1_keys[idx];
    EnbMenuAnimTrack16 *next;
    f32 cur_t;
    f32 raw_u;
    f32 u;

    if (idx == layout->color1_key_count - 1) {
        *out_rgba = cur->rgba_word;
        return;
    }

    next = &layout->color1_keys[idx + 1];
    cur_t = (st->dir_flag > 0) ? st->timer : (st->duration - st->timer);
    raw_u = (cur_t - cur->start_time) / (next->start_time - cur->start_time);
    u = EnbMenuFade_Clamp01(EnbMenuFade_EvalEase(cur->ease_mode, raw_u));
    *out_rgba = EnbMenuFade_LerpRgbaWord(cur->rgba_word, next->rgba_word, u);
}

/* 0x002022B0 */
void EnbMenuFade_EvalUvPair(const void *state_raw, void *out_uv_raw) {
    const EnbMenuAnimState *st = state_raw;
    EnbMenuUvPair *out_uv = out_uv_raw;
    EnbMenuAnimLayout *layout = st->layout;
    s32 idx = st->uv_idx;
    EnbMenuAnimTrack16 *cur = &layout->uv_keys[idx];
    EnbMenuAnimTrack16 *next;
    f32 cur_t;
    f32 raw_u;
    f32 u;

    if (idx == layout->uv_key_count - 1) {
        out_uv->u = cur->step_mode;
        out_uv->v = cur->aux_0c;
        return;
    }

    next = &layout->uv_keys[idx + 1];
    cur_t = (st->dir_flag > 0) ? st->timer : (st->duration - st->timer);
    raw_u = (cur_t - cur->start_time) / (next->start_time - cur->start_time);
    u = EnbMenuFade_Clamp01(EnbMenuFade_EvalEase(cur->ease_mode, raw_u));
    out_uv->u = (s32)((f32)cur->step_mode + ((f32)(next->step_mode - cur->step_mode) * u));
    out_uv->v = (s32)((f32)cur->aux_0c + ((f32)(next->aux_0c - cur->aux_0c) * u));
}

/* 0x00202430 */
f32 EnbMenu_EaseOutQuad(f32 t) {
    return t * (2.0f - t);
}

/* 0x00202450 */
f32 EnbMenu_EaseInvLinear(f32 t) {
    return 1.0f - t;
}

/* 0x00202460 */
f32 EnbMenu_EaseQuadIn(f32 t) {
    return t * t;
}

/* 0x00202470 */
f32 EnbMenu_EaseLinear(f32 t) {
    return t;
}

/* 0x00202480 */
f32 EnbMenu_EaseOne(f32 t) {
    (void)t;
    return 1.0f;
}

/* 0x00202490 */
f32 EnbMenu_EaseZero(f32 t) {
    (void)t;
    return 0.0f;
}
