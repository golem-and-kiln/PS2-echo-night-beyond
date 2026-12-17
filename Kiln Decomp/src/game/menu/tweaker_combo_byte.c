#include "menu/tweaker_combo_byte.h"
#include "game_protos.h"
#include "globals.h"
#include "sdk/ee_sdk.h"

#ifdef __clang__
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif

static void enb_combo_ensure_arena_init(void) {
    if (!gEnbMemoryArena_Initialized) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbBss_Buffer_238);
        gEnbMemoryArena_Initialized = 1U;
    }
}

void EnbDebugRect_Accumulate(EnbDebugRectAccum *dst, const EnbRect4i *src) {
    if (dst->init_pending != 0U) {
        dst->rect = *src;
        dst->init_pending = 0U;
    } else {
        EnbDebugRect_Union(&dst->rect, &dst->rect, src);
    }
}

void EnbDebugRect_Union(EnbRect4i *dst, const EnbRect4i *a, const EnbRect4i *b) {
    s32 min_x = *EnbMath_MinS32Ptr(&a->x0, &b->x0);
    s32 max_x = *EnbMath_MaxS32Ptr(&a->x1, &b->x1);
    s32 min_y = *EnbMath_MinS32Ptr(&a->y0, &b->y0);
    s32 max_y = *EnbMath_MaxS32Ptr(&a->y1, &b->y1);

    dst->x0 = min_x;
    dst->y0 = min_y;
    dst->x1 = max_x;
    dst->y1 = max_y;
}

void *EnbDebugPanel_DestroyChildList(void *self_raw, s16 delete_flag) {
    EnbDebugWidgetBase *base = self_raw;

    if (self_raw == NULL) {
        return NULL;
    }

    {
        const void *vt_step = gEnbData_Table_281;
        base->vtable = vt_step;
        vt_step = kEnbDebugPanel_ExtVtable;
        base->vtable = vt_step;
        base->vtable = &kEnbDebugPanelBase_Vtable;
        base->vtable = &kEnbDebugCommandItemBase_Vtable;
        base->vtable = &kEnbDebugMenuItem_Vtable;
    }

    if (delete_flag > 0) {
        enb_combo_ensure_arena_init();
        EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 3U, self_raw);
    }
    return self_raw;
}

void EnbTweakerComboOption_FormatLabel(EnbTweakerComboByte *widget, char *out_buf, s32 buf_size) {
    s32 idx = widget->selected_idx;

    if (idx >= 0 && (u32)idx <= (u32)widget->max_val) {
        s32 disp_idx = *widget->display_val_ptr;
        CRT__snprintf(out_buf, buf_size - 1, widget->fmt_buf, widget->options[disp_idx].label);
    } else {
        const void *fallback_raw = kEnbRoData_Table_2012;
        const char *fallback_str = fallback_raw;
        CRT__strncpy(out_buf, fallback_str, buf_size - 1);
    }
}

s32 EnbTweakerComboByte_StepHitOption(EnbTweakerComboByte *widget, s32 delta, s32 wrap_flag, s32 step_scale) {
    s32 result = EnbTweakerWidget_StepValue(widget, delta, wrap_flag, step_scale);
    s32 idx = widget->selected_idx;

    if (idx >= 0 && (u32)idx <= (u32)widget->max_val) {
        *widget->target_val_ptr = (u8)(s8)widget->options[idx].value;
    }
    return result;
}

void *EnbHitDebugHook_ResetScale(void *obj_raw) {
    EnbHitScaleObj *obj = obj_raw;

    obj->scale = 1.0f;
    return obj_raw;
}
