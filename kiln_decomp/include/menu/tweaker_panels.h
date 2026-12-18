#ifndef MENU_TWEAKER_PANELS_H
#define MENU_TWEAKER_PANELS_H

#include "common.h"
#include "types/all_types.h"

void *EnbDebugPanelLink_BaseDestroy(void *self_raw, s16 delete_flag);
void *EnbDebugPanel_Destroy(void *self_raw, s16 delete_flag);
void EnbDebugPanel_Draw(void *panel_raw, void *draw_ctx);
void EnbDebugPanel_UpdateInput(void *panel_raw, void *root_panel, void *input_raw);
void EnbDebugPanel_SelectAndRemove(void *panel_raw, void *target_raw);
void EnbDebugPanel_ClearChildren(void *panel_raw);
EnbDebugPanel *EnbDebugPanel_Construct(EnbDebugPanel *panel);
void EnbDebugTree_Print(const void *node_raw, void *print_sys);
const char *EnbDebugNode_Identity(const char *str);
const char *EnbDebugNode_IdentityAlt(const char *str);
const char *EnbDebugWidget_GetLabel(const void *node_raw);
void *EnbDebugNode_GetParent(const void *node_raw);
s32 EnbDebugPanel_AssignActive(void *self_raw, void *target_raw);
s32 EnbDebugPanel_AssignSelf(void *self_raw, void *target_raw);
void EnbDebugPanel_RenderItems(void *panel_raw, void *draw_ctx);
s32 EnbDebugPanel_HandleInput(void *panel_raw, void *root_panel, void *input_raw);
void EnbDebugPanel_RemoveChild(void *panel_raw, void *target_raw);
void EnbDebugPanel_AddChild(void *panel_raw, void *child_raw, s32 visible);
void EnbDebugPanel_AttachSubPanel(void *panel_raw, void *subpanel_raw);
EnbDebugPanel *EnbDebugPanel_AddSubPanel(EnbDebugPanel *parent, const char *title);
void *EnbTweakerFolder_Create(void *parent_folder, const char *fmt, ...);
void EnbTweakerFolder_AddSeparator(EnbTweakerFolder *folder, const char *fmt, ...);
s32 EnbDebugPanel_SetTitle(void *panel_raw, const char *fmt, ...);
void EnbDebugSubPanel_Slot20(void *panel_raw);
void *EnbDebugPanel_ConstructFormatted(void *panel_raw, const char *fmt, ...);
EnbDebugGsRegPanel *EnbDebugGsRegPanel_Construct(EnbDebugGsRegPanel *panel);

#endif /* MENU_TWEAKER_PANELS_H */
