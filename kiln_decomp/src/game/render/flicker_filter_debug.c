#include "render/flicker_filter.h"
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

static void enb_flicker_dbg_ensure_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, &EnbMemoryArena_Destroy, gEnbBss_Buffer_353);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static const char *enb_flicker_ro_str(const u32 *tbl) {
    const void *raw = tbl;

    return raw;
}

static s32 *enb_flicker_ro_s32(const u32 *tbl) {
    EnbConstPtrConv conv;

    conv.ro = tbl;
    return conv.rw;
}

static f32 *enb_flicker_ro_f32(const u32 *tbl) {
    EnbConstPtrConv conv;

    conv.ro = tbl;
    return conv.rw;
}

static void enb_flicker_add_combo(EnbTweakerFolder *folder, const u32 *label_tbl, void *target_s32) {
    EnbDebugComboBox *item;

    enb_flicker_dbg_ensure_arena();
    item = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x74, kEnbStr_ComboBox_3);
    if (item != NULL) {
        const EnbTweakerOption *opts = kEnbVmdOpt_OffOn;
        const void *vtable_raw = kEnbTweakerComboS32_Vtable;
        s32 *target_val = target_s32;
        s32 i;

        EnbTweakerIntItem_Init(item, enb_flicker_ro_str(label_tbl), &item->selected_index, 0, 1, 1, 1);
        item->vtable = vtable_raw;
        item->target_byte = target_s32;
        item->options = opts;
        item->selected_index = -1;
        if (item->max_option_index >= 0) {
            for (i = 0; i <= item->max_option_index; i++) {
                if (opts[i].value == *target_val) {
                    item->selected_index = i;
                    break;
                }
            }
        }
    }
    folder->vtable->add_item(folder, item, 1);
}

static void enb_flicker_add_int(
    EnbTweakerFolder *folder,
    const u32 *label_tbl,
    void *target_s32,
    s32 min_val,
    s32 max_val,
    s32 step) {
    void *item;

    enb_flicker_dbg_ensure_arena();
    item = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x68, kEnbStr_Tweaker_3);
    if (item != NULL) {
        EnbTweakerIntItem_Init(item, enb_flicker_ro_str(label_tbl), target_s32, min_val, max_val, step, 1);
    }
    folder->vtable->add_item(folder, item, 1);
}

static void enb_flicker_add_float(
    EnbTweakerFolder *folder,
    const u32 *label_tbl,
    void *target_f32,
    f32 min_val,
    f32 max_val,
    f32 step) {
    void *item;

    enb_flicker_dbg_ensure_arena();
    item = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x68, kEnbStr_Tweaker_2);
    if (item != NULL) {
        EnbTweakerFloatItem_Init(item, enb_flicker_ro_str(label_tbl), target_f32, 0, min_val, max_val, step);
    }
    folder->vtable->add_item(folder, item, 1);
}

/* 0x001D69F0 */
void EnbFlickerDebug_BuildMenu(void *unused_ctx, EnbTweakerFolder *folder) {
    (void)unused_ctx;

    enb_flicker_add_combo(folder, kEnbRoData_Table_2135, enb_flicker_ro_s32(kEnbRoData_Table_511));
    enb_flicker_add_combo(folder, kEnbRoData_Table_2136, gEnbBss_Buffer_345);
    enb_flicker_add_float(folder, kEnbRoData_Table_2137, enb_flicker_ro_f32(kEnbRoData_Table_519), -1000.0f, 1000.0f, 1.0f);
    enb_flicker_add_float(folder, kEnbRoData_Table_2138, gEnbBss_Buffer_346, -1000.0f, 1000.0f, 1.0f);
    enb_flicker_add_float(folder, kEnbRoData_Table_2139, enb_flicker_ro_f32(kEnbRoData_Table_520), -1000.0f, 1000.0f, 1.0f);
    enb_flicker_add_float(folder, kEnbRoData_Table_2140, enb_flicker_ro_f32(kEnbRoData_Table_521), -1000.0f, 1000.0f, 1.0f);
    enb_flicker_add_int(folder, kEnbRoData_Table_2141, gEnbBss_Buffer_347, 0, 1, 1);

    enb_flicker_add_combo(folder, kEnbRoData_Table_2142, gEnbBss_Buffer_340);
    enb_flicker_add_combo(folder, kEnbRoData_Table_2143, enb_flicker_ro_s32(kEnbRoData_Table_512));
    enb_flicker_add_combo(folder, kEnbRoData_Table_2144, enb_flicker_ro_s32(kEnbRoData_Table_513));
    enb_flicker_add_combo(folder, kEnbRoData_Table_2145, gEnbBss_Buffer_338);
    enb_flicker_add_combo(folder, kEnbRoData_Table_2146, gEnbBss_Buffer_339);

    enb_flicker_add_int(folder, kEnbRoData_Table_2147, enb_flicker_ro_s32(kEnbRoData_Table_518), 0, 0xFF, 1);
    enb_flicker_add_int(folder, kEnbRoData_Table_2148, gEnbBss_Buffer_341, -0x20, 0x20, 1);
    enb_flicker_add_int(folder, kEnbRoData_Table_2149, enb_flicker_ro_s32(kEnbRoData_Table_514), -0x20, 0x20, 1);
    enb_flicker_add_int(folder, kEnbRoData_Table_2150, gEnbBss_Buffer_342, -0x20, 0x20, 1);
    enb_flicker_add_int(folder, kEnbRoData_Table_2151, enb_flicker_ro_s32(kEnbRoData_Table_515), -0x20, 0x20, 1);
    enb_flicker_add_int(folder, kEnbRoData_Table_2152, enb_flicker_ro_s32(kEnbRoData_Table_516), -0x20, 0x20, 1);
    enb_flicker_add_int(folder, kEnbRoData_Table_2153, gEnbBss_Buffer_343, -0x20, 0x20, 1);
    enb_flicker_add_int(folder, kEnbRoData_Table_2154, enb_flicker_ro_s32(kEnbRoData_Table_517), -0x20, 0x20, 1);
    enb_flicker_add_int(folder, kEnbRoData_Table_2155, gEnbBss_Buffer_344, -0x20, 0x20, 1);
    enb_flicker_add_combo(folder, kEnbRoData_Table_2156, enb_flicker_ro_s32(kEnbRoData_Table_510));
}
