#ifndef TYPES_CORE_H
#define TYPES_CORE_H

#include "common.h"
#include "types/objects.h"
#include "types/math.h"

#define ENB_DMA_TAG_CNT_PREFIX 0x10000000U
#define ENB_DMA_TAG_RET_PREFIX 0x50000000U
#define ENB_SPAN_CTRL_CLASS_TAG 0x10000605U

typedef struct EnbStackVmContext {
    u8 vm_storage[0x15D4];
    u32 *stack_cursor;
} EnbStackVmContext;

typedef struct EnbChannelDescriptor {
    u32 current_offset;
    u32 total_length;
    u8 is_active;
    u8 tail_padding[3];
} EnbChannelDescriptor;

typedef struct EnbStreamTargetBlock {
    u32 lead_words[4];
    u32 start_value;
    s32 item_count;
} EnbStreamTargetBlock;

typedef struct EnbStreamTransferWindow {
    u32 mode_word;
    EnbStreamTargetBlock *target_block;
    s32 current_index;
    u32 control_word;
    s32 last_valid_index;
} EnbStreamTransferWindow;

typedef struct EnbByteQueueStorage {
    u32 vtable_word;
    u32 read_offset;
    u32 write_offset;
    u8 queue_bytes[0x100];
    u8 active_flag;
    u8 tail_padding[3];
} EnbByteQueueStorage;

typedef struct EnbTextStreamStorage {
    u32 vtable_word;
    u32 read_offset;
    u32 write_offset;
    u8 stream_bytes[0x100];
    u8 active_flag;
    u8 tail_padding[3];
} EnbTextStreamStorage;

typedef struct EnbInlineByteStream {
    const void *vtable_address;
    u8 *write_head;
    u32 write_offset;
    u32 buffer_capacity;
    u8 inline_bytes[0x40];
} EnbInlineByteStream;

typedef struct EnbTaggedTaskDescriptor {
    const void *vtable_address;
    u32 task_param;
    u8 active_flag;
    u8 tail_padding[3];
} EnbTaggedTaskDescriptor;

typedef struct EnbResourceRangeRecord {
    u32 base_slot_index;
    s32 min_key;
    s32 max_key;
} EnbResourceRangeRecord;

typedef struct EnbResourceDirectory {
    u32 directory_magic[3];
    s32 range_count;
    u32 directory_flags;
    u32 offsets_table_offset;
    u32 directory_reserved;
    EnbResourceRangeRecord ranges[1];
} EnbResourceDirectory;

typedef struct EnbRefCountedTarget {
    u8 target_header[0x5C];
    s32 ref_count;
} EnbRefCountedTarget;

typedef struct EnbProfileSample {
    u32 sample_tag;
    u32 timestamp_ticks;
    u32 reserved_word;
} EnbProfileSample;

typedef struct EnbProfileStack {
    u8 stack_storage[0x80];
    EnbProfileSample *stack_cursor;
} EnbProfileStack;

typedef struct EnbSingletonController {
    const void *vtable_address;
    u32 owner_param;
} EnbSingletonController;

typedef struct EnbTaskNode {
    const void *vtable_address;
    struct EnbTaskNode *next_node;
    struct EnbTaskNode *prev_node;
    s32 priority;
    u32 task_flags;
    u8 enabled_flag;
    u8 paused_flag;
    u8 state_byte;
    u8 pad_byte;
    void *user_data;
} EnbTaskNode;

typedef struct EnbSpanController {
    u32 class_tag;         /* Expected tag: ENB_SPAN_CTRL_CLASS_TAG (0x10000605) */
    u8 reserved_04[0xCC];  /* +0x04..+0xCF: opaque span controller state */
    EnbVec3f axis_vec;     /* +0xD0: dot-product direction/basis vector */
    u8 reserved_dc[0xA0];  /* +0xDC..+0x17B: opaque intermediate fields */
    f32 active_scalar;     /* +0x17C: returned when is_active != 0 */
    u8 reserved_180[0x24]; /* +0x180..+0x1A3: opaque trailing range fields */
    f32 first_start;       /* +0x1A4: primary range start/near scalar */
    f32 first_end;         /* +0x1A8: primary range end/far scalar */
    f32 second_start;      /* +0x1AC: secondary range start/near scalar */
    f32 second_end;        /* +0x1B0: secondary range end/far scalar */
    f32 span_secondary_a;  /* +0x1B4: auxiliary span parameter A */
    f32 span_secondary_b;  /* +0x1B8: auxiliary span parameter B */
    u8 is_active;          /* +0x1BC: gates active_scalar */
    u8 tail_padding[3];
} EnbSpanController;

typedef struct EnbCoreEnvMetrics {
    u8 reserved_00[0x34];  /* +0x00..+0x33: environment metrics prefix */
    f32 metric_a;          /* +0x34: environment metric A */
    f32 metric_b;          /* +0x38: environment metric B */
} EnbCoreEnvMetrics;

typedef struct EnbCoreEnvView {
    u8 reserved_00[0x124]; /* +0x00..+0x123: environment view prefix */
    EnbCoreEnvMetrics *sub_metrics; /* +0x124 on 32-bit guest */
} EnbCoreEnvView;

typedef struct EnbCoreEnvRoot {
    u32 header_word;       /* +0x00: header word / class tag */
    EnbCoreEnvView *env_view; /* +0x04 on 32-bit guest */
} EnbCoreEnvRoot;

STATIC_ASSERT(sizeof(EnbChannelDescriptor) == 0x0C, "EnbChannelDescriptor size mismatch");
STATIC_ASSERT(offsetof(EnbChannelDescriptor, is_active) == 0x08, "EnbChannelDescriptor is_active mismatch");
STATIC_ASSERT(sizeof(EnbStreamTargetBlock) == 0x18, "EnbStreamTargetBlock size mismatch");
STATIC_ASSERT(offsetof(EnbStreamTargetBlock, start_value) == 0x10, "EnbStreamTargetBlock start_value mismatch");
STATIC_ASSERT(offsetof(EnbStreamTargetBlock, item_count) == 0x14, "EnbStreamTargetBlock item_count mismatch");
STATIC_ASSERT(sizeof(EnbByteQueueStorage) == 0x110, "EnbByteQueueStorage size mismatch");
STATIC_ASSERT(offsetof(EnbByteQueueStorage, active_flag) == 0x10C, "EnbByteQueueStorage active_flag mismatch");
STATIC_ASSERT(sizeof(EnbTextStreamStorage) == 0x110, "EnbTextStreamStorage size mismatch");
STATIC_ASSERT(offsetof(EnbTextStreamStorage, active_flag) == 0x10C, "EnbTextStreamStorage active_flag mismatch");
STATIC_ASSERT(sizeof(EnbResourceRangeRecord) == 0x0C, "EnbResourceRangeRecord size mismatch");
STATIC_ASSERT(sizeof(EnbResourceDirectory) == 0x28, "EnbResourceDirectory size mismatch");
STATIC_ASSERT(sizeof(EnbRefCountedTarget) == 0x60, "EnbRefCountedTarget size mismatch");
STATIC_ASSERT(sizeof(EnbProfileSample) == 0x0C, "EnbProfileSample size mismatch");
STATIC_ASSERT(offsetof(EnbSpanController, axis_vec) == 0xD0, "EnbSpanController axis_vec mismatch");
STATIC_ASSERT(offsetof(EnbSpanController, active_scalar) == 0x17C, "EnbSpanController active_scalar mismatch");
STATIC_ASSERT(offsetof(EnbSpanController, first_start) == 0x1A4, "EnbSpanController first_start mismatch");
STATIC_ASSERT(offsetof(EnbSpanController, second_start) == 0x1AC, "EnbSpanController second_start mismatch");
STATIC_ASSERT(offsetof(EnbSpanController, span_secondary_a) == 0x1B4, "EnbSpanController span_secondary_a mismatch");
STATIC_ASSERT(offsetof(EnbSpanController, is_active) == 0x1BC, "EnbSpanController is_active mismatch");
STATIC_ASSERT(offsetof(EnbCoreEnvMetrics, metric_a) == 0x34, "EnbCoreEnvMetrics metric_a mismatch");
STATIC_ASSERT(offsetof(EnbCoreEnvMetrics, metric_b) == 0x38, "EnbCoreEnvMetrics metric_b mismatch");


/* Super-Wave B Types (core.h) */

/* Task-hook vtable invoked each frame by EnbEcho3App update/late/post loops (0x18 bytes on PS2). */
typedef struct EnbTaskHookVtable {
    u32 reserved_00;
    u32 reserved_04;
    void *(*destroy)(void *self, s16 delete_flag);
    void (*on_update)(void *self);
    void (*on_late_update)(void *self);
    void (*on_post_update)(void *self);
} EnbTaskHookVtable;

/* Embedded virtual-base task hook node (0x08 bytes on PS2). */
typedef struct EnbTaskHookNode {
    const EnbTaskHookVtable *vtable;
    s32 base_offset;
} EnbTaskHookNode;

/* Pointer list header for registered update/draw task hooks (0x18 bytes on PS2). */
typedef struct EnbTaskHookList {
    const void *vtable;
    u8 locked_flag;
    u8 pad_05[3];
    u32 reserved_08;
    EnbTaskHookNode **items;
    s32 count;
    s32 capacity;
} EnbTaskHookList;

/* Flat pointer push-back array used for subsystem registration (0x10 bytes on PS2). */
typedef struct EnbTaskPtrArray {
    u32 reserved_00;
    u32 reserved_04;
    void **items;
    s32 count;
} EnbTaskPtrArray;

/* Single CPU/GS timer span sample (0x0C bytes, pointer-free on PS2 & x64). */
typedef struct EnbPerfSpan {
    u32 start_ticks;
    u32 elapsed_ticks;
    u8 active_flag;
    u8 pad_09[3];
} EnbPerfSpan;

/* Accumulated CPU/GS timer counter (0x0C bytes, pointer-free on PS2 & x64). */
typedef struct EnbPerfCounter {
    u32 start_ticks;
    u32 total_ticks;
    u8 running_flag;
    u8 pad_09[3];
} EnbPerfCounter;

/* Bank of 20 profiler spans embedded inside EnbPerfCounterTask (0xF4 bytes on PS2). */
typedef struct EnbPerfSampleBank {
    void *base_ptr;
    EnbPerfSpan samples[20];
} EnbPerfSampleBank;

/* Resettable per-frame profiler stats buffer (0x5C bytes on PS2). */
typedef struct EnbPerfFrameStats {
    u32 stat_a;
    u32 stat_b;
    u8 active_flag;
    u8 pad_09[3];
    u32 stat_c;
    u32 stat_d;
    u8 sub_flag_a;
    u8 pad_15[3];
    u8 reserved_18[0x40];
    u8 sub_flag_b;
    u8 pad_59[3];
} EnbPerfFrameStats;

/* Performance timing graph head passed to EnbPerfSample_Start (0x18 bytes on PS2). */
typedef struct EnbPerfGraphState {
    u32 start_ticks;
    u8 reserved_04[0x14];
} EnbPerfGraphState;

/* Frame performance counter task registered with EnbEcho3App and EnbDrawSystem (0x19C bytes on PS2). */
typedef struct EnbPerfCounterTask {
    EnbTaskHookNode *update_hook_ptr;
    EnbTaskHookNode *draw_hook_ptr;
    const void *vtable;
    EnbPerfGraphState graph_state;
    EnbPerfFrameStats frame_stats;
    EnbPerfSampleBank sample_bank;
    EnbPerfCounter total_counter;
    EnbPerfSpan frame_span;
    EnbTaskHookNode update_hook;
    EnbTaskHookNode draw_hook;
} EnbPerfCounterTask;

/* Text/line output slot inside EnbDrawSystemBase (0x20 bytes on PS2). */
typedef struct EnbPrintLineItem {
    u32 state_00;
    u32 state_04;
    u32 state_08;
    u8 active_flag;
    u8 pad_0d[3];
    EnbOwnedMemBuf text_buf;
} EnbPrintLineItem;

/* Font/page slot inside EnbDrawSystemBase (0x130 bytes on PS2). */
typedef struct EnbPrintSlot {
    u32 state_00;
    u8 reserved_04[0x24];
    u32 state_28;
    u32 state_2c;
    u32 state_30;
    s32 slot_id;
    EnbOwnedMemBuf buf_a;
    EnbOwnedMemBuf buf_b;
    u8 reserved_58[0xD8];
} EnbPrintSlot;

/* Debug print / overlay text system (0x2D8 bytes on PS2). */
typedef struct EnbDrawSystemBase {
    const void *vtable;
    u8 reserved_04[0x14];
    EnbOwnedMemBuf shared_buf;
    u32 reserved_28;
    u8 overlay_enabled;
    u8 pad_2d[3];
    EnbPrintSlot slots[2];
    u8 reserved_290[0x08];
    EnbPrintLineItem lines[2];
} EnbDrawSystemBase;


/* Super-Wave C Types (core.h) */

/* SwC c1 */
typedef struct EnbTaskIterVtable {
    u32 reserved_00;
    u32 reserved_04;
    void *(*destroy)(void *self, s16 delete_flag);
    void (*slot_0c)(void *self);
    s32 (*step)(void *self, void *iter_state);
} EnbTaskIterVtable;

typedef struct EnbTaskIterObj {
    const EnbTaskIterVtable *vtable;
} EnbTaskIterObj;

typedef struct EnbTaskIterState {
    s32 count;
    s32 param;
    s32 index;
} EnbTaskIterState;

typedef struct EnbPerfFrameStatsObj {
    EnbArrayStorage array_a;
    EnbArrayStorage array_b;
    u8 reserved_18[0x44];
} EnbPerfFrameStatsObj;

typedef struct EnbPerfCounterTaskObj {
    EnbTaskHookNode *update_hook_ptr;
    EnbTaskHookNode *draw_hook_ptr;
    const void *vtable;
    EnbPerfGraphState graph_state;
    EnbPerfFrameStatsObj frame_stats;
    EnbPerfSampleBank sample_bank;
    EnbArrayStorage total_counter;
    EnbArrayStorage frame_span;
    EnbTaskHookNode update_hook;
    EnbTaskHookNode draw_hook;
} EnbPerfCounterTaskObj;


/* Super-Wave E Types (core.h) */

/* SwE c1 */
/* ---- Super-Wave E C1 Types (Core) ---- */
typedef struct EnbTypeIdHeader {
    u32 vtable_word;
    s32 ref_count;
} EnbTypeIdHeader;

typedef struct EnbPrintFontDesc {
    u8 reserved_00[0x10];
    u64 tex0_10;
} EnbPrintFontDesc;

typedef struct EnbPrintFontTexInfo {
    u8 reserved_00[0x08];
    s16 glyph_h_08;
} EnbPrintFontTexInfo;

typedef struct EnbPrintSlotExt {
    u32 state_00;
    u8 reserved_04[0x14];
    u64 tex0_reg_18;
    u64 tex1_reg_20;
    u32 state_28;
    u32 state_2c;
    u32 state_30;
    s32 slot_id;
    EnbOwnedMemBuf buf_a;
    u32 buf_b_vtable;
    EnbPrintFontDesc *font_desc_4c;
    u32 buf_b_count;
    u8 buf_b_owned;
    u8 pad_55[3];
    u8 font_ctx_58[0x40];
    const EnbPrintFontTexInfo *tex_info_98;
    u8 reserved_9c[0x94];
} EnbPrintSlotExt;

typedef struct EnbPrintSystemExt {
    const void *vtable;
    f32 origin_x_04;
    f32 origin_y_08;
    union {
        u32 color_rgba_0c;
        struct {
            u8 color_r_0c;
            u8 color_g_0d;
            u8 color_b_0e;
            u8 color_a_0f;
        };
    };
    u64 *dma_prev_10;
    u8 disable_draw_14;
    u8 frame_pending_15;
    u8 pad_16[2];
    EnbOwnedMemBuf shared_buf;
    u32 line_idx_28;
    u8 overlay_enabled;
    u8 pad_2d[3];
    EnbPrintSlotExt slots[2];
    s32 active_slot_290;
    f32 font_scale_294;
    EnbPrintLineItem lines[2];
} EnbPrintSystemExt;

typedef struct EnbPrintScopeVtable {
    u32 reserved_00[3];
    void (*begin_scope)(void *scope, void *line_item);
    void (*end_scope)(void *scope);
} EnbPrintScopeVtable;

typedef struct EnbPrintScopeGuard {
    void *owner_00;
    u8 active_04;
    u8 pad_05[3];
    f32 line_step_08;
    const EnbPrintScopeVtable *vtable_0c;
} EnbPrintScopeGuard;

typedef struct EnbPrintDmaCursor {
    u32 base_address;
    u64 *write_ptr_04;
    u64 *end_ptr_08;
} EnbPrintDmaCursor;

/* SwE c2 */
/* Super-Wave E Cluster C2: Print Cursor, Scope & Writer Views */
typedef struct EnbGifCursorStateView {
    u32 base_address;
    u64 *write_ptr;
    u32 reserved_08;
    u8 active_flag;
    u8 pad_0d[3];
} EnbGifCursorStateView;

typedef struct EnbFontCcmHeader {
    u64 reserved_00;
    u64 reserved_08;
    u64 tex0;
} EnbFontCcmHeader;

typedef struct EnbDebugTextWriterVtable {
    u32 reserved_00[3];
    void (*begin)(void *self, void *line);
    void (*end)(void *self);
} EnbDebugTextWriterVtable;

typedef struct EnbDebugTextWriterView {
    void *gif_cursor;
    u8 is_open;
    u8 pad_05[3];
    f32 scale;
    const EnbDebugTextWriterVtable *vtable;
} EnbDebugTextWriterView;

typedef struct EnbDebugTextScopeView {
    EnbGifCursorStateView *gif_cursor;
} EnbDebugTextScopeView;

#endif /* TYPES_CORE_H */
