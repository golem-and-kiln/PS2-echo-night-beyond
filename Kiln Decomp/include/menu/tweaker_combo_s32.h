#ifndef ENB_MENU_TWEAKER_COMBO_S32_H
#define ENB_MENU_TWEAKER_COMBO_S32_H

#include "common.h"
#include "types/all_types.h"

#ifdef __cplusplus
extern "C" {
#endif

void *EnbTweakerComboS32_Destroy(void *self_raw, s16 delete_flag);
void EnbTweakerComboS32_FormatValue(void *widget_raw, char *out_buf, s32 buf_size);
void EnbTweakerComboS32_StepValue(void *widget_raw, s32 delta, s32 wrap_flag, s32 step_scale);

#ifdef __cplusplus
}
#endif

#endif /* ENB_MENU_TWEAKER_COMBO_S32_H */
