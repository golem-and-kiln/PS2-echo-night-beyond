#ifndef MENU_TWEAKER_COMBO_BYTE_H
#define MENU_TWEAKER_COMBO_BYTE_H

#include "common.h"
#include "types/all_types.h"

void EnbDebugRect_Accumulate(EnbDebugRectAccum *dst, const EnbRect4i *src);
void EnbDebugRect_Union(EnbRect4i *dst, const EnbRect4i *a, const EnbRect4i *b);
void *EnbDebugPanel_DestroyChildList(void *self_raw, s16 delete_flag);
void EnbTweakerComboOption_FormatLabel(EnbTweakerComboByte *widget, char *out_buf, s32 buf_size);
s32 EnbTweakerComboByte_StepHitOption(EnbTweakerComboByte *widget, s32 delta, s32 wrap_flag, s32 step_scale);
void *EnbHitDebugHook_ResetScale(void *obj_raw);

#endif /* MENU_TWEAKER_COMBO_BYTE_H */
