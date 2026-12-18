#ifndef ACTOR_GHOST_MOTION_PROFILE_H
#define ACTOR_GHOST_MOTION_PROFILE_H

#include "common.h"


typedef struct EnbGhostTransitionCtrlLayout {
    u8 reserved_00[0x34];
    void *alt_slot_34;
    void *main_slot_38;
    u8 reserved_3c[0x174];
    s32 state_1b0;
} EnbGhostTransitionCtrlLayout;

void *EnbGhostMotionProfileA_InitMode10(void *factory_raw);
void *EnbGhostMotionProfileA_InitMode07(void *factory_raw);
void *EnbGhostMotionProfileA_InitMode09(void *factory_raw);
void *EnbGhostMotionProfileA_InitMode08(void *factory_raw);
void *EnbGhostMotionProfileA_InitMode06(void *factory_raw);
void *EnbGhostMotionProfileA_InitMode05(void *factory_raw);
void *EnbGhostMotionProfileA_InitMode04(void *factory_raw);
void *EnbGhostMotionProfileA_InitMode03(void *factory_raw);
void *EnbGhostMotionProfileA_InitMode02(void *factory_raw);
void *EnbGhostMotionProfileA_InitMode01(void *factory_raw);
void *EnbGhostMotionProfileA_InitMode00(void *factory_raw);

void *EnbGhostMotionProfileB_InitMode10(void *factory_raw);
void *EnbGhostMotionProfileB_InitMode07(void *factory_raw);
void *EnbGhostMotionProfileB_InitMode09(void *factory_raw);
void *EnbGhostMotionProfileB_InitMode08(void *factory_raw);
void *EnbGhostMotionProfileB_InitMode06(void *factory_raw);
void *EnbGhostMotionProfileB_InitMode05(void *factory_raw);
void *EnbGhostMotionProfileB_InitMode04(void *factory_raw);
void *EnbGhostMotionProfileB_InitMode03(void *factory_raw);
void *EnbGhostMotionProfileB_InitMode02(void *factory_raw);
void *EnbGhostMotionProfileB_InitMode01(void *factory_raw);
void *EnbGhostMotionProfileB_InitMode00(void *factory_raw);

void *EnbGhostMotionProfile_Create(void *factory_raw, s32 mode_id);

void EnbGhostTransitionCtrl_StartAltSlot(void *ctrl_raw);
void EnbGhostTransitionCtrl_Noop(void *ctrl_raw);
s32 EnbGhostTransitionCtrl_CancelCmd(void *ctrl_raw);
void EnbGhostTransitionCtrl_StartMainSlot(void *ctrl_raw);
void EnbGhostTransitionStateA_Reset(void *ctrl_raw);
s32 EnbGhostTransitionStateA_FinishAndCancel(void *ctrl_raw);
void EnbGhostTransitionStateA_SetActive(void *ctrl_raw);
s32 EnbGhostTransitionStateA_ConfirmCmd(void *ctrl_raw);
void EnbGhostTransitionStateA_SetPending(void *ctrl_raw);
void EnbGhostTransitionStateB_Reset(void *ctrl_raw);
s32 EnbGhostTransitionStateB_FinishAndCancel(void *ctrl_raw);
void EnbGhostTransitionStateB_SetActive(void *ctrl_raw);
s32 EnbGhostTransitionStateB_ConfirmCmd(void *ctrl_raw);
void EnbGhostTransitionStateB_SetPending(void *ctrl_raw);

#endif /* ACTOR_GHOST_MOTION_PROFILE_H */
