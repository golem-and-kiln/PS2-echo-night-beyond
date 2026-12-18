#ifndef RENDER_DRAW_ZORDER_H
#define RENDER_DRAW_ZORDER_H

#include "common.h"
#include "types/all_types.h"

#define ENB_SCREEN_TEX_NEG_ZERO_BITS 0x80000000U
#define ENB_DRAW_ZORDER_INITIAL_NODE_CAP 0x100
#define ENB_DRAW_ZORDER_WARN_LINE 0xDE

void *EnbScreenTexDesc_Init(void *tex_desc_raw, u32 tbp0, s32 psm, s32 width, s32 height, u64 clut_or_misc);
void EnbDrawZOrderTable_Flush(void *zorder_raw, void *render_ctx);
void EnbDrawZOrderTable_EnqueueDirect(void *zorder_raw, s32 slot_id, void *payload, s32 bucket_idx);
void EnbDrawZOrderTable_EnqueueProjected(void *zorder_raw, s32 bucket_id, void *payload, const EnbVec4f *pos);
void EnbDrawZOrderTable_ResetBuckets(void *zorder_raw);
void EnbGhostTrailNode_Cleanup(void *node);
s32 EnbDrawZOrderTable_InitBuckets(void *zorder_raw, s32 bucket_count, s32 priority_levels, f32 z_min, f32 z_max);
s32 EnbDrawZOrder_AllocBytes(void *slot_raw, s32 byte_count, const char *fmt, ...);
s32 EnbDrawZOrder_AllocWords(void *slot_raw, s32 word_count, const char *fmt, ...);
s32 EnbDrawZOrder_AllocNodes(void *slot_raw, s32 elem_count, const char *fmt, ...);
void *EnbDrawZOrderTable_Construct(void *zorder_raw);
void *EnbDrawOrderNode_Construct(void *node_raw);
void *EnbDrawComboBox_Destroy(void *self_raw, s16 delete_flag);
void *EnbDrawTargetSub_Destroy(void *self_raw, s16 delete_flag);
void EnbDrawComboBox_FormatValue(void *widget_raw, char *out_buf, s32 buf_size);
void EnbDrawComboBox_StepValue(void *widget_raw, s32 delta, s32 wrap_flag, s32 step_scale);

#endif /* RENDER_DRAW_ZORDER_H */
