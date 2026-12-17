#include "core/perf_counter_task.h"

#include "hw/ee_regs.h"
#include <stdarg.h>

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

static void enb_perf_copy_bounded_str(char *dst, const char *src, s32 max_len) {
    if (src != NULL) {
        char *nul_slot;
        CRT__strncpy(dst, src, max_len);
        nul_slot = Crt_InternalHelper_091(dst, max_len);
        *nul_slot = '\0';
    } else {
        char *nul_slot = Crt_InternalHelper_091(dst, 0);
        *nul_slot = '\0';
    }
}

static void enb_perf_format_tag(char *dst, const char *fmt, va_list args) {
    enb_perf_copy_bounded_str(dst, kEnbStr_Empty, 31);
    if (fmt != NULL) {
        char *nul_slot;
        SCE__vsnprintf(dst, 32, fmt, args);
        nul_slot = Crt_InternalHelper_091(dst, 31);
        *nul_slot = '\0';
    } else {
        char *nul_slot = Crt_InternalHelper_091(dst, 0);
        *nul_slot = '\0';
    }
}

/* 0x001CC080 */
void EnbProfileScope_PopSample(void *out_sample_raw, void *cursor_ptr_raw) {
    EnbProfileSample *out_sample = out_sample_raw;
    EnbProfileSample **cursor_ptr = cursor_ptr_raw;
    EnbProfileSample *cur = *cursor_ptr;
    *cursor_ptr = cur + 1;
    *out_sample = *cur;
}

/* 0x001CC120 */
s32 EnbPerfCounterTask_InitLabels(EnbPerfCounterTask *task) {
    void *task_raw = task;
    EnbPerfCounterTaskObj *task_obj = task_raw;
    EnbPerfNamedSample *samples;
    s32 i;

    task->graph_state.start_ticks =
        EE_T0_COUNT + (gEnbProfile_TimerOverflowCount * gEnbProfile_TimerScale);
    CRT__memset(task->graph_state.reserved_04, 0, 0x14U);
    task->sample_bank.base_ptr = &task->total_counter;

    samples = task_obj->frame_span.data;
    for (i = 0; i < task_obj->frame_span.capacity; i++) {
        samples[i].value = 0;
    }
    return 0;
}

/* 0x001CC1B0 */
s32 EnbPerfCounterTask_TickUpdate(EnbPerfCounterTask *task) {
    void *task_raw = task;
    EnbPerfCounterTaskObj *task_obj = task_raw;
    void *print_sys = gEnbPrint_SystemPtr;
    void *slot_base = task->graph_state.reserved_04;
    const void *fmt_a_raw = kEnbRoData_Table_2077;
    const void *fmt_b_raw = kEnbRoData_Table_2078;
    const char *fmt_a = fmt_a_raw;
    const char *fmt_b = fmt_b_raw;
    EnbPerfNamedSample *samples;
    s32 count;
    s32 i;
    f32 y;

    EnbOverlay_DrawStatusText(print_sys, fmt_a, 32.0, 32.0, *EnbPerfCounterTask_GetSlotPtr(slot_base, 2));
    EnbOverlay_DrawStatusText(print_sys, fmt_b, 32.0, 52.0, *EnbPerfCounterTask_GetSlotPtr(slot_base, 3));
    EnbOverlay_DrawStatusText(print_sys, kEnbStr_d_60, 32.0, 72.0, gEnbGp_State_74);

    y = 92.0f;
    samples = task_obj->frame_span.data;
    count = task_obj->frame_span.capacity;
    for (i = 0; i < count; i++) {
        if (samples[i].enabled != 0U) {
            const char *name_ptr = EnbPtr_AdvanceBytesAlt(samples[i].name, 0);
            if (*name_ptr != '\0') {
                EnbOverlay_DrawStatusText(
                    print_sys,
                    kEnbStr_S_24s_5d,
                    272.0,
                    (f64)y,
                    samples[i].name,
                    samples[i].value);
                y += 20.0f;
            }
        }
    }
    return 0;
}

/* 0x001CC320 */
s32 EnbPerfCounterTask_DispatchPhase(EnbPerfCounterTask *task, s32 phase) {
    u32 now_ticks = EE_T0_COUNT + (gEnbProfile_TimerOverflowCount * gEnbProfile_TimerScale);
    u32 delta = now_ticks - task->graph_state.start_ticks;
    u32 *slot = EnbPerfCounterTask_GetSlotPtr(task->graph_state.reserved_04, phase & 0xFF);
    *slot = delta;
    return 0;
}

/* 0x001CC380 */
s32 EnbPerfCounterTask_InitComboSlot(EnbPerfCounterTask *task, s32 index, const char *fmt, ...) {
    void *task_raw = task;
    EnbPerfCounterTaskObj *task_obj = task_raw;
    EnbPerfNamedSample *samples = task_obj->frame_span.data;
    EnbPerfNamedSample *entry = &samples[index];
    EnbName32 label_buf;
    EnbPerfComboWidget **widgets;
    va_list args;

    va_start(args, fmt);
    if (fmt != NULL) {
        char *nul_slot;
        SCE__vsnprintf(entry->name, 0x20, fmt, args);
        nul_slot = Crt_InternalHelper_091(entry->name, 0x1F);
        *nul_slot = '\0';
    } else {
        char *nul_slot = Crt_InternalHelper_091(entry->name, 0);
        *nul_slot = '\0';
    }
    va_end(args);

    enb_perf_copy_bounded_str(label_buf.text, kEnbStr_Empty, 31);
    EnbName32_Format(&label_buf, kEnbStr_S_16s_s, entry->name);

    widgets = task_obj->total_counter.data;
    widgets[index]->vtable->set_fmt(widgets[index], label_buf.text);
    return 1;
}

/* 0x001CC4D0 */
void EnbPerfCounterTask_SetupHooks(void) {
}

/* 0x001CC4E0 */
s32 EnbPerfCounterTask_AttachDebugMenu(EnbPerfCounterTask *task, EnbDebugPanel *panel, s32 flags) {
    void *task_raw = task;
    EnbPerfCounterTaskObj *task_obj = task_raw;
    const void *tag_a_raw = kEnbRoData_Table_2079;
    const void *tag_b_raw = kEnbRoData_Table_2080;
    const void *fmt_item_raw = kEnbRoData_Table_2081;
    const char *tag_a = tag_a_raw;
    const char *tag_b = tag_b_raw;
    const char *fmt_item = fmt_item_raw;
    EnbTweakerFolder *folder;
    void *mem_scope = NULL;
    s32 i;

    EnbMemTracker_TagPtr(&mem_scope, tag_a);
    folder = EnbTweakerFolder_Create(panel, tag_b);
    EnbPerfCounterTask_AllocWidgetArray(&task_obj->total_counter, flags, kEnbStr_pDbMenuNode);
    EnbPerfCounterTask_AllocSampleArray(&task_obj->frame_span, flags, kEnbStr_aProcInfo);

    if (flags > 0) {
        EnbPerfNamedSample *samples = task_obj->frame_span.data;
        void **widgets = task_obj->total_counter.data;

        for (i = 0; i < flags; i++) {
            EnbName32 item_name;
            EnbDebugComboBox *combo;
            const void *combo_vt_raw = kEnbTweakerComboU8_Vtable;

            enb_perf_copy_bounded_str(item_name.text, kEnbStr_Empty, 31);
            EnbName32_Format(&item_name, fmt_item, i);

            if (gEnbMemoryArena_Initialized == 0U) {
                EnbMemoryArena_Construct(&gEnbMemoryArena);
                Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbBss_Buffer_314);
                gEnbMemoryArena_Initialized = 1U;
            }
            combo = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x74, kEnbStr_ComboBox_4);
            if (combo != NULL) {
                s32 opt_idx = 0;
                u8 cur_val;
                EnbTweakerIntItem_Init(combo, item_name.text, &combo->selected_index, 0, 1, 1, 1);
                combo->vtable = combo_vt_raw;
                combo->target_byte = &samples[i].enabled;
                combo->options = kEnbDebugOpt_OffOnPair;

                if (combo->max_option_index >= 0) {
                    cur_val = *combo->target_byte;
                    while (opt_idx <= combo->max_option_index) {
                        if (combo->options[opt_idx].value == (s32)cur_val) {
                            break;
                        }
                        opt_idx++;
                    }
                    if (opt_idx > combo->max_option_index) {
                        opt_idx = -1;
                    }
                } else {
                    opt_idx = -1;
                }
                combo->selected_index = opt_idx;
            }

            folder->vtable->add_item(folder, combo, 1);
            widgets[i] = combo;
        }
    }

    {
        static const u32 *const k_default_labels[16] = {
            kEnbRoData_Table_2082, kEnbRoData_Table_2083, kEnbRoData_Table_2084, kEnbRoData_Table_2085,
            kEnbRoData_Table_2086, kEnbRoData_Table_2087, kEnbRoData_Table_2088, kEnbRoData_Table_2089,
            kEnbRoData_Table_2090, kEnbRoData_Table_2091, kEnbRoData_Table_2092, kEnbRoData_Table_2093,
            kEnbRoData_Table_2094, kEnbRoData_Table_2095, kEnbRoData_Table_2096, kEnbRoData_Table_2097
        };
        for (i = 0; i < 16; i++) {
            const void *lbl_raw = k_default_labels[i];
            const char *lbl = lbl_raw;
            EnbPerfCounterTask_InitComboSlot(task, i, lbl);
        }
    }

    EnbMemTracker_DetachScope(&mem_scope, -1);
    return 0;
}

/* 0x001CC8B0 */
s32 EnbPerfCounterTask_AllocSampleArray(EnbArrayStorage *storage, s32 count, const char *fmt, ...) {
    va_list args;

    va_start(args, fmt);
    if (storage->owned != 0U) {
        if (storage->data != NULL) {
            EnbNewArrayHeader *hdr = storage->data;
            EnbMemoryArena_Delete(hdr - 1);
        }
        storage->owned = 0U;
    }
    storage->data = NULL;
    storage->capacity = 0;

    if (count > 0) {
        char tag_buf[64];
        void *raw_mem;

        enb_perf_format_tag(tag_buf, fmt, args);
        raw_mem = EnbMemoryArena_OpNew((u32)(count * (s32)sizeof(EnbPerfNamedSample) + 0x10), tag_buf);
        storage->data = CRT____construct_new_array(
            raw_mem,
            EnbPerfSampleItem_Init,
            NULL,
            (u32)sizeof(EnbPerfNamedSample),
            count);
        storage->capacity = count;
        storage->owned = 1U;
    }
    va_end(args);
    return (storage->data != NULL) ? 1 : 0;
}

/* 0x001CCA20 */
void *EnbPerfSampleItem_Init(void *item_raw) {
    EnbPerfNamedSample *item = item_raw;
    enb_perf_copy_bounded_str(item->name, kEnbStr_Empty, 31);
    item->enabled = 0U;
    item->value = 0;
    return item;
}

/* 0x001CCA90 */
s32 EnbPerfCounterTask_AllocWidgetArray(EnbArrayStorage *storage, s32 count, const char *fmt, ...) {
    va_list args;

    va_start(args, fmt);
    if (storage->owned != 0U) {
        EnbMemoryArena_Delete(storage->data);
        storage->owned = 0U;
    }
    storage->data = NULL;
    storage->capacity = 0;

    if (count > 0) {
        char tag_buf[64];

        enb_perf_format_tag(tag_buf, fmt, args);
        storage->data = EnbMemoryArena_OpNew((u32)(count * 4), tag_buf);
        storage->capacity = count;
        storage->owned = 1U;
    }
    va_end(args);
    return (storage->data != NULL) ? 1 : 0;
}

/* 0x001CCBD0 */
u32 *EnbPerfCounterTask_GetSlotPtr(void *base_raw, s32 index) {
    u32 *base = base_raw;
    return &base[index];
}
