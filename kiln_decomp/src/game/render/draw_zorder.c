#include "render/draw_zorder.h"

#include <stdarg.h>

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

static void enb_zorder_ensure_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, &gEnbDraw_ArenaCleanupGuard);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void enb_zorder_format_tag(char *tag_buf, const char *fmt, va_list args) {
    const char *empty_str = kEnbStr_Empty;
    char *nul_slot;

    if (empty_str != NULL) {
        CRT__strncpy(tag_buf, empty_str, 31);
        nul_slot = Crt_InternalHelper_091(tag_buf, 31);
        *nul_slot = '\0';
    } else {
        nul_slot = Crt_InternalHelper_091(tag_buf, 0);
        *nul_slot = '\0';
    }

    if (fmt != NULL) {
        SCE__vsnprintf(tag_buf, 32, fmt, args);
        nul_slot = Crt_InternalHelper_091(tag_buf, 31);
        *nul_slot = '\0';
    } else {
        nul_slot = Crt_InternalHelper_091(tag_buf, 0);
        *nul_slot = '\0';
    }
}

static void enb_zorder_push_node(EnbDrawZOrderContext *zorder, s32 bucket_idx, s32 slot_id, void *payload) {
    s32 node_index = zorder->node_count;

    if (node_index < (s32)zorder->nodes_slot.capacity) {
        EnbDrawOrderNodeEx *nodes = zorder->nodes_slot.data;
        EnbDrawOrderNodeEx **bucket_heads = zorder->heads_slot.data;
        s32 *bucket_counts = zorder->counts_slot.data;
        EnbDrawOrderNodeEx *node = &nodes[node_index];

        zorder->node_count = node_index + 1;
        node->payload = payload;
        node->next = bucket_heads[bucket_idx];
        bucket_heads[bucket_idx] = node;
        node->priority = slot_id;
        bucket_counts[slot_id] += 1;
    } else if (gEnbDraw_WarnZOrderOverflow != 0U) {
        s32 choice = EnbDebug_AssertPrompt(kEnbStr_EN3_Draw_cpp, ENB_DRAW_ZORDER_WARN_LINE, kEnbDraw_ZOrderOverflowMsg);
        gEnbDraw_WarnZOrderOverflow = ((choice & 0xFF) == 1) ? 1U : 0U;
    }
}

static void enb_zorder_clear_raw_slot(EnbDrawMemSlot12 *slot) {
    if (slot->owned != 0U) {
        EnbMemoryArena_Delete(slot->data);
        slot->owned = 0U;
    }
    slot->data = NULL;
    slot->capacity = 0U;
}

static void enb_zorder_link_pass(EnbDrawZOrderContext *zorder, s32 bucket_idx, u8 target_flag) {
    EnbDrawOrderNodeEx **bucket_heads = zorder->heads_slot.data;
    EnbDrawOrderNodeEx **bucket_tails = zorder->tails_slot.data;
    const u8 *bucket_flags = zorder->flags_slot.data;
    EnbDrawOrderNodeEx *node = bucket_heads[bucket_idx];
    s32 max_idx = zorder->max_priority - 1;

    while (node != NULL) {
        if (bucket_flags[node->priority] == target_flag) {
            const s32 *clamped = EnbMath_ClampS32Ptr(&kEnbDraw_ZOrderClampMinFlush, &node->priority, &max_idx);
            s32 prio = *clamped;
            if (prio >= 0) {
                node->sort_next = bucket_tails[prio];
                bucket_tails[prio] = node;
            }
        }
        node = node->next;
    }
}

/* 0x00145140 */
void *EnbScreenTexDesc_Init(void *tex_desc_raw, u32 tbp0, s32 psm, s32 width, s32 height, u64 clut_or_misc) {
    EnbScreenTexDesc *tex_desc = tex_desc_raw;
    s32 tbw = (width >= 0) ? (width >> 6) : ((width + 0x3F) >> 6);

    tex_desc->tex0 = ((u64)(s64)psm << 24) | ((u64)(s64)tbw << 16) | (u64)(s64)(s32)tbp0;
    tex_desc->clut_or_misc = clut_or_misc;
    tex_desc->width = width;
    tex_desc->height = height;
    tex_desc->viewport_rect.x0 = 0;
    tex_desc->viewport_rect.y0 = 0;
    tex_desc->viewport_rect.x1 = width;
    tex_desc->viewport_rect.y1 = height;
    tex_desc->clear_rgba = ENB_SCREEN_TEX_NEG_ZERO_BITS;
    tex_desc->origin_pos.x = 1.0f;
    tex_desc->origin_pos.y = 1.0f;
    tex_desc->origin_pos.z = 1.0f;
    return tex_desc_raw;
}

/* 0x001451D0 */
void EnbDrawZOrderTable_Flush(void *zorder_raw, void *render_ctx) {
    EnbDrawZOrderContext *zorder = zorder_raw;
    EnbDrawOrderNodeEx **bucket_tails = zorder->tails_slot.data;
    s32 head_cap = (s32)zorder->heads_slot.capacity;
    s32 i;

    for (i = head_cap - 1; i >= 0; i--) {
        enb_zorder_link_pass(zorder, i, 0U);
    }
    for (i = 0; i < (s32)zorder->heads_slot.capacity; i++) {
        enb_zorder_link_pass(zorder, i, 1U);
    }

    for (i = 0; i < zorder->max_priority; i++) {
        EnbDrawOrderNodeEx *node = bucket_tails[i];
        while (node != NULL) {
            EnbDrawOrderPayload *payload = node->payload;
            payload->vtable->flush(payload, render_ctx);
            node = node->sort_next;
        }
    }
}

/* 0x001453F0 */
void EnbDrawZOrderTable_EnqueueDirect(void *zorder_raw, s32 slot_id, void *payload, s32 bucket_idx) {
    EnbDrawZOrderContext *zorder = zorder_raw;

    if (bucket_idx < 0) {
        return;
    }
    enb_zorder_push_node(zorder, bucket_idx, slot_id, payload);
}

/* 0x001454C0 */
void EnbDrawZOrderTable_EnqueueProjected(void *zorder_raw, s32 bucket_id, void *payload, const EnbVec4f *pos) {
    EnbDrawZOrderContext *zorder = zorder_raw;
    f32 proj_z = (zorder->proj_mat.m[0][2] * pos->x)
                 + (zorder->proj_mat.m[1][2] * pos->y)
                 + (zorder->proj_mat.m[2][2] * pos->z)
                 + (zorder->proj_mat.m[3][2] * pos->w);
    f32 norm = (proj_z - zorder->z_min) / zorder->z_range;
    s32 raw_prio = (s32)(zorder->max_priority_f32 * norm);
    s32 max_idx = zorder->max_priority - 1;
    const s32 *clamped = EnbMath_ClampS32Ptr(&kEnbDraw_ZOrderClampMinProj, &raw_prio, &max_idx);
    s32 prio = *clamped;

    if (prio >= 0) {
        s32 head_idx = prio + 1;
        if (head_idx >= 0) {
            enb_zorder_push_node(zorder, head_idx, bucket_id, payload);
        }
    }
}

/* 0x00145640 */
void EnbDrawZOrderTable_ResetBuckets(void *zorder_raw) {
    EnbDrawZOrderContext *zorder = zorder_raw;
    EnbDrawOrderNodeEx *nodes = zorder->nodes_slot.data;
    s32 i;

    for (i = 0; i < (s32)zorder->nodes_slot.capacity; i++) {
        nodes[i].payload = NULL;
        nodes[i].next = NULL;
        nodes[i].sort_next = NULL;
    }

    CRT__memset(zorder->heads_slot.data, 0, zorder->heads_slot.capacity << 2);
    CRT__memset(zorder->tails_slot.data, 0, zorder->tails_slot.capacity << 2);
    CRT__memset(zorder->counts_slot.data, 0, zorder->counts_slot.capacity << 2);
    zorder->node_count = 0;
}

/* 0x001456F0 */
void EnbGhostTrailNode_Cleanup(void *node) {
    EnbDrawZOrderContext *zorder = node;

    if (zorder->nodes_slot.owned != 0U) {
        CRT____destroy_new_array(zorder->nodes_slot.data, EnbDrawChainNode_Destroy);
        zorder->nodes_slot.owned = 0U;
    }
    zorder->nodes_slot.data = NULL;
    zorder->nodes_slot.capacity = 0U;

    enb_zorder_clear_raw_slot(&zorder->heads_slot);
    enb_zorder_clear_raw_slot(&zorder->tails_slot);
    enb_zorder_clear_raw_slot(&zorder->flags_slot);
}

/* 0x001457A0 */
s32 EnbDrawZOrderTable_InitBuckets(void *zorder_raw, s32 bucket_count, s32 priority_levels, f32 z_min, f32 z_max) {
    EnbDrawZOrderContext *zorder = zorder_raw;
    void *counts_raw = &zorder->counts_slot;

    zorder->max_priority_plus2 = priority_levels + 2;

    if (EnbDrawZOrder_AllocNodes(&zorder->nodes_slot, ENB_DRAW_ZORDER_INITIAL_NODE_CAP,
                                 kEnbStr_TMemory_d_7, ENB_DRAW_ZORDER_INITIAL_NODE_CAP) == 0) {
        return 0;
    }
    if (EnbDrawZOrder_AllocWords(&zorder->heads_slot, zorder->max_priority_plus2,
                                 kEnbStr_TMemory_d_6, zorder->max_priority_plus2) == 0) {
        return 0;
    }
    if (EnbDrawZOrder_AllocWords(&zorder->tails_slot, bucket_count,
                                 kEnbStr_TMemory_d_6, bucket_count) == 0) {
        return 0;
    }
    if (EnbDrawZOrder_AllocBytes(&zorder->flags_slot, bucket_count,
                                 kEnbStr_TMemory_d_5, bucket_count) == 0) {
        return 0;
    }
    if (EnbDynArrayS32_AllocStorage(counts_raw, bucket_count, kEnbStr_TMemory_d_3, bucket_count) == 0) {
        return 0;
    }

    CRT__memset(zorder->flags_slot.data, 0, zorder->flags_slot.capacity);

    zorder->bucket_count = bucket_count;
    zorder->max_priority = priority_levels;
    zorder->z_min = z_min;
    zorder->z_max = z_max;
    zorder->max_priority_f32 = (f32)priority_levels;
    zorder->z_range = z_max - z_min;

    EnbDrawZOrderTable_ResetBuckets(zorder);
    return 1;
}

/* 0x00145990 */
s32 EnbDrawZOrder_AllocBytes(void *slot_raw, s32 byte_count, const char *fmt, ...) {
    EnbDrawMemSlot12 *slot = slot_raw;
    char tag_buf[64];
    va_list args;

    va_start(args, fmt);
    enb_zorder_clear_raw_slot(slot);
    if (byte_count > 0) {
        enb_zorder_format_tag(tag_buf, fmt, args);
        slot->data = EnbMemoryArena_OpNew((u32)byte_count, tag_buf);
        slot->capacity = (u32)byte_count;
        slot->owned = 1U;
    }
    va_end(args);
    return (slot->data != NULL) ? 1 : 0;
}

/* 0x00145AD0 */
s32 EnbDrawZOrder_AllocWords(void *slot_raw, s32 word_count, const char *fmt, ...) {
    EnbDrawMemSlot12 *slot = slot_raw;
    char tag_buf[64];
    va_list args;

    va_start(args, fmt);
    enb_zorder_clear_raw_slot(slot);
    if (word_count > 0) {
        enb_zorder_format_tag(tag_buf, fmt, args);
        slot->data = EnbMemoryArena_OpNew((u32)(word_count << 2), tag_buf);
        slot->capacity = (u32)word_count;
        slot->owned = 1U;
    }
    va_end(args);
    return (slot->data != NULL) ? 1 : 0;
}

/* 0x00145C10 */
s32 EnbDrawZOrder_AllocNodes(void *slot_raw, s32 elem_count, const char *fmt, ...) {
    EnbDrawMemSlot12 *slot = slot_raw;
    char tag_buf[64];
    va_list args;

    va_start(args, fmt);
    if (slot->owned != 0U) {
        CRT____destroy_new_array(slot->data, EnbDrawChainNode_Destroy);
        slot->owned = 0U;
    }
    slot->data = NULL;
    slot->capacity = 0U;

    if (elem_count > 0) {
        void *raw_mem;
        enb_zorder_format_tag(tag_buf, fmt, args);
        raw_mem = EnbMemoryArena_OpNew((u32)((elem_count * 0x14) + 0x10), tag_buf);
        slot->data = CRT____construct_new_array(
            raw_mem, EnbDrawOrderNode_Construct, EnbDrawChainNode_Destroy, 0x14, elem_count);
        slot->capacity = (u32)elem_count;
        slot->owned = 1U;
    }
    va_end(args);
    return (slot->data != NULL) ? 1 : 0;
}

/* 0x00145D80 */
void *EnbDrawZOrderTable_Construct(void *zorder_raw) {
    EnbDrawZOrderContext *zorder = zorder_raw;

    zorder->vtable = kEnbDrawBase_Vtable;
    zorder->vtable = kEnbRenderBufferSet_Vtable;

    zorder->nodes_slot.data = NULL;
    zorder->nodes_slot.capacity = 0U;
    zorder->nodes_slot.owned = 0U;

    zorder->heads_slot.data = NULL;
    zorder->heads_slot.capacity = 0U;
    zorder->heads_slot.owned = 0U;

    zorder->tails_slot.data = NULL;
    zorder->tails_slot.capacity = 0U;
    zorder->tails_slot.owned = 0U;

    zorder->flags_slot.data = NULL;
    zorder->flags_slot.capacity = 0U;
    zorder->flags_slot.owned = 0U;

    zorder->counts_slot.data = NULL;
    zorder->counts_slot.capacity = 0U;
    zorder->counts_slot.owned = 0U;

    zorder->bucket_count = 0;
    zorder->max_priority_plus2 = 0;
    zorder->max_priority = 0;
    zorder->z_min = 0.0f;
    zorder->z_max = 0.0f;
    zorder->max_priority_f32 = 0.0f;
    zorder->z_range = 0.0f;

    sceVu0UnitMatrix(&zorder->proj_mat);
    return zorder;
}

/* 0x00145E20 */
void *EnbDrawOrderNode_Construct(void *node_raw) {
    EnbDrawOrderNodeEx *node = node_raw;

    node->vtable = kEnbDrawOrderNode_Vtable;
    node->payload = NULL;
    node->next = NULL;
    node->sort_next = NULL;
    node->priority = 0;
    return node;
}

/* 0x00145E50 */
void *EnbDrawComboBox_Destroy(void *self_raw, s16 delete_flag) {
    EnbTweakerComboBox *combo = self_raw;

    if (combo == NULL) {
        return NULL;
    }

    combo->base.vtable = kEnbDrawComboBox_Vtable;
    combo->base.vtable = kEnbDebugPanel_ExtVtable;
    combo->base.vtable = &kEnbDebugPanelBase_Vtable;
    combo->base.vtable = &kEnbDebugCommandItemBase_Vtable;
    combo->base.vtable = &kEnbDebugMenuItem_Vtable;

    if (delete_flag > 0) {
        enb_zorder_ensure_arena();
        EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 3U, combo);
    }
    return combo;
}

/* 0x00145F30 */
void *EnbDrawTargetSub_Destroy(void *self_raw, s16 delete_flag) {
    EnbDrawTargetSub *sub = self_raw;

    if (sub == NULL) {
        return NULL;
    }

    sub->vtable = kEnbDrawTargetSub_Vtable;
    EnbOwnedMemBuf_Clear(&sub->mem_buf);
    sub->state_04 = 0U;
    {
        const void *vt_sub = kEnbPrintOwnedBufSub_Vtable;
        const void *vt_base = kEnbPrintOwnedBufBase_Vtable;
        const void *vt_link = kEnbSceneLinkCursor_Vtable;

        sub->mem_buf.vtable = vt_sub;
        sub->mem_buf.vtable = vt_base;
        EnbOwnedMemBuf_Clear(&sub->mem_buf);
        sub->mem_buf.vtable = vt_link;
        EnbOwnedMemBuf_Clear(&sub->mem_buf);
    }
    sub->vtable = kEnbDrawBase_Vtable;

    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(sub);
    }
    return sub;
}

/* 0x00146040 */
void EnbDrawComboBox_FormatValue(void *widget_raw, char *out_buf, s32 buf_size) {
    EnbTweakerComboBox *combo = widget_raw;
    s32 idx = combo->selected_idx;

    if (idx >= 0 && (u32)idx <= (u32)combo->base.max_val) {
        s32 opt_idx = *combo->base.value_ptr;
        CRT__snprintf(out_buf, buf_size - 1, combo->base.label, combo->options[opt_idx].label);
    } else {
        CRT__strncpy(out_buf, kEnbStr_DrawInvalidTweakerValue, buf_size - 1);
    }
}

/* 0x001460E0 */
void EnbDrawComboBox_StepValue(void *widget_raw, s32 delta, s32 wrap_flag, s32 step_scale) {
    EnbTweakerComboBox *combo = widget_raw;
    s32 idx;

    EnbTweakerWidget_StepValue(combo, delta, wrap_flag, step_scale);
    idx = combo->selected_idx;
    if (idx >= 0 && (u32)idx <= (u32)combo->base.max_val) {
        u8 *target = combo->target_ptr;
        *target = (u8)combo->options[idx].value;
    }
}
