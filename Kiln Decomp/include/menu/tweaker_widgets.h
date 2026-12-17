#ifndef MENU_TWEAKER_WIDGETS_H
#define MENU_TWEAKER_WIDGETS_H

#include <stdarg.h>

#include "common.h"
#include "types/all_types.h"

void EnbDebugComboBox_FormatValue(void *box_raw, char *out_buf, s32 buf_len);
void EnbDebugComboBox_StepAndCommit(void *box_raw, s32 delta, s32 wrap_flag, s32 step_scale);
void EnbTweakerFolder_Cleanup(void *folder_data, void *panel_raw, void *parent_raw, s32 flag);
s32 EnbTweakerPropSchema_Load(EnbTweakerPropSchema *schema, const char *path);
void EnbTweakerItem_Draw(void *item_raw, void *draw_ctx);
s32 EnbTweakerItem_HandleInput(void *item_raw, void *unused_root, void *input_raw);
void EnbTweakerLabel_Draw(void *item_raw, void *draw_ctx);
void EnbDebugItem_FormatLabel(void *item_raw, const char *fmt, va_list args);
void EnbTweakerItem_FormatTag(void *item_raw, const char *fmt, ...);
void EnbDebugPanel_DrawLine(void *region_raw, const char *fmt, ...);
void EnbTweakerFolder_AddS8Prop(void *schema_raw, void *folder_raw, void *target_raw, const void *prop_raw);
char *EnbTweakerProp_FormatLabel(char *dst, const char *fmt, ...);
void EnbTweakerFolder_AddU8Prop(void *schema_raw, void *folder_raw, void *target_raw, const void *prop_raw);
void EnbTweakerFolder_AddS16Prop(void *schema_raw, void *folder_raw, void *target_raw, const void *prop_raw);
void EnbTweakerFolder_AddU16Prop(void *schema_raw, void *folder_raw, void *target_raw, const void *prop_raw);
void EnbTweakerFolder_AddS32Prop(void *schema_raw, void *folder_raw, void *target_raw, const void *prop_raw);
void EnbTweakerFolder_AddF32Prop(void *schema_raw, void *folder_raw, void *target_raw, const void *prop_raw);
void EnbTweakerFolder_AddPtrF32Prop(void *schema_raw, void *folder_raw, void *target_raw, const void *prop_raw);
void *EnbDebugWidgetList_RemoveAt(void *list_raw, s32 index);
char *EnbStr_OffsetPtr256(char *buf, s32 offset);
void *EnbTweakerPtrFloatItem_Init(void *item, const char *fmt, f32 *target_val, const f32 *min_val, const f32 *max_val, const f32 *step, s32 flag);
void *EnbTweakerFloatItem_Init(void *item, const char *fmt, f32 *target_val, s32 precision_flag, f32 min_val, f32 max_val, f32 step);
void *EnbTweakerU16Item_Init(void *item, const char *fmt, u16 *target_val, s32 min_val, s32 max_val, s32 step, s32 flag);
void *EnbTweakerS16Item_Init(void *item, const char *fmt, s16 *target_val, s32 min_val, s32 max_val, s32 step, s32 flag);
void *EnbTweakerU8Item_Init(void *item, const char *fmt, u8 *target_val, s32 min_val, s32 max_val, s32 step, s32 flag);
void *EnbTweakerS8Item_Init(void *item, const char *fmt, s8 *target_val, s32 min_val, s32 max_val, s32 step, s32 flag);

#endif /* MENU_TWEAKER_WIDGETS_H */
