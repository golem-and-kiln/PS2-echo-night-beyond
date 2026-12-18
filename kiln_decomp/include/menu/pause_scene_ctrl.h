#ifndef ENB_MENU_PAUSE_SCENE_CTRL_H
#define ENB_MENU_PAUSE_SCENE_CTRL_H

#include "common.h"

/*
 * Pause screen scene controller, debug text overlay, and secondary base thunks
 * (0x0026E0F0..0x0026E2C0).
 */

typedef struct EnbPauseSceneState {
    const void *vtable_primary;     /* 0x00 */
    const void *vtable_draw;        /* 0x04 */
    u32 owner_handle;               /* 0x08 */
    u8 reserved_0c[0x04];           /* 0x0C */
    s32 armed;                      /* 0x10 */
} EnbPauseSceneState; /* sizeof == 0x14 */

typedef struct EnbPausePadView {
    u32 buttons_held;               /* 0x00 */
    u32 buttons_pressed;            /* 0x04 */
} EnbPausePadView;

void EnbPauseScene_OnRenderOverlay(void *scene_raw, void *ctx_raw);
void EnbPauseScene_DrawOverlayText(void *scene_raw, void *ctx_raw);
void EnbPauseScene_OnUpdate(void *scene_raw, void *pad_raw);
void EnbPauseScene_OnEnter(void *scene_raw);
void *EnbPauseScene_Construct(void *scene_raw);
void EnbPauseScene_RenderOverlayThunk(void *sub_raw, void *ctx_raw);
void *EnbPauseScene_DestroySubThunk(void *sub_raw, s16 delete_flag);

#endif
