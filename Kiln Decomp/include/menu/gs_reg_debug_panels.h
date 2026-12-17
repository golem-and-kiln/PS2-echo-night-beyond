#ifndef MENU_GS_REG_DEBUG_PANELS_H
#define MENU_GS_REG_DEBUG_PANELS_H

#include "common.h"
#include "types/all_types.h"

void *EnbDebugGsRegPanel_Destroy(void *self_raw, s16 delete_flag);
void EnbDebugGsRegPanel_RemoveChild(EnbDebugGsRegPanel *panel, void *target_raw);
s32 EnbDebug_DrawSceneOverlay(void *debug_state, void *render_ctx);
void EnbDebugGsScissorPanel_ApplyDraw(EnbDebugGsScissorPanel *panel, EnbDrawViewport *viewport);
void EnbDebugGsScissorPanel_ApplyPreview(EnbDebugGsScissorPanel *panel, EnbDrawViewport *viewport);
void EnbDebugGsScissorPanel_Init(void *panel_raw);
void EnbDebugGsScissorPanel_BuildTweaker(EnbDebugGsScissorPanel *panel);

#endif /* MENU_GS_REG_DEBUG_PANELS_H */
