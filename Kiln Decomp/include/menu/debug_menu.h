#ifndef MENU_DEBUG_MENU_H
#define MENU_DEBUG_MENU_H

#include "common.h"
#include "types/all_types.h"

EnbDebugCommandLabel *EnbDebugMenu_AddCommandLabel(EnbDebugPanel *panel, void *target_obj, const EnbPtmf *callback, u32 callback_param, const char *fmt, ...);
void *EnbDebugCommandBase_Destroy(void *self_raw, s16 delete_flag);
void *EnbDebugCommandItemBase_Destroy(void *self_raw, s16 delete_flag);
void *EnbDebugMenuItem_Destroy(void *self_raw, s16 delete_flag);
void *EnbDebugToggleItem_Destroy(void *self_raw, s16 delete_flag);
void *EnbDebugGroupBase_Destroy(void *self_raw, s16 delete_flag);
void *EnbPadSpriteCfg_BaseDestroy(void *self_raw, s16 delete_flag);
void *EnbDebugPanelLink_Destroy(void *self_raw, s16 delete_flag);
void *EnbDebugGsListDerived_Destroy(void *self_raw, s16 delete_flag);
void *EnbDebugGsListBase_Destroy(void *self_raw, s16 delete_flag);
void *EnbDebugSubPanel_Destroy(void *self_raw, s16 delete_flag);
void *EnbDebugPanelBase_Destroy(void *self_raw, s16 delete_flag);
void *EnbPadDefaultSprite_Destroy(void *self_raw, s16 delete_flag);
EnbDebugGsSubPanel *EnbDebugGsReg_CreateScissorPanel(EnbDebugGsRegPanel *parent);
void *EnbDebugGsPanel_Destroy(void *self_raw, s16 delete_flag);
EnbDebugGsSubPanel *EnbDebugGsReg_CreateClampPanel(EnbDebugGsRegPanel *parent);
EnbDebugGsSubPanel *EnbDebugGsReg_CreateAlphaPanel(EnbDebugGsRegPanel *parent);
EnbDebugGsSubPanel *EnbDebugGsReg_CreateTestPanel(EnbDebugGsRegPanel *parent);

#endif /* MENU_DEBUG_MENU_H */
