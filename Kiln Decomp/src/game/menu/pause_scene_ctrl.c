/* Pause screen scene controller and overlay drawing (0x0026E0F0..0x0026E2C0). */

#include "menu/pause_scene_ctrl.h"
#include "globals.h"
#include "game_protos.h"
#include "types/menu.h"
#include "types/render.h"

#define ENB_PAUSE_SCENE_OWNER_ID 0x3E7U
#define ENB_PAUSE_PAD_START_MASK 0x08U

/* 0x0026E0F0 */
void EnbPauseScene_OnRenderOverlay(void *scene_raw, void *ctx_raw) {
    (void)scene_raw;
    (void)ctx_raw;
}

/* 0x0026E100 */
void EnbPauseScene_DrawOverlayText(void *scene_raw, void *ctx_raw) {
    EnbDrawSystemBase *print_sys = gEnbDebug_OverlayDrawSysPtr;
    EnbDebugTextDrawScope scope;

    (void)scene_raw;
    EnbPrintSystem_SelectSlot(print_sys, 1);

    scope.header_00 = 0;
    scope.active_flag = 1U;
    scope.scale = 1000000.0f;
    scope.vtable = &kEnbDebugTextDraw_Vtable;
    scope.target = ctx_raw;
    scope.vtable->begin_draw(&scope, scope.target);

    EnbPrintSystem_SetTabSize(print_sys, 0xA0);
    EnbPrintSystem_SetFontSize(print_sys, 0x14);
    EnbDebugTextWriter_DrawFormatted(&scope, kEnbStr_PAUSE, 320.0f, 224.0f);

    scope.vtable = &kEnbDebugTextDraw_Vtable;
    scope.vtable->end_draw(&scope, scope.target);

    EnbPrintSystem_SelectSlot(print_sys, 0);
}

/* 0x0026E200 */
void EnbPauseScene_OnUpdate(void *scene_raw, void *pad_raw) {
    EnbPauseSceneState *scene = (EnbPauseSceneState *)scene_raw;
    const EnbPausePadView *pad = (const EnbPausePadView *)pad_raw;

    if (scene->armed == 0) {
        scene->armed = 1;
    } else if ((pad->buttons_pressed & ENB_PAUSE_PAD_START_MASK) != 0U) {
        EnbGhostCamSub_SendCmd(scene, 0);
    }
}

/* 0x0026E250 */
void EnbPauseScene_OnEnter(void *scene_raw) {
    EnbPauseSceneState *scene = (EnbPauseSceneState *)scene_raw;
    scene->armed = 0;
}

/* 0x0026E260 */
void *EnbPauseScene_Construct(void *scene_raw) {
    EnbPauseSceneState *scene = (EnbPauseSceneState *)scene_raw;

    EnbRenderChainBinding_Init((EnbRenderChainBinding *)scene, ENB_PAUSE_SCENE_OWNER_ID);
    scene->vtable_primary = gEnbData_Table_611;
    scene->vtable_draw = gEnbData_Table_612;
    return scene;
}

/* 0x0026E2B0 */
void EnbPauseScene_RenderOverlayThunk(void *sub_raw, void *ctx_raw) {
    EnbPauseScene_DrawOverlayText((u8 *)sub_raw - 0x04, ctx_raw);
}

/* 0x0026E2C0 */
void *EnbPauseScene_DestroySubThunk(void *sub_raw, s16 delete_flag) {
    return EnbMainSceneStub_Destroy((u8 *)sub_raw - 0x04, delete_flag);
}
