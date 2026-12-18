#include <stdarg.h>
#include "menu/menu_layout_ini.h"
#include "menu/menu_fade_ctrl.h"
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

static const f32 kMenuLayoutZeroF = 0.0f;
static const f32 kMenuLayoutByteMaxF = 255.0f;

static void EnbMenuFade_AdvanceTrackIndex(
    s32 *idx_ptr,
    s32 count,
    const EnbMenuAnimTrack16 *keys,
    f32 cur_t,
    s32 dir
) {
    s32 idx = *idx_ptr;

    if (idx < count - 1) {
        if (cur_t < keys[idx].start_time || keys[idx + 1].start_time < cur_t) {
            *idx_ptr = idx + dir;
        }
    }
}

static u32 EnbMenuTween_LerpRgbaWord(u32 from_rgba, u32 to_rgba, f32 t) {
    u32 shifts[4] = { 0U, 8U, 16U, 24U };
    u32 out_bytes[4];
    s32 i;

    for (i = 0; i < 4; i++) {
        u32 shift = shifts[i];
        s32 a = (s32)((from_rgba >> shift) & 0xFFU);
        s32 b = (s32)((to_rgba >> shift) & 0xFFU);
        f32 f = (f32)a + ((f32)(b - a) * t);
        const f32 *clamped = EnbMath_ClampF32Ptr(&kMenuLayoutZeroF, &f, &kMenuLayoutByteMaxF);
        out_bytes[i] = ((u32)*clamped) & 0xFFU;
    }

    return out_bytes[0] | (out_bytes[1] << 8) | (out_bytes[2] << 16) | (out_bytes[3] << 24);
}

/* 0x002024A0 */
void EnbMenuFade_StepAnimTracks(void *state_raw, f32 dt) {
    EnbMenuAnimState *st = state_raw;
    const EnbMenuTweenVtable *vt = st->vtable;
    EnbMenuAnimLayout *layout;
    f32 next_t;
    f32 raw_cur_t;
    f32 cur_t;
    const f32 *clamped;

    next_t = st->timer + dt;
    if (next_t <= st->duration) {
        st->timer = next_t;
    } else {
        vt->on_wrap(st, next_t - st->duration);
    }

    raw_cur_t = (st->dir_flag > 0) ? st->timer : (st->duration - st->timer);
    clamped = EnbMath_ClampF32Ptr(&kMenuLayoutZeroF, &raw_cur_t, &st->duration);
    cur_t = *clamped;
    layout = st->layout;

    EnbMenuFade_AdvanceTrackIndex(&st->pos_idx, layout->pos_key_count, layout->pos_keys, cur_t, st->dir_flag);
    EnbMenuFade_AdvanceTrackIndex(&st->rot_idx, layout->rot_key_count, layout->rot_keys, cur_t, st->dir_flag);
    EnbMenuFade_AdvanceTrackIndex(&st->alpha_idx, layout->alpha_key_count, layout->alpha_keys, cur_t, st->dir_flag);
    EnbMenuFade_AdvanceTrackIndex(&st->color2_idx, layout->color2_key_count, layout->color2_keys, cur_t, st->dir_flag);
    EnbMenuFade_AdvanceTrackIndex(&st->color1_idx, layout->color1_key_count, layout->color1_keys, cur_t, st->dir_flag);
    EnbMenuFade_AdvanceTrackIndex(&st->uv_idx, layout->uv_key_count, layout->uv_keys, cur_t, st->dir_flag);
}

/* 0x002027B0 */
void EnbMenuFade_OnAnimWrap(void *state_raw, f32 overflow_dt) {
    EnbMenuAnimState *st = state_raw;
    u8 *st_bytes = state_raw;
    u8 mode = st_bytes[4];

    if (mode == 2U) {
        st->timer = overflow_dt;
        st->dir_flag = -st->dir_flag;
    } else if (mode == 1U) {
        EnbMenuFade_ResetKeyIndices(st, (st->dir_flag < 0) ? 1 : 0);
    } else if (mode == 0U) {
        st->timer = st->duration;
    }
}

/* 0x002028A0 */
void EnbMenuLayout_LoadIni(void *layout_raw, const char *path) {
    EnbMenuLayoutMgr *mgr = layout_raw;
    EnbFileSystemObj *fs = *gEnbFileSystem_ActivePtr;
    const void *alloc_tag_raw = kEnbRoData_Table_2351;
    const char *alloc_tag = alloc_tag_raw;
    s32 ok;
    s32 count;
    s32 i;
    u8 *hdr_bytes;
    u8 *entries_bytes;

    ok = fs->vtable->load_file(fs, &mgr->ini_buf, path, 1);
    if ((ok & 0xFF) == 0) {
        return;
    }

    mgr->hdr = mgr->ini_buf.data;
    hdr_bytes = mgr->ini_buf.data;
    mgr->entries_base = hdr_bytes + 0x50;
    entries_bytes = mgr->entries_base;
    count = mgr->hdr->entry_count;

    mgr->fade_slots = entries_bytes + ((size_t)count * 0x80U);
    {
        u8 *slots_bytes = mgr->fade_slots;
        mgr->triggers = slots_bytes + 0x200;
    }

    EnbMenuLayout_AllocStates(&mgr->states_arr, count, alloc_tag);

    count = mgr->hdr->entry_count;
    for (i = 0; i < count; i++) {
        void *entry_raw = entries_bytes + ((size_t)i * 0x80U);
        EnbMenuLayoutEntry *entry = entry_raw;
        u8 *states_bytes = mgr->states_arr.items;
        void *st_raw = states_bytes + ((size_t)i * 0x78U);
        EnbMenuAnimState *st = st_raw;
        u8 *st_bytes = st_raw;

        if (((entry->flags_18 >> 3) & 1U) == 0U) {
            u32 base_off = (u32)(uptr)mgr->hdr;
            s32 t;
            for (t = 0; t < 6; t++) {
                entry->track_offsets[t] += base_off;
            }
            entry->flags_18 = (u8)((entry->flags_18 & 0xF7U) | 8U);
        }

        st->layout = entry_raw;
        st->duration = entry->duration;
        st_bytes[4] = entry->loop_mode;
    }
}

/* 0x00202A30 */
s32 EnbMenuLayout_AllocStates(void *arr_raw, s32 count, const char *fmt, ...) {
    EnbMenuLayoutArray *arr = arr_raw;
    char tag_buf[32];
    va_list ap;
    s32 alloc_bytes;
    void *raw_mem;

    if (arr->owned != 0U) {
        CRT____destroy_new_array3(arr->items, EnbGhostRegionEntryB_Destroy, EnbMi3Obj_DeleteThunk, 0);
        arr->owned = 0U;
    }

    arr->items = NULL;
    arr->count = 0;

    if (count > 0) {
        CRT__strncpy(tag_buf, kEnbStr_Empty, 0x1F);
        tag_buf[0x1F] = '\0';

        if (fmt != NULL) {
            va_start(ap, fmt);
            SCE__vsnprintf(tag_buf, 0x20, fmt, ap);
            va_end(ap);
            tag_buf[0x1F] = '\0';
        } else {
            tag_buf[0] = '\0';
        }

        if (gEnbMemoryArena_Initialized == 0U) {
            EnbMemoryArena_Construct(&gEnbMemoryArena);
            Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbBss_Buffer_457);
            gEnbMemoryArena_Initialized = 1U;
        }

        alloc_bytes = count * 0x78 + 0x10;
        raw_mem = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, alloc_bytes, tag_buf);
        arr->items = CRT____construct_new_array(
            raw_mem,
            EnbMenuAnimState_Construct,
            EnbGhostRegionEntryB_Destroy,
            0x78,
            count);
        arr->count = count;
        arr->owned = 1U;
    }

    return (arr->items != NULL) ? 1 : 0;
}

/* 0x00202C10 */
void *EnbMenuAnimState_Construct(void *state_raw) {
    EnbMenuAnimState *st = state_raw;

    st->vtable = &kEnbMiBase_Vtable;
    st->vtable = kEnbGhostRegionNode_Vtable;
    EnbMenuTween_Init(state_raw);
    st->vtable = kEnbGhostRegionEntryB_Vtable;
    st->layout = NULL;
    st->uv_idx = 0;
    st->color1_idx = 0;
    st->color2_idx = 0;
    st->alpha_idx = 0;
    st->pos_idx = 0;
    st->rot_idx = 0;
    st->dir_flag = 1;
    return state_raw;
}

/* 0x00202C80 */
f32 EnbMenuTween_EvalSmoothstep(const void *tween_raw) {
    const EnbMenuTweenState *tw = tween_raw;
    f32 t = tw->time / tw->duration;

    if (t < 0.5f) {
        f32 u = 2.0f * t;
        return u * (2.0f - u);
    }

    {
        f32 u = 2.0f * (t - 0.5f);
        return 1.0f - (u * (2.0f - u));
    }
}

/* 0x00202D00 */
void EnbMenuTween_SetLoopMode(void *tween_raw, u8 mode) {
    EnbMenuTweenState *tw = tween_raw;

    tw->loop_mode = mode;
}

/* 0x00202D10 */
void EnbMenuTween_StepUpdate(void *tween_raw, f32 dt) {
    EnbMenuTweenState *tw = tween_raw;
    const EnbMenuTweenVtable *vt = tw->vtable;
    f32 next_t;
    f32 u;

    if (tw->active == 0U) {
        return;
    }

    next_t = tw->time + dt;
    if (next_t <= tw->duration) {
        tw->time = next_t;
    } else {
        vt->on_wrap(tw, next_t - tw->duration);
    }

    if (tw->eval_cb.delta == 0 && tw->eval_cb.vtable_offset < 0 && tw->eval_cb.fn != NULL) {
        u = tw->eval_cb.fn(tw);
    } else {
        u = EnbBits_S32ToF32((s32)CRT____ptmf_scall(tw, &tw->eval_cb));
    }

    if ((tw->track_mask & 4U) != 0U) {
        tw->cur_rgba = EnbMenuTween_LerpRgbaWord(tw->start_rgba, tw->end_rgba, u);
    }

    if ((tw->track_mask & 1U) != 0U) {
        tw->cur_x = (s32)((f32)tw->start_x + ((f32)(tw->end_x - tw->start_x) * u));
        tw->cur_y = (s32)((f32)tw->start_y + ((f32)(tw->end_y - tw->start_y) * u));
    }

    if ((tw->track_mask & 2U) != 0U) {
        tw->cur_pos_x = tw->pos_start_x + ((tw->pos_end_x - tw->pos_start_x) * u);
        tw->cur_pos_y = tw->pos_start_y + ((tw->pos_end_y - tw->pos_start_y) * u);
    }
}

/* 0x002030F0 */
s32 EnbMenuTween_StepDelta(void *tween_raw, f32 *cur_time_io) {
    EnbMenuTweenState *tw = tween_raw;

    tw->time = *cur_time_io;
    tw->vtable->step_update(tw, 0.0f);
    *cur_time_io = tw->time;

    if (tw->loop_mode != 0U) {
        return 1;
    }
    return (tw->time != tw->duration) ? 1 : 0;
}

/* 0x00203160 */
void EnbMenuTween_ResetTime(void *tween_raw, f32 new_time) {
    EnbMenuTweenState *tw = tween_raw;

    if (tw->loop_mode == 2U) {
        EnbMenuPtmfFloat inv_ptmf;
        inv_ptmf.delta = 0;
        inv_ptmf.vtable_offset = -1;
        inv_ptmf.fn = EnbMenuTween_EvalInvRatio;

        if (CRT____ptmf_cmpr(&tw->eval_cb, &inv_ptmf) == 0) {
            tw->eval_cb.delta = 0;
            tw->eval_cb.vtable_offset = -1;
            tw->eval_cb.fn = EnbMenuTween_EvalRatio;
        } else {
            tw->eval_cb.delta = 0;
            tw->eval_cb.vtable_offset = -1;
            tw->eval_cb.fn = EnbMenuTween_EvalInvRatio;
        }
        tw->time = new_time;
    } else if (tw->loop_mode == 1U) {
        tw->time = new_time;
    } else if (tw->loop_mode == 0U) {
        tw->time = tw->duration;
    }
}

/* 0x00203220 */
f32 EnbMenuTween_EvalInvRatio(const void *tween_raw) {
    const EnbMenuTweenState *tw = tween_raw;

    return 1.0f - (tw->time / tw->duration);
}

/* 0x00203250 */
void EnbMenuTween_Init(void *tween_raw) {
    EnbMenuTweenState *tw = tween_raw;

    tw->loop_mode = 0U;
    tw->active = 0U;
    tw->track_mask = 0U;
    tw->pad_07 = 0U;
    tw->start_x = 0;
    tw->start_y = 0;
    tw->end_x = 0;
    tw->end_y = 0;
    tw->pos_start_x = 0.0f;
    tw->pos_start_y = 0.0f;
    tw->pos_end_x = 0.0f;
    tw->pos_end_y = 0.0f;
    tw->start_rgba = 0U;
    tw->end_rgba = 0U;
    tw->cur_x = 0;
    tw->cur_y = 0;
    tw->cur_pos_x = 0.0f;
    tw->cur_pos_y = 0.0f;
    tw->cur_rgba = 0U;
    tw->eval_cb.delta = 0;
    tw->eval_cb.vtable_offset = -1;
    tw->eval_cb.fn = EnbMenuTween_EvalRatio;
    tw->time = 0.0f;
    tw->duration = 1.0f;
}

/* 0x00203330 */
f32 EnbMenuTween_EvalRatio(const void *tween_raw) {
    const EnbMenuTweenState *tw = tween_raw;

    return tw->time / tw->duration;
}

/* 0x00203350 */
void EnbMenuItem_DrawSlot(void *item_raw) {
    EnbMenuTweenState *item = item_raw;

    item->vtable->slot_0c(item);
}

/* 0x00203360 */
s32 EnbMenuPage_GetSlot5Active(const void *page_raw) {
    (void)page_raw;
    return 1;
}

/* 0x00203370 */
s32 EnbMenuPage_GetSlot6Active(const void *page_raw) {
    (void)page_raw;
    return 1;
}

/* 0x00203380 */
void *EnbMenuPanel_IndexSlot4(void *arr_raw, s32 idx) {
    u8 *base = arr_raw;

    return base + ((s32)((u32)idx << 2));
}
