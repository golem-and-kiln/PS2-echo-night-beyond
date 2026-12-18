#include "actor/ghost_motion_profile.h"

#include "types/all_types.h"
#include "globals.h"
#include "game_protos.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

/* External callee at 0x00249980 (lifted in swL_c1a). */
extern void EnbGhostSteerState_ResetTimers(void *state_raw);

static void *enb_init_ghost_mode_subobject(void *factory_raw, const void *derived_vtable) {
    EnbBaseSceneObject *sub = (EnbBaseSceneObject *)((u8 *)factory_raw + 4);

    if (sub != NULL) {
        sub->vtable_address = kEnbBaseSceneObject_AltVtable;
        sub->vtable_address = kEnbBaseSceneObject_Vtable;
        sub->vtable_address = gEnbData_Table_461;
        sub->vtable_address = derived_vtable;
    }
    return sub;
}

/* 0x0024A1A0 */
void *EnbGhostMotionProfileA_InitMode10(void *factory_raw) {
    return enb_init_ghost_mode_subobject(factory_raw, gEnbData_Table_450);
}

/* 0x0024A1F0 */
void *EnbGhostMotionProfileA_InitMode07(void *factory_raw) {
    return enb_init_ghost_mode_subobject(factory_raw, gEnbData_Table_453);
}

/* 0x0024A240 */
void *EnbGhostMotionProfileA_InitMode09(void *factory_raw) {
    return enb_init_ghost_mode_subobject(factory_raw, gEnbData_Table_451);
}

/* 0x0024A290 */
void *EnbGhostMotionProfileA_InitMode08(void *factory_raw) {
    return enb_init_ghost_mode_subobject(factory_raw, gEnbData_Table_452);
}

/* 0x0024A2E0 */
void *EnbGhostMotionProfileA_InitMode06(void *factory_raw) {
    return enb_init_ghost_mode_subobject(factory_raw, gEnbData_Table_454);
}

/* 0x0024A330 */
void *EnbGhostMotionProfileA_InitMode05(void *factory_raw) {
    return enb_init_ghost_mode_subobject(factory_raw, gEnbData_Table_544);
}

/* 0x0024A380 */
void *EnbGhostMotionProfileA_InitMode04(void *factory_raw) {
    return enb_init_ghost_mode_subobject(factory_raw, gEnbData_Table_545);
}

/* 0x0024A3D0 */
void *EnbGhostMotionProfileA_InitMode03(void *factory_raw) {
    void *sub = enb_init_ghost_mode_subobject(factory_raw, gEnbData_Table_546);

    if (sub != NULL) {
        EnbGhostSteerState_ResetTimers(sub);
    }
    return sub;
}

/* 0x0024A440 */
void *EnbGhostMotionProfileA_InitMode02(void *factory_raw) {
    return enb_init_ghost_mode_subobject(factory_raw, gEnbData_Table_547);
}

/* 0x0024A490 */
void *EnbGhostMotionProfileA_InitMode01(void *factory_raw) {
    return enb_init_ghost_mode_subobject(factory_raw, gEnbData_Table_548);
}

/* 0x0024A4E0 */
void *EnbGhostMotionProfileA_InitMode00(void *factory_raw) {
    return enb_init_ghost_mode_subobject(factory_raw, gEnbData_Table_549);
}

/* 0x0024A530 */
void *EnbGhostMotionProfileB_InitMode10(void *factory_raw) {
    return enb_init_ghost_mode_subobject(factory_raw, gEnbData_Table_450);
}

/* 0x0024A580 */
void *EnbGhostMotionProfileB_InitMode07(void *factory_raw) {
    return enb_init_ghost_mode_subobject(factory_raw, gEnbData_Table_453);
}

/* 0x0024A5D0 */
void *EnbGhostMotionProfileB_InitMode09(void *factory_raw) {
    return enb_init_ghost_mode_subobject(factory_raw, gEnbData_Table_451);
}

/* 0x0024A620 */
void *EnbGhostMotionProfileB_InitMode08(void *factory_raw) {
    return enb_init_ghost_mode_subobject(factory_raw, gEnbData_Table_452);
}

/* 0x0024A670 */
void *EnbGhostMotionProfileB_InitMode06(void *factory_raw) {
    return enb_init_ghost_mode_subobject(factory_raw, gEnbData_Table_454);
}

/* 0x0024A6C0 */
void *EnbGhostMotionProfileB_InitMode05(void *factory_raw) {
    return enb_init_ghost_mode_subobject(factory_raw, gEnbData_Table_455);
}

/* 0x0024A710 */
void *EnbGhostMotionProfileB_InitMode04(void *factory_raw) {
    return enb_init_ghost_mode_subobject(factory_raw, gEnbData_Table_456);
}

/* 0x0024A760 */
void *EnbGhostMotionProfileB_InitMode03(void *factory_raw) {
    return enb_init_ghost_mode_subobject(factory_raw, gEnbData_Table_457);
}

/* 0x0024A7B0 */
void *EnbGhostMotionProfileB_InitMode02(void *factory_raw) {
    return enb_init_ghost_mode_subobject(factory_raw, gEnbData_Table_458);
}

/* 0x0024A800 */
void *EnbGhostMotionProfileB_InitMode01(void *factory_raw) {
    return enb_init_ghost_mode_subobject(factory_raw, gEnbData_Table_459);
}

/* 0x0024A850 */
void *EnbGhostMotionProfileB_InitMode00(void *factory_raw) {
    return enb_init_ghost_mode_subobject(factory_raw, gEnbData_Table_460);
}

/* 0x0024A8A0 */
void *EnbGhostMotionProfile_Create(void *factory_raw, s32 mode_id) {
    static const u32 *const ptmf_inits[11] = {
        kEnbRoData_Table_1152, kEnbRoData_Table_1153, kEnbRoData_Table_1154,
        kEnbRoData_Table_1155, kEnbRoData_Table_1156, kEnbRoData_Table_1157,
        kEnbRoData_Table_1158, kEnbRoData_Table_1159, kEnbRoData_Table_1160,
        kEnbRoData_Table_1161, kEnbRoData_Table_1162
    };
    static u8 *const ptmf_slots[11] = {
        gEnbBss_Buffer_714, gEnbBss_Buffer_715, gEnbBss_Buffer_716,
        gEnbBss_Buffer_717, gEnbBss_Buffer_718, gEnbBss_Buffer_719,
        gEnbBss_Buffer_720, gEnbBss_Buffer_721, gEnbBss_Buffer_722,
        gEnbBss_Buffer_723, gEnbBss_Buffer_724
    };
    void *ptmf_ptr;
    s32 i;

    if (gEnbBss_Buffer_725 == 0U) {
        for (i = 0; i < 11; i++) {
            const u32 *src = ptmf_inits[i];
            u32 *dst = (u32 *)(void *)ptmf_slots[i];
            dst[0] = src[0];
            dst[1] = src[1];
            dst[2] = src[2];
        }
        gEnbBss_Buffer_725 = 1U;
    }

    ptmf_ptr = (mode_id >= 0 && mode_id < 11)
        ? (void *)ptmf_slots[mode_id]
        : (void *)(gEnbBss_Buffer_714 + (s32)(mode_id * 12));
    return (void *)(sptr)CRT____ptmf_scall(factory_raw, ptmf_ptr);
}

/* 0x0024AAD0 */
void EnbGhostTransitionCtrl_StartAltSlot(void *ctrl_raw) {
    EnbGhostTransitionCtrlLayout *ctrl = ctrl_raw;

    (void)ctrl->alt_slot_34;
    EnbSceneSwitch_ClearSlots(ctrl_raw);
}

/* 0x0024AAF0 */
void EnbGhostTransitionCtrl_Noop(void *ctrl_raw) {
    (void)ctrl_raw;
}

/* 0x0024AB00 */
s32 EnbGhostTransitionCtrl_CancelCmd(void *ctrl_raw) {
    return EnbGhostCamSub_SendCmd(ctrl_raw, 0);
}

/* 0x0024AB10 */
void EnbGhostTransitionCtrl_StartMainSlot(void *ctrl_raw) {
    EnbGhostTransitionCtrlLayout *ctrl = ctrl_raw;

    (void)ctrl->main_slot_38;
    EnbSceneSwitch_ClearSlots(ctrl_raw);
}

/* 0x0024AB30 */
void EnbGhostTransitionStateA_Reset(void *ctrl_raw) {
    EnbGhostTransitionCtrlLayout *ctrl = ctrl_raw;

    ctrl->state_1b0 = 0;
}

/* 0x0024AB40 */
s32 EnbGhostTransitionStateA_FinishAndCancel(void *ctrl_raw) {
    EnbGhostTransitionCtrlLayout *ctrl = ctrl_raw;

    ctrl->state_1b0 = 3;
    return EnbGhostCamSub_SendCmd(ctrl_raw, 0);
}

/* 0x0024AB50 */
void EnbGhostTransitionStateA_SetActive(void *ctrl_raw) {
    EnbGhostTransitionCtrlLayout *ctrl = ctrl_raw;

    ctrl->state_1b0 = 2;
}

/* 0x0024AB60 */
s32 EnbGhostTransitionStateA_ConfirmCmd(void *ctrl_raw) {
    return EnbGhostCamSub_SendCmd(ctrl_raw, 1);
}

/* 0x0024AB70 */
void EnbGhostTransitionStateA_SetPending(void *ctrl_raw) {
    EnbGhostTransitionCtrlLayout *ctrl = ctrl_raw;

    ctrl->state_1b0 = 1;
}

/* 0x0024AB80 */
void EnbGhostTransitionStateB_Reset(void *ctrl_raw) {
    EnbGhostTransitionCtrlLayout *ctrl = ctrl_raw;

    ctrl->state_1b0 = 0;
}

/* 0x0024AB90 */
s32 EnbGhostTransitionStateB_FinishAndCancel(void *ctrl_raw) {
    EnbGhostTransitionCtrlLayout *ctrl = ctrl_raw;

    ctrl->state_1b0 = 3;
    return EnbGhostCamSub_SendCmd(ctrl_raw, 0);
}

/* 0x0024ABA0 */
void EnbGhostTransitionStateB_SetActive(void *ctrl_raw) {
    EnbGhostTransitionCtrlLayout *ctrl = ctrl_raw;

    ctrl->state_1b0 = 2;
}

/* 0x0024ABB0 */
s32 EnbGhostTransitionStateB_ConfirmCmd(void *ctrl_raw) {
    return EnbGhostCamSub_SendCmd(ctrl_raw, 1);
}

/* 0x0024ABC0 */
void EnbGhostTransitionStateB_SetPending(void *ctrl_raw) {
    EnbGhostTransitionCtrlLayout *ctrl = ctrl_raw;

    ctrl->state_1b0 = 1;
}
