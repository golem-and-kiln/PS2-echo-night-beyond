#ifndef MENU_TWEAKER_TYPED_ITEMS_H
#define MENU_TWEAKER_TYPED_ITEMS_H

#include "common.h"
#include "types/all_types.h"

void *EnbTweakerS8Item_Destroy(void *self_raw, s16 delete_flag);
void *EnbTweakerU8Item_Destroy(void *self_raw, s16 delete_flag);
void *EnbTweakerS16Item_Destroy(void *self_raw, s16 delete_flag);
void *EnbTweakerU16Item_Destroy(void *self_raw, s16 delete_flag);
void *EnbTweakerFloatItem_Destroy(void *self_raw, s16 delete_flag);
void *EnbTweakerPtrFloatItem_Destroy(void *self_raw, s16 delete_flag);

void EnbTweakerS8Item_SetLabel(void *item_raw, const char *label);
void EnbTweakerU8Item_SetLabel(void *item_raw, const char *label);
void EnbTweakerS16Item_SetLabel(void *item_raw, const char *label);
void EnbTweakerU16Item_SetLabel(void *item_raw, const char *label);
void EnbTweakerFloatItem_SetLabel(void *item_raw, const char *label);
void EnbTweakerPtrFloatItem_SetLabel(void *item_raw, const char *label);

void EnbTweakerS8Item_StepValue(void *item_raw, s32 inc, s32 dec, s32 fast);
void EnbTweakerU8Item_StepValue(void *item_raw, s32 inc, s32 dec, s32 fast);
void EnbTweakerS16Item_StepValue(void *item_raw, s32 inc, s32 dec, s32 fast);
void EnbTweakerU16Item_StepValue(void *item_raw, s32 inc, s32 dec, s32 fast);
void EnbTweakerFloatItem_StepValue(void *item_raw, s32 inc, s32 dec, s32 fast);
void EnbTweakerPtrFloatItem_StepValue(void *item_raw, s32 inc, s32 dec, s32 fast);

void EnbTweakerPtrFloatItem_FormatValue(void *item_raw, char *out_buf, s32 buf_len);
void EnbTweakerFloatItem_FormatValue(void *item_raw, char *out_buf, s32 buf_len);
void EnbTweakerU16Item_FormatValue(void *item_raw, char *out_buf, s32 buf_len);
void EnbTweakerS16Item_FormatValue(void *item_raw, char *out_buf, s32 buf_len);
void EnbTweakerU8Item_FormatValue(void *item_raw, char *out_buf, s32 buf_len);
void EnbTweakerS8Item_FormatValue(void *item_raw, char *out_buf, s32 buf_len);

#endif /* MENU_TWEAKER_TYPED_ITEMS_H */
