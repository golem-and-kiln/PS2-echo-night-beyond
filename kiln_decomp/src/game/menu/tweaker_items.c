/* Debug menu tweaker widget destructors, step/label helpers, and PTMF invoke. */

#include "menu/tweaker_items.h"

#include "game_protos.h"
#include "globals.h"
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

static void enb_tweaker_free_slot3(void *ptr) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, &EnbMemoryArena_Destroy, &gEnbEcho3_MemoryArenaAtexitNode);
        gEnbMemoryArena_Initialized = 1U;
    }
    EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 3U, ptr);
}

static void enb_tweaker_copy_label(char *dst, const char *src) {
    if (src != NULL) {
        CRT__strncpy(dst, src, 0x3F);
        dst[0x3F] = '\0';
    } else {
        dst[0] = '\0';
    }
}

/* 0x00137410 */
void EnbTweakerItem_NoopActivate(void *item_raw) {
    (void)item_raw;
}

/* 0x00137420 */
s32 EnbTweakerItem_InvokeCallback(void *item_raw) {
    EnbDebugCallbackItem *item = item_raw;

    if (item->callback != NULL) {
        item->callback(item->callback_arg);
        return 1;
    }
    return 0;
}

/* 0x00137460 */
s32 EnbTweakerItem_ReturnZero(void *item_raw) {
    (void)item_raw;
    return 0;
}

/* 0x00137470 */
void *EnbDebugPanelChildBase_Destroy(void *self_raw, s16 delete_flag) {
    EnbBaseSceneObject *obj = self_raw;

    if (obj != NULL) {
        obj->vtable_address = kEnbDebugPanelChildBase_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(obj);
        }
    }
    return obj;
}

/* 0x001374C0 */
void *EnbDebugPanelChildSub_Destroy(void *self_raw, s16 delete_flag) {
    EnbBaseSceneObject *obj = self_raw;

    if (obj != NULL) {
        obj->vtable_address = kEnbDebugPanelChildSub_Vtable;
        obj->vtable_address = kEnbDebugPanelChildBase_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(obj);
        }
    }
    return obj;
}

/* 0x00137960 */
void *EnbDebugComboBox_Destroy(void *self_raw, s16 delete_flag) {
    EnbBaseSceneObject *obj = self_raw;

    if (obj != NULL) {
        obj->vtable_address = &kEnbDebugComboBox_Vtable;
        obj->vtable_address = kEnbDebugPanel_ExtVtable;
        obj->vtable_address = &kEnbDebugPanelBase_Vtable;
        obj->vtable_address = &kEnbDebugCommandItemBase_Vtable;
        obj->vtable_address = &kEnbDebugMenuItem_Vtable;
        if (delete_flag > 0) {
            enb_tweaker_free_slot3(obj);
        }
    }
    return obj;
}

/* 0x00137A40 */
void *EnbDebugCommandLabel_Destroy(void *self_raw, s16 delete_flag) {
    EnbBaseSceneObject *obj = self_raw;

    if (obj != NULL) {
        obj->vtable_address = &kEnbDebugCommandLabel_Vtable;
        obj->vtable_address = &kEnbDebugCommandBase_Vtable;
        obj->vtable_address = &kEnbDebugCommandItemBase_Vtable;
        obj->vtable_address = &kEnbDebugMenuItem_Vtable;
        if (delete_flag > 0) {
            enb_tweaker_free_slot3(obj);
        }
    }
    return obj;
}

/* 0x00137B10 */
s32 EnbDebugCommandLabel_ReturnZero(void *item_raw) {
    (void)item_raw;
    return 0;
}

/* 0x00137B20 */
void EnbTweakerToggle_Noop(void *item_raw) {
    (void)item_raw;
}

/* 0x00137B30 */
s32 EnbTweakerWidget_StepValue(void *widget, s32 delta, s32 wrap_flag, s32 step_scale) {
    EnbTweakerIntItem *item = widget;
    s32 step_amt = (step_scale != 0) ? (item->step * 10) : item->step;

    if (delta != 0) {
        *item->value_ptr += step_amt;
    }
    if (wrap_flag != 0) {
        *item->value_ptr -= step_amt;
    }
    if (*item->value_ptr > item->max_val) {
        *item->value_ptr = (item->wrap_flag != 0U) ? item->min_val : item->max_val;
    }
    if (*item->value_ptr < item->min_val) {
        *item->value_ptr = (item->wrap_flag != 0U) ? item->max_val : item->min_val;
    }
    return 0;
}

/* 0x00137C00 */
s32 EnbDebugCommandLabel_Invoke(void *label_raw) {
    EnbDebugCommandLabel *label = label_raw;

    if (label->callback.vtable_offset < 0 && label->callback.fn != NULL) {
        label->callback.fn(label->target_obj);
    } else {
        CRT____ptmf_scall(label->target_obj, label->callback_param, &label->callback);
    }
    return 1;
}

/* 0x00137EF0 */
s32 EnbTweakerItem_FormatLabel(void *item_raw, char *dst, s32 max_len) {
    EnbTweakerIntItem *item = item_raw;

    return (s32)CRT__snprintf(dst, max_len - 1, item->label, *item->value_ptr);
}

/* 0x00137F10 */
void EnbTweakerItem_SetLabel(void *item_raw, const char *fmt) {
    EnbTweakerIntItem *item = item_raw;

    enb_tweaker_copy_label(item->label, fmt);
}

/* 0x00137F50 */
void *EnbTweakerIntItem_Init(void *item, const char *fmt, s32 *target_val, s32 min_val, s32 max_val, s32 step, s32 flag) {
    EnbTweakerIntItem *it = item;

    it->vtable = &kEnbDebugMenuItem_Vtable;
    it->vtable = &kEnbDebugCommandItemBase_Vtable;
    it->active_04 = 0U;
    it->reserved_08 = 0U;
    it->reserved_0c = 0U;
    it->reserved_10 = 0U;
    it->vtable = &kEnbDebugPanelBase_Vtable;
    it->vtable = &kEnbDebugGroupBase_Vtable;

    enb_tweaker_copy_label(it->label, kEnbStr_EmptyDebugLabel);

    it->value_ptr = target_val;
    it->step = step;
    it->min_val = min_val;
    it->max_val = max_val;
    it->wrap_flag = (u8)flag;

    enb_tweaker_copy_label(it->label, fmt);
    return it;
}
