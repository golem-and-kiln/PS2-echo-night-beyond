#ifndef CORE_PERF_COUNTER_TASK_H
#define CORE_PERF_COUNTER_TASK_H

#include "types/all_types.h"
#include "game_protos.h"
#include "globals.h"

#ifndef ENB_SWG_C3_CORE_TYPES_DEFINED
#define ENB_SWG_C3_CORE_TYPES_DEFINED

/* Named per-frame performance counter entry stored in frame_span.data (0x28 bytes on PS2). */
typedef struct EnbPerfNamedSample {
    u8 enabled;     /* +0x00 */
    char name[32];  /* +0x01..+0x20 */
    u8 pad_21[3];   /* +0x21..+0x23 */
    s32 value;      /* +0x24 */
} EnbPerfNamedSample;

/* Vtable slice for combo-box widget label formatting at slot +0x20. */
typedef struct EnbPerfComboWidgetVtable {
    u32 reserved_00[8];
    void (*set_fmt)(void *self, const char *fmt);
} EnbPerfComboWidgetVtable;

typedef struct EnbPerfComboWidget {
    const EnbPerfComboWidgetVtable *vtable;
} EnbPerfComboWidget;

#endif /* ENB_SWG_C3_CORE_TYPES_DEFINED */

void EnbProfileScope_PopSample(void *out_sample_raw, void *cursor_ptr_raw);
s32 EnbPerfCounterTask_InitLabels(EnbPerfCounterTask *task);
s32 EnbPerfCounterTask_TickUpdate(EnbPerfCounterTask *task);
s32 EnbPerfCounterTask_DispatchPhase(EnbPerfCounterTask *task, s32 phase);
s32 EnbPerfCounterTask_InitComboSlot(EnbPerfCounterTask *task, s32 index, const char *fmt, ...);
void EnbPerfCounterTask_SetupHooks(void);
s32 EnbPerfCounterTask_AttachDebugMenu(EnbPerfCounterTask *task, EnbDebugPanel *panel, s32 flags);
s32 EnbPerfCounterTask_AllocSampleArray(EnbArrayStorage *storage, s32 count, const char *fmt, ...);
void *EnbPerfSampleItem_Init(void *item_raw);
s32 EnbPerfCounterTask_AllocWidgetArray(EnbArrayStorage *storage, s32 count, const char *fmt, ...);
u32 *EnbPerfCounterTask_GetSlotPtr(void *base_raw, s32 index);

#endif /* CORE_PERF_COUNTER_TASK_H */
