#ifndef ENB_FIELD_MAIN_SCENE_CALLBACKS_H
#define ENB_FIELD_MAIN_SCENE_CALLBACKS_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbMainSceneSlotTargetView {
    u8 reserved_00[0x384];               /* +0x000 */
    s32 state_384;                       /* +0x384 */
} EnbMainSceneSlotTargetView;

typedef struct EnbMainSceneMsgVtable {
    u32 reserved_00[4];                  /* +0x00 */
    s32 (*dispatch_10)(void *self, s32 a1, s32 msg_id, s32 param, s32 extra);
} EnbMainSceneMsgVtable;

typedef struct EnbMainSceneMsgObj {
    const EnbMainSceneMsgVtable *vtable; /* +0x00 */
} EnbMainSceneMsgObj;

typedef struct EnbMainSceneCallbackView {
    u8 reserved_00[0x30];                /* +0x000 */
    EnbMainSceneMsgObj *msg_target_30;   /* +0x030 */
    u8 reserved_34[0xCB8];               /* +0x034 */
    EnbMainSceneSlotTargetView *slot_cec;/* +0xCEC */
    u8 reserved_cf0[0x0C];               /* +0xCF0 */
    void *slot_cfc;                      /* +0xCFC */
    void *slot_d00;                      /* +0xD00 */
    u8 mode_d04;                         /* +0xD04 */
    u8 init_flag_d05;                    /* +0xD05 */
} EnbMainSceneCallbackView;

s32 EnbMainGameScene_EnterMode3(void *scene_raw);
s32 EnbMainGameScene_SwitchToSlotD00(void *scene_raw);
s32 EnbMainGameScene_DispatchSlot30(void *scene_raw, s32 mode);
s32 EnbMainGameScene_EnterMode2(void *scene_raw);
void EnbMainGameScene_SwitchToSlotCfc(void *scene_raw);
void EnbMainGameScene_SwitchToSlotCec(void *scene_raw);
s32 EnbMainGameScene_EnterMode4(void *scene_raw);
void EnbMainGameScene_InitFirstSwitch(void *scene_raw);

#endif /* ENB_FIELD_MAIN_SCENE_CALLBACKS_H */
