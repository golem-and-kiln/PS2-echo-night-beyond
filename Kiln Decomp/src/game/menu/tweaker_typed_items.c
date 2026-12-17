/* Typed debug menu tweaker item destructors, labels, stepping, and formatting. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "game_protos.h"
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif
#include "menu/tweaker_typed_items.h"

static void enb_tweaker_typed_free_slot3(void *ptr) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, &EnbMemoryArena_Destroy, &gEnbDebugPanel_ArenaAtexitNode);
        gEnbMemoryArena_Initialized = 1U;
    }
    EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 3U, ptr);
}

static void *enb_tweaker_destroy_item(void *self_raw, const EnbDebugWidgetVtable *leaf_vt, s16 delete_flag) {
    EnbDebugWidgetBase *widget = self_raw;

    if (widget != NULL) {
        widget->vtable = leaf_vt;
        widget->vtable = &kEnbDebugPanelBase_Vtable;
        widget->vtable = &kEnbDebugCommandItemBase_Vtable;
        widget->vtable = &kEnbDebugMenuItem_Vtable;
        if (delete_flag > 0) {
            enb_tweaker_typed_free_slot3(widget);
        }
    }
    return widget;
}

static void enb_tweaker_set_item_label(void *item_raw, const char *label) {
    EnbDebugWidgetBase *widget = item_raw;

    if (label != NULL) {
        CRT__strncpy(widget->label, label, 0x3F);
        widget->label[0x3F] = '\0';
    } else {
        widget->label[0] = '\0';
    }
}

static void enb_tweaker_step_float_item(EnbTweakerFloatItem *item, s32 inc, s32 dec, s32 fast) {
    f32 step_amt = (fast != 0) ? (item->step * 10.0f) : item->step;

    if (inc != 0) {
        *item->value_ptr += step_amt;
    }
    if (dec != 0) {
        *item->value_ptr -= step_amt;
    }
    if (*item->value_ptr > item->max_val) {
        *item->value_ptr = (item->precision_flag != 0U) ? item->min_val : item->max_val;
    }
    if (*item->value_ptr < item->min_val) {
        *item->value_ptr = (item->precision_flag != 0U) ? item->max_val : item->min_val;
    }
}

/* 0x0013C0A0 */
void *EnbTweakerS8Item_Destroy(void *self_raw, s16 delete_flag) {
    return enb_tweaker_destroy_item(self_raw, &kEnbTweakerS8Item_Vtable, delete_flag);
}

/* 0x0013C170 */
void *EnbTweakerU8Item_Destroy(void *self_raw, s16 delete_flag) {
    return enb_tweaker_destroy_item(self_raw, &kEnbTweakerU8Item_Vtable, delete_flag);
}

/* 0x0013C240 */
void *EnbTweakerS16Item_Destroy(void *self_raw, s16 delete_flag) {
    return enb_tweaker_destroy_item(self_raw, &kEnbTweakerS16Item_Vtable, delete_flag);
}

/* 0x0013C310 */
void *EnbTweakerU16Item_Destroy(void *self_raw, s16 delete_flag) {
    return enb_tweaker_destroy_item(self_raw, &kEnbTweakerU16Item_Vtable, delete_flag);
}

/* 0x0013C3E0 */
void *EnbTweakerFloatItem_Destroy(void *self_raw, s16 delete_flag) {
    return enb_tweaker_destroy_item(self_raw, &kEnbTweakerFloatItem_Vtable, delete_flag);
}

/* 0x0013C4B0 */
void *EnbTweakerPtrFloatItem_Destroy(void *self_raw, s16 delete_flag) {
    return enb_tweaker_destroy_item(self_raw, &kEnbTweakerPtrFloatItem_Vtable, delete_flag);
}

/* 0x0013C580 */
void EnbTweakerS8Item_SetLabel(void *item_raw, const char *label) {
    enb_tweaker_set_item_label(item_raw, label);
}

/* 0x0013C5C0 */
void EnbTweakerS8Item_StepValue(void *item_raw, s32 inc, s32 dec, s32 fast) {
    EnbTweakerS8Item *item = item_raw;
    s8 step_amt = (fast != 0) ? (s8)(item->step * 10) : item->step;

    if (inc != 0) {
        *item->value_ptr = (s8)(*item->value_ptr + step_amt);
    }
    if (dec != 0) {
        *item->value_ptr = (s8)(*item->value_ptr - step_amt);
    }
    if (*item->value_ptr > item->max_val) {
        *item->value_ptr = (item->wrap_flag != 0U) ? item->min_val : item->max_val;
    }
    if (*item->value_ptr < item->min_val) {
        *item->value_ptr = (item->wrap_flag != 0U) ? item->max_val : item->min_val;
    }
}

/* 0x0013C690 */
void EnbTweakerU8Item_SetLabel(void *item_raw, const char *label) {
    enb_tweaker_set_item_label(item_raw, label);
}

/* 0x0013C6D0 */
void EnbTweakerU8Item_StepValue(void *item_raw, s32 inc, s32 dec, s32 fast) {
    EnbTweakerU8Item *item = item_raw;
    u8 step_amt = (fast != 0) ? (u8)(item->step * 10U) : item->step;

    if (inc != 0) {
        *item->value_ptr = (u8)(*item->value_ptr + step_amt);
    }
    if (dec != 0) {
        *item->value_ptr = (u8)(*item->value_ptr - step_amt);
    }
    if (*item->value_ptr > item->max_val) {
        *item->value_ptr = (item->wrap_flag != 0U) ? item->min_val : item->max_val;
    }
    if (*item->value_ptr < item->min_val) {
        *item->value_ptr = (item->wrap_flag != 0U) ? item->max_val : item->min_val;
    }
}

/* 0x0013C7A0 */
void EnbTweakerS16Item_SetLabel(void *item_raw, const char *label) {
    enb_tweaker_set_item_label(item_raw, label);
}

/* 0x0013C7E0 */
void EnbTweakerS16Item_StepValue(void *item_raw, s32 inc, s32 dec, s32 fast) {
    EnbTweakerS16Item *item = item_raw;
    s16 step_amt = (fast != 0) ? (s16)(item->step * 10) : item->step;

    if (inc != 0) {
        *item->value_ptr = (s16)(*item->value_ptr + step_amt);
    }
    if (dec != 0) {
        *item->value_ptr = (s16)(*item->value_ptr - step_amt);
    }
    if (*item->value_ptr > item->max_val) {
        *item->value_ptr = (item->wrap_flag != 0U) ? item->min_val : item->max_val;
    }
    if (*item->value_ptr < item->min_val) {
        *item->value_ptr = (item->wrap_flag != 0U) ? item->max_val : item->min_val;
    }
}

/* 0x0013C8B0 */
void EnbTweakerU16Item_SetLabel(void *item_raw, const char *label) {
    enb_tweaker_set_item_label(item_raw, label);
}

/* 0x0013C8F0 */
void EnbTweakerU16Item_StepValue(void *item_raw, s32 inc, s32 dec, s32 fast) {
    EnbTweakerU16Item *item = item_raw;
    u16 step_amt = (fast != 0) ? (u16)(item->step * 10U) : item->step;

    if (inc != 0) {
        *item->value_ptr = (u16)(*item->value_ptr + step_amt);
    }
    if (dec != 0) {
        *item->value_ptr = (u16)(*item->value_ptr - step_amt);
    }
    if (*item->value_ptr > item->max_val) {
        *item->value_ptr = (item->wrap_flag != 0U) ? item->min_val : item->max_val;
    }
    if (*item->value_ptr < item->min_val) {
        *item->value_ptr = (item->wrap_flag != 0U) ? item->max_val : item->min_val;
    }
}

/* 0x0013C9C0 */
void EnbTweakerFloatItem_SetLabel(void *item_raw, const char *label) {
    enb_tweaker_set_item_label(item_raw, label);
}

/* 0x0013CA00 */
void EnbTweakerFloatItem_StepValue(void *item_raw, s32 inc, s32 dec, s32 fast) {
    EnbTweakerFloatItem *item = item_raw;
    enb_tweaker_step_float_item(item, inc, dec, fast);
}

/* 0x0013CAD0 */
void EnbTweakerPtrFloatItem_SetLabel(void *item_raw, const char *label) {
    enb_tweaker_set_item_label(item_raw, label);
}

/* 0x0013CB10 */
void EnbTweakerPtrFloatItem_StepValue(void *item_raw, s32 inc, s32 dec, s32 fast) {
    EnbTweakerFloatItem *item = item_raw;
    enb_tweaker_step_float_item(item, inc, dec, fast);
}

/* 0x0013CBF0 */
void EnbTweakerPtrFloatItem_FormatValue(void *item_raw, char *out_buf, s32 buf_len) {
    EnbTweakerFloatItem *item = item_raw;
    f64 scaled_val = SCE__fptodp((*item->value_ptr) * kEnbMath_RadToDeg);

    CRT__snprintf(out_buf, buf_len - 1, item->label, scaled_val);
}

/* 0x0013CC60 */
void EnbTweakerFloatItem_FormatValue(void *item_raw, char *out_buf, s32 buf_len) {
    EnbTweakerFloatItem *item = item_raw;
    f64 fp_val = SCE__fptodp(*item->value_ptr);

    CRT__snprintf(out_buf, buf_len - 1, item->label, fp_val);
}

/* 0x0013CCC0 */
void EnbTweakerU16Item_FormatValue(void *item_raw, char *out_buf, s32 buf_len) {
    EnbTweakerU16Item *item = item_raw;

    CRT__snprintf(out_buf, buf_len - 1, item->label, (u32)(*item->value_ptr));
}

/* 0x0013CCE0 */
void EnbTweakerS16Item_FormatValue(void *item_raw, char *out_buf, s32 buf_len) {
    EnbTweakerS16Item *item = item_raw;

    CRT__snprintf(out_buf, buf_len - 1, item->label, (s32)(*item->value_ptr));
}

/* 0x0013CD00 */
void EnbTweakerU8Item_FormatValue(void *item_raw, char *out_buf, s32 buf_len) {
    EnbTweakerU8Item *item = item_raw;

    CRT__snprintf(out_buf, buf_len - 1, item->label, (u32)(*item->value_ptr));
}

/* 0x0013CD20 */
void EnbTweakerS8Item_FormatValue(void *item_raw, char *out_buf, s32 buf_len) {
    EnbTweakerS8Item *item = item_raw;

    CRT__snprintf(out_buf, buf_len - 1, item->label, (s32)(*item->value_ptr));
}
