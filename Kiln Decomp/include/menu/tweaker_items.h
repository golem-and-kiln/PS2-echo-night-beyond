#ifndef MENU_TWEAKER_ITEMS_H
#define MENU_TWEAKER_ITEMS_H

#include "common.h"
#include "types/all_types.h"

void EnbTweakerItem_NoopActivate(void *item_raw);
s32 EnbTweakerItem_InvokeCallback(void *item_raw);
s32 EnbTweakerItem_ReturnZero(void *item_raw);
void *EnbDebugPanelChildBase_Destroy(void *self_raw, s16 delete_flag);
void *EnbDebugPanelChildSub_Destroy(void *self_raw, s16 delete_flag);
void *EnbDebugComboBox_Destroy(void *self_raw, s16 delete_flag);
void *EnbDebugCommandLabel_Destroy(void *self_raw, s16 delete_flag);
s32 EnbDebugCommandLabel_ReturnZero(void *item_raw);
void EnbTweakerToggle_Noop(void *item_raw);
s32 EnbTweakerWidget_StepValue(void *widget, s32 delta, s32 wrap_flag, s32 step_scale);
s32 EnbDebugCommandLabel_Invoke(void *label_raw);
s32 EnbTweakerItem_FormatLabel(void *item_raw, char *dst, s32 max_len);
void EnbTweakerItem_SetLabel(void *item_raw, const char *fmt);
void *EnbTweakerIntItem_Init(void *item, const char *fmt, s32 *target_val, s32 min_val, s32 max_val, s32 step, s32 flag);

#endif /* MENU_TWEAKER_ITEMS_H */
