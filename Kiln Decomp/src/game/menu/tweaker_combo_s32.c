/* Signed 32-bit combo-box debug menu widget destructor, label formatter, and stepper. */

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
#include "menu/tweaker_combo_s32.h"

static void enb_combo_s32_ensure_arena(void) {
    if (gEnbMemoryArena_Initialized == 0) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, &gEnbComboS32_ArenaGuard);
        gEnbMemoryArena_Initialized = 1;
    }
}

void *EnbTweakerComboS32_Destroy(void *self_raw, s16 delete_flag) {
    EnbTweakerComboBox *combo = self_raw;

    if (combo == NULL) {
        return NULL;
    }

    combo->base.vtable = kEnbTweakerComboS32_Vtable;
    combo->base.vtable = kEnbDebugPanel_ExtVtable;
    combo->base.vtable = &kEnbDebugPanelBase_Vtable;
    combo->base.vtable = &kEnbDebugCommandItemBase_Vtable;
    combo->base.vtable = &kEnbDebugMenuItem_Vtable;

    if (delete_flag > 0) {
        enb_combo_s32_ensure_arena();
        EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 3U, combo);
    }
    return combo;
}

void EnbTweakerComboS32_FormatValue(void *widget_raw, char *out_buf, s32 buf_size) {
    EnbTweakerComboBox *combo = widget_raw;
    s32 idx = combo->selected_idx;

    if (idx >= 0 && (u32)idx <= (u32)combo->base.max_val) {
        s32 opt_idx = *combo->base.value_ptr;
        CRT__snprintf(out_buf, buf_size - 1, combo->base.label, combo->options[opt_idx].label);
    } else {
        CRT__strncpy(out_buf, kEnbStr_ComboInvalidValueJp, buf_size - 1);
    }
}

void EnbTweakerComboS32_StepValue(void *widget_raw, s32 delta, s32 wrap_flag, s32 step_scale) {
    EnbTweakerComboBox *combo = widget_raw;
    s32 idx;

    EnbTweakerWidget_StepValue(combo, delta, wrap_flag, step_scale);
    idx = combo->selected_idx;
    if (idx >= 0 && (u32)idx <= (u32)combo->base.max_val) {
        s32 *target = combo->target_ptr;
        *target = combo->options[idx].value;
    }
}
