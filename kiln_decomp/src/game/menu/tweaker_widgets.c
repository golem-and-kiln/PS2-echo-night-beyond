/* Debug tweaker widgets, property schema loader, and scalar item constructors. */

#include <stdarg.h>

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
#include "menu/tweaker_widgets.h"

#define ENB_DEBUG_DRAW_SCALE_F 1000000.0f

static void enb_ensure_tweaker_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, &gEnbDebugPanel_ArenaAtexitNode);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void enb_format_prop_label(char *buf, const EnbTweakerPropSchema *schema, const EnbTweakerPropField *prop) {
    if (kEnbStr_EmptyTweakerFmt[0] != '\0') {
        CRT__strncpy(buf, kEnbStr_EmptyTweakerFmt, 0xFF);
        *EnbStr_OffsetPtr256(buf, 0xFF) = '\0';
    } else {
        *EnbStr_OffsetPtr256(buf, 0) = '\0';
    }
    EnbTweakerProp_FormatLabel(buf, kEnbStr_s_s, schema->max_name_len, prop->name, prop->desc);
}

static void *enb_alloc_tweaker_item(s32 size, const char *tag) {
    enb_ensure_tweaker_arena();
    return EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, size, tag);
}

static void enb_init_tweaker_item_base(EnbDebugWidgetBase *base, const EnbDebugWidgetVtable *vtable, const char *fmt) {
    base->vtable = &kEnbDebugMenuItem_Vtable;
    base->vtable = &kEnbDebugCommandItemBase_Vtable;
    base->visible_flag = 0U;
    base->parent_node = 0;
    base->prev_node = 0;
    base->next_node = 0;
    base->vtable = &kEnbDebugPanelBase_Vtable;
    base->vtable = vtable;
    if (kEnbStr_EmptyDebugLabel[0] != '\0') {
        CRT__strncpy(base->label, kEnbStr_EmptyDebugLabel, 0x3F);
        base->label[0x3F] = '\0';
    } else {
        base->label[0] = '\0';
    }
    if (fmt != NULL) {
        CRT__strncpy(base->label, fmt, 0x3F);
        base->label[0x3F] = '\0';
    } else {
        base->label[0] = '\0';
    }
}

/* 0x00138120 */
void EnbDebugComboBox_FormatValue(void *box_raw, char *out_buf, s32 buf_len) {
    EnbTweakerComboByte *box = box_raw;
    s32 idx = box->selected_idx;

    if (idx >= 0 && (u32)idx <= (u32)box->max_val) {
        s32 opt_idx = *box->display_val_ptr;
        CRT__snprintf(out_buf, buf_len - 1, box->fmt_buf, box->options[opt_idx].label);
    } else {
        CRT__strncpy(out_buf, kEnbStr_InvalidOptionJp, (u32)(buf_len - 1));
    }
}

/* 0x001381C0 */
void EnbDebugComboBox_StepAndCommit(void *box_raw, s32 delta, s32 wrap_flag, s32 step_scale) {
    EnbTweakerComboByte *box = box_raw;
    s32 idx;

    EnbTweakerWidget_StepValue(box, delta, wrap_flag, step_scale);
    idx = box->selected_idx;
    if (idx >= 0 && (u32)idx <= (u32)box->max_val) {
        *box->target_val_ptr = (u8)box->options[idx].value;
    }
}

/* 0x001393D0 */
void EnbTweakerFolder_Cleanup(void *folder_data, void *panel_raw, void *parent_raw, s32 flag) {
    EnbTweakerPropSchema *schema = folder_data;
    char *field_cursor = parent_raw;
    char *end_ptr = field_cursor + (u32)flag;
    s32 added_count = 0;
    s32 i = 0;

    while (i < schema->prop_count && field_cursor < end_ptr) {
        const EnbTweakerPropField *prop = schema->fields[i];

        if (prop->name[0] != '\0') {
            switch (prop->kind) {
            case 0:
                EnbTweakerFolder_AddS8Prop(schema, panel_raw, field_cursor, prop);
                break;
            case 1:
                EnbTweakerFolder_AddU8Prop(schema, panel_raw, field_cursor, prop);
                break;
            case 2:
                EnbTweakerFolder_AddS16Prop(schema, panel_raw, field_cursor, prop);
                break;
            case 3:
                EnbTweakerFolder_AddU16Prop(schema, panel_raw, field_cursor, prop);
                break;
            case 4:
            case 5:
                EnbTweakerFolder_AddS32Prop(schema, panel_raw, field_cursor, prop);
                break;
            case 6:
                EnbTweakerFolder_AddF32Prop(schema, panel_raw, field_cursor, prop);
                break;
            case 7:
                EnbTweakerFolder_AddPtrF32Prop(schema, panel_raw, field_cursor, prop);
                break;
            default:
                break;
            }
            added_count++;
        }

        field_cursor += kEnbTweaker_PropTable[prop->kind].field_size;
        i++;
    }

    if (added_count == 0) {
        EnbTweakerFolder_AddSeparator(panel_raw, kEnbStr_Text_12);
    }
}

/* 0x001395F0 */
s32 EnbTweakerPropSchema_Load(EnbTweakerPropSchema *schema, const char *path) {
    EnbFileSystemObj *fs = *gEnbFileSystem_ActivePtr;
    const s32 *data_header;
    char *cursor;
    s32 i;

    schema->prop_count = 0;
    if (fs->vtable->load_file(fs, &schema->buf, path, 1) == 0) {
        return 0;
    }

    data_header = schema->buf.data;
    schema->prop_count = data_header[0];
    schema->fields = EnbPtr_AdvanceBytes(schema->buf.data, 0x10);
    cursor = EnbPtr_AdvanceBytes(schema->fields, schema->prop_count * 4);

    for (i = 0; i < schema->prop_count; i++) {
        void *entry_void = cursor;
        const u8 *entry_bytes = entry_void;
        u8 kind = *entry_bytes;

        schema->fields[i] = entry_void;
        cursor += kEnbTweaker_PropTable[kind].struct_stride;
    }

    schema->max_name_len = 0;
    for (i = 0; i < schema->prop_count; i++) {
        EnbTweakerPropField *field = schema->fields[i];
        s32 len;

        field->name = cursor;
        len = (s32)strlen(cursor) + 1;
        if (schema->max_name_len < len) {
            schema->max_name_len = len;
        }
        cursor += len;
        field->desc = cursor;
        cursor += (s32)strlen(cursor) + 1;
    }
    return 1;
}

/* 0x0013A980 */
void EnbTweakerItem_Draw(void *item_raw, void *draw_ctx) {
    EnbDebugPanelView *item = item_raw;
    char line_buf[256];
    s32 i;

    for (i = 0; i < 256; i++) {
        line_buf[i] = kEnbDebug_EmptyPrintTemplate[i];
    }

    item->vtable.dispatch->format_value(item, line_buf, 0x100);
    line_buf[0xFF] = '\0';
    EnbDebugPanel_DrawLine(draw_ctx, line_buf);
}

/* 0x0013AA00 */
s32 EnbTweakerItem_HandleInput(void *item_raw, void *unused_root, void *input_raw) {
    EnbDebugPanelView *item = item_raw;
    const EnbDebugInputState *input = input_raw;

    (void)unused_root;
    item->vtable.dispatch->step_value(
        item,
        (input->pressed_buttons & 0x20U) != 0U,
        (input->pressed_buttons & 0x80U) != 0U,
        (input->repeat_buttons & 0x400U) != 0U);
    return 1;
}

/* 0x0013AA50 */
void EnbTweakerLabel_Draw(void *item_raw, void *draw_ctx) {
    const EnbDebugWidgetBase *item = item_raw;
    EnbDebugPanel_DrawLine(draw_ctx, item->label);
}

/* 0x0013AA60 */
void EnbDebugItem_FormatLabel(void *item_raw, const char *fmt, va_list args) {
    EnbDebugWidgetBase *item = item_raw;

    if (fmt != NULL) {
        SCE__vsnprintf(item->label, 0x40, fmt, args);
        *EnbStr_OffsetPtr(item->label, 0x3F) = '\0';
    } else {
        *EnbStr_OffsetPtr(item->label, 0) = '\0';
    }
}

/* 0x0013AAC0 */
void EnbTweakerItem_FormatTag(void *item_raw, const char *fmt, ...) {
    EnbDebugWidgetBase *item = item_raw;
    va_list args;

    va_start(args, fmt);
    if (fmt != NULL) {
        SCE__vsnprintf(item->label, 0x40, fmt, args);
        *EnbStr_OffsetPtr(item->label, 0x3F) = '\0';
    } else {
        *EnbStr_OffsetPtr(item->label, 0) = '\0';
    }
    va_end(args);
}

/* 0x0013ADA0 */
void EnbDebugPanel_DrawLine(void *region_raw, const char *fmt, ...) {
    EnbDebugDrawCtx *region = region_raw;
    va_list args;

    va_start(args, fmt);
    if (gEnbDebug_OverlayDrawSysPtr->overlay_enabled != 0U &&
        region->cur_line >= region->scroll_top &&
        region->cur_line < region->scroll_top + region->max_lines) {
        EnbDebugTextDrawScope scope;
        f32 y;

        scope.header_00 = 0;
        scope.active_flag = 1U;
        scope.scale = ENB_DEBUG_DRAW_SCALE_F;
        scope.vtable = &kEnbDebugTextDraw_Vtable;
        scope.target = region->target_obj;
        scope.vtable->begin_draw(&scope, scope.target);
        EnbPrintSystem_SetTabSize(gEnbDebug_OverlayDrawSysPtr, 0);
        y = region->pos_y + region->line_height * (f32)(region->cur_line - region->scroll_top);
        EnbDraw2D_DrawFormattedText(&scope, fmt, args, region->pos_x, y);
        scope.vtable = &kEnbDebugTextDraw_Vtable;
        scope.vtable->end_draw(&scope, scope.target);
    }
    va_end(args);
    region->cur_line++;
}

/* 0x0013AF40 */
void EnbTweakerFolder_AddS8Prop(void *schema_raw, void *folder_raw, void *target_raw, const void *prop_raw) {
    const EnbTweakerPropSchema *schema = schema_raw;
    EnbTweakerFolder *folder = folder_raw;
    const EnbTweakerPropField *prop = prop_raw;
    char label_buf[256];
    void *item;

    enb_format_prop_label(label_buf, schema, prop);
    item = enb_alloc_tweaker_item(0x5C, kEnbStr_Tweaker_7);
    if (item != NULL) {
        EnbTweakerS8Item_Init(
            item,
            label_buf,
            target_raw,
            prop->range.s8_range.min_val,
            prop->range.s8_range.max_val,
            prop->range.s8_range.step,
            0);
    }
    folder->vtable->add_item(folder, item, 1);
}

/* 0x0013B0A0 */
char *EnbTweakerProp_FormatLabel(char *dst, const char *fmt, ...) {
    va_list args;

    va_start(args, fmt);
    if (fmt != NULL) {
        SCE__vsnprintf(dst, 0x100, fmt, args);
        *EnbStr_OffsetPtr256(dst, 0xFF) = '\0';
    } else {
        *EnbStr_OffsetPtr256(dst, 0) = '\0';
    }
    va_end(args);
    return dst;
}

/* 0x0013B150 */
void EnbTweakerFolder_AddU8Prop(void *schema_raw, void *folder_raw, void *target_raw, const void *prop_raw) {
    const EnbTweakerPropSchema *schema = schema_raw;
    EnbTweakerFolder *folder = folder_raw;
    const EnbTweakerPropField *prop = prop_raw;
    char label_buf[256];
    void *item;

    enb_format_prop_label(label_buf, schema, prop);
    item = enb_alloc_tweaker_item(0x5C, kEnbStr_Tweaker_6);
    if (item != NULL) {
        EnbTweakerU8Item_Init(
            item,
            label_buf,
            target_raw,
            prop->range.u8_range.min_val,
            prop->range.u8_range.max_val,
            prop->range.u8_range.step,
            0);
    }
    folder->vtable->add_item(folder, item, 1);
}

/* 0x0013B2B0 */
void EnbTweakerFolder_AddS16Prop(void *schema_raw, void *folder_raw, void *target_raw, const void *prop_raw) {
    const EnbTweakerPropSchema *schema = schema_raw;
    EnbTweakerFolder *folder = folder_raw;
    const EnbTweakerPropField *prop = prop_raw;
    char label_buf[256];
    void *item;

    enb_format_prop_label(label_buf, schema, prop);
    item = enb_alloc_tweaker_item(0x60, kEnbStr_Tweaker_5);
    if (item != NULL) {
        EnbTweakerS16Item_Init(
            item,
            label_buf,
            target_raw,
            prop->range.s16_range.min_val,
            prop->range.s16_range.max_val,
            prop->range.s16_range.step,
            0);
    }
    folder->vtable->add_item(folder, item, 1);
}

/* 0x0013B410 */
void EnbTweakerFolder_AddU16Prop(void *schema_raw, void *folder_raw, void *target_raw, const void *prop_raw) {
    const EnbTweakerPropSchema *schema = schema_raw;
    EnbTweakerFolder *folder = folder_raw;
    const EnbTweakerPropField *prop = prop_raw;
    char label_buf[256];
    void *item;

    enb_format_prop_label(label_buf, schema, prop);
    item = enb_alloc_tweaker_item(0x60, kEnbStr_Tweaker_4);
    if (item != NULL) {
        EnbTweakerU16Item_Init(
            item,
            label_buf,
            target_raw,
            prop->range.u16_range.min_val,
            prop->range.u16_range.max_val,
            prop->range.u16_range.step,
            0);
    }
    folder->vtable->add_item(folder, item, 1);
}

/* 0x0013B570 */
void EnbTweakerFolder_AddS32Prop(void *schema_raw, void *folder_raw, void *target_raw, const void *prop_raw) {
    const EnbTweakerPropSchema *schema = schema_raw;
    EnbTweakerFolder *folder = folder_raw;
    const EnbTweakerPropField *prop = prop_raw;
    char label_buf[256];
    void *item;

    enb_format_prop_label(label_buf, schema, prop);
    item = enb_alloc_tweaker_item(0x68, kEnbStr_Tweaker_3);
    if (item != NULL) {
        EnbTweakerIntItem_Init(
            item,
            label_buf,
            target_raw,
            prop->range.s32_range.min_val,
            prop->range.s32_range.max_val,
            prop->range.s32_range.step,
            0);
    }
    folder->vtable->add_item(folder, item, 1);
}

/* 0x0013B6D0 */
void EnbTweakerFolder_AddF32Prop(void *schema_raw, void *folder_raw, void *target_raw, const void *prop_raw) {
    const EnbTweakerPropSchema *schema = schema_raw;
    EnbTweakerFolder *folder = folder_raw;
    const EnbTweakerPropField *prop = prop_raw;
    char label_buf[256];
    void *item;

    enb_format_prop_label(label_buf, schema, prop);
    item = enb_alloc_tweaker_item(0x68, kEnbStr_Tweaker_2);
    if (item != NULL) {
        EnbTweakerFloatItem_Init(
            item,
            label_buf,
            target_raw,
            0,
            prop->range.f32_range.min_val,
            prop->range.f32_range.max_val,
            prop->range.f32_range.step);
    }
    folder->vtable->add_item(folder, item, 1);
}

/* 0x0013B830 */
void EnbTweakerFolder_AddPtrF32Prop(void *schema_raw, void *folder_raw, void *target_raw, const void *prop_raw) {
    const EnbTweakerPropSchema *schema = schema_raw;
    EnbTweakerFolder *folder = folder_raw;
    const EnbTweakerPropField *prop = prop_raw;
    char label_buf[256];
    void *item;

    enb_format_prop_label(label_buf, schema, prop);
    item = enb_alloc_tweaker_item(0x68, kEnbStr_Tweaker);
    if (item != NULL) {
        f32 min_val = prop->range.f32_range.min_val;
        f32 max_val = prop->range.f32_range.max_val;
        f32 step_val = prop->range.f32_range.step;

        EnbTweakerPtrFloatItem_Init(item, label_buf, target_raw, &min_val, &max_val, &step_val, 0);
    }
    folder->vtable->add_item(folder, item, 1);
}

/* 0x0013B9A0 */
void *EnbDebugWidgetList_RemoveAt(void *list_raw, s32 index) {
    EnbDebugWidgetList *list = list_raw;
    s32 i;

    if (list->count <= 0) {
        return &list->items[list->count];
    }

    list->count--;
    for (i = index; i < list->count; i++) {
        list->items[i] = list->items[i + 1];
    }
    return &list->items[index];
}

/* 0x0013BA20 */
char *EnbStr_OffsetPtr256(char *buf, s32 offset) {
    return buf + offset;
}

/* 0x0013BA30 */
void *EnbTweakerPtrFloatItem_Init(void *item, const char *fmt, f32 *target_val, const f32 *min_val, const f32 *max_val, const f32 *step, s32 flag) {
    EnbTweakerFloatItem *node = item;
    EnbDebugWidgetBase *base = item;

    enb_init_tweaker_item_base(base, &kEnbTweakerPtrFloatItem_Vtable, fmt);
    node->value_ptr = target_val;
    node->step = *step;
    node->min_val = *min_val;
    node->max_val = *max_val;
    node->precision_flag = (u8)flag;
    return node;
}

/* 0x0013BB50 */
void *EnbTweakerFloatItem_Init(void *item, const char *fmt, f32 *target_val, s32 precision_flag, f32 min_val, f32 max_val, f32 step) {
    EnbTweakerFloatItem *node = item;
    EnbDebugWidgetBase *base = item;

    enb_init_tweaker_item_base(base, &kEnbTweakerFloatItem_Vtable, fmt);
    node->value_ptr = target_val;
    node->step = step;
    node->min_val = min_val;
    node->max_val = max_val;
    node->precision_flag = (u8)precision_flag;
    return node;
}

/* 0x0013BC60 */
void *EnbTweakerU16Item_Init(void *item, const char *fmt, u16 *target_val, s32 min_val, s32 max_val, s32 step, s32 flag) {
    EnbTweakerU16Item *node = item;
    EnbDebugWidgetBase *base = item;

    enb_init_tweaker_item_base(base, &kEnbTweakerU16Item_Vtable, fmt);
    node->value_ptr = target_val;
    node->step = (u16)step;
    node->min_val = (u16)min_val;
    node->max_val = (u16)max_val;
    node->wrap_flag = (u8)flag;
    return node;
}

/* 0x0013BD70 */
void *EnbTweakerS16Item_Init(void *item, const char *fmt, s16 *target_val, s32 min_val, s32 max_val, s32 step, s32 flag) {
    EnbTweakerS16Item *node = item;
    EnbDebugWidgetBase *base = item;

    enb_init_tweaker_item_base(base, &kEnbTweakerS16Item_Vtable, fmt);
    node->value_ptr = target_val;
    node->step = (s16)step;
    node->min_val = (s16)min_val;
    node->max_val = (s16)max_val;
    node->wrap_flag = (u8)flag;
    return node;
}

/* 0x0013BE80 */
void *EnbTweakerU8Item_Init(void *item, const char *fmt, u8 *target_val, s32 min_val, s32 max_val, s32 step, s32 flag) {
    EnbTweakerU8Item *node = item;
    EnbDebugWidgetBase *base = item;

    enb_init_tweaker_item_base(base, &kEnbTweakerU8Item_Vtable, fmt);
    node->value_ptr = target_val;
    node->step = (u8)step;
    node->min_val = (u8)min_val;
    node->max_val = (u8)max_val;
    node->wrap_flag = (u8)flag;
    return node;
}

/* 0x0013BF90 */
void *EnbTweakerS8Item_Init(void *item, const char *fmt, s8 *target_val, s32 min_val, s32 max_val, s32 step, s32 flag) {
    EnbTweakerS8Item *node = item;
    EnbDebugWidgetBase *base = item;

    enb_init_tweaker_item_base(base, &kEnbTweakerS8Item_Vtable, fmt);
    node->value_ptr = target_val;
    node->step = (s8)step;
    node->min_val = (s8)min_val;
    node->max_val = (s8)max_val;
    node->wrap_flag = (u8)flag;
    return node;
}
