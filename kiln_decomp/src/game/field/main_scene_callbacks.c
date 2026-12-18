/* Main game scene transition callbacks and mode-switch dispatchers. */

#include "field/main_scene_callbacks.h"
#include "globals.h"
#include "game_protos.h"

/* 0x001DFEE0 */
s32 EnbMainGameScene_EnterMode3(void *scene_raw) {
    EnbMainSceneCallbackView *scene = scene_raw;

    scene->mode_d04 = 3U;
    return EnbGhostCamSub_SendCmd(scene_raw, 3);
}

/* 0x001DFEF0 */
s32 EnbMainGameScene_SwitchToSlotD00(void *scene_raw) {
    EnbMainSceneCallbackView *scene = scene_raw;

    (void)scene->slot_d00;
    EnbSceneSwitch_ClearSlots(scene_raw);
    return 1;
}

/* 0x001DFF20 */
s32 EnbMainGameScene_DispatchSlot30(void *scene_raw, s32 mode) {
    EnbMainSceneCallbackView *scene = scene_raw;
    EnbMainSceneMsgObj *target = scene->msg_target_30;

    return target->vtable->dispatch_10(target, 0, 0x05190000, mode, 0);
}

/* 0x001DFF50 */
s32 EnbMainGameScene_EnterMode2(void *scene_raw) {
    EnbMainSceneCallbackView *scene = scene_raw;

    scene->mode_d04 = 2U;
    return EnbGhostCamSub_SendCmd(scene_raw, 2);
}

/* 0x001DFF60 */
void EnbMainGameScene_SwitchToSlotCfc(void *scene_raw) {
    EnbMainSceneCallbackView *scene = scene_raw;

    (void)scene->slot_cfc;
    EnbSceneSwitch_ClearSlots(scene_raw);
    EnbEchoSoundSys_SetStreamMasterVol(gEnbEcho3_AppInstancePtr, 1.0f);
}

/* 0x001DFFA0 */
void EnbMainGameScene_SwitchToSlotCec(void *scene_raw) {
    EnbMainSceneCallbackView *scene = scene_raw;

    scene->slot_cec->state_384 = 2;
    EnbSceneSwitch_ClearSlots(scene_raw);
}

/* 0x001DFFC0 */
s32 EnbMainGameScene_EnterMode4(void *scene_raw) {
    EnbMainSceneCallbackView *scene = scene_raw;

    scene->mode_d04 = 4U;
    return EnbGhostCamSub_SendCmd(scene_raw, 4);
}

/* 0x001DFFD0 */
void EnbMainGameScene_InitFirstSwitch(void *scene_raw) {
    EnbMainSceneCallbackView *scene = scene_raw;

    if (scene->init_flag_d05 == 0U) {
        EnbSceneSwitch_ClearSlots(scene_raw);
        scene->init_flag_d05 = 1U;
    }
}
