#ifndef MENU_VMD_DEBUG_TWEAKER_H
#define MENU_VMD_DEBUG_TWEAKER_H

#include "types/all_types.h"

void EnbMenu_VmdTweaker_Build(void *unused_ctrl, EnbTweakerFolder *root_folder);
EnbTweakerComboBox *EnbTweakerComboBox_Init(
    EnbTweakerComboBox *box,
    const char *fmt,
    s32 *target_val,
    const EnbTweakerOption *options,
    s32 option_count,
    s32 flag);
void *EnbTweakerComboBox_Alloc(u32 size, const char *tag);
EnbTweakerComboBox *EnbTweakerComboBox_AddItem(
    EnbTweakerFolder *folder,
    const char *fmt,
    s32 *target_val,
    const EnbTweakerOption *options,
    s32 option_count,
    s32 flag);
void EnbMenu_TexPreview_InitDefaults(void *panel_raw);
void EnbMenu_TexPreview_BuildTweaker(void *panel_raw);

#endif /* MENU_VMD_DEBUG_TWEAKER_H */
