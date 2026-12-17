#ifndef ENB_CAMERA_WORLD_CAM_CTRL_H
#define ENB_CAMERA_WORLD_CAM_CTRL_H

#include "common.h"
#include "types/math.h"

/*
 * Monitor camera input state machine, camera axis jitter smoother, and
 * player visor/battery world camera controller (0x0026D890..0x0026E0C0, 0x0026E2F0..0x0026EB40).
 */

typedef struct EnbCamSlotTriggerVtable {
    u8 reserved_00[0x48];                       /* 0x00 */
    s32 (*on_trigger)(void *slot, s32 mode);    /* 0x48 */
} EnbCamSlotTriggerVtable;

typedef struct EnbCamSlotTriggerObj {
    const EnbCamSlotTriggerVtable *vptr;        /* 0x00 */
} EnbCamSlotTriggerObj;

typedef struct EnbCamInputState {
    u8 mode;                                    /* 0x00 */
    u8 state;                                   /* 0x01 */
    u8 reserved_02[0x02];                       /* 0x02 */
    f32 timer;                                  /* 0x04 */
    void *cam_slot;                             /* 0x08 */
} EnbCamInputState; /* sizeof == 0x0C */

typedef struct EnbCamSmootherCfg {
    f32 min_active_time;                        /* 0x00 */
    f32 max_active_time;                        /* 0x04 */
    f32 min_idle_time;                          /* 0x08 */
    f32 max_idle_time;                          /* 0x0C */
    f32 min_amp;                                /* 0x10 */
    f32 max_amp;                                /* 0x14 */
} EnbCamSmootherCfg; /* sizeof == 0x18 */

typedef struct EnbCamSmootherState {
    f32 cur_val;                                /* 0x00 */
    f32 target_val;                             /* 0x04 */
    f32 timer;                                  /* 0x08 */
    u8 flags;                                   /* 0x0C */
    u8 reserved_0d[0x03];                       /* 0x0D */
    const EnbCamSmootherCfg *cfg;               /* 0x10 */
} EnbCamSmootherState; /* sizeof == 0x14 */

typedef struct EnbCamEnvInputCfg {
    u8 reserved_00[0x2C];                       /* 0x00 */
    s32 hold_frames_1;                          /* 0x2C */
    s32 hold_frames_2;                          /* 0x30 */
} EnbCamEnvInputCfg;

typedef struct EnbCamEnvBatteryCfg {
    u8 reserved_00[0x20];                       /* 0x00 */
    u8 mode1_tint_pct;                          /* 0x20 */
    u8 mode2_tint_pct;                          /* 0x21 */
    u8 reserved_22[0xFA];                       /* 0x22 */
    f32 mode2_drain_rate;                       /* 0x11C */
    f32 mode1_drain_rate;                       /* 0x120 */
    f32 step_energy_delta;                      /* 0x124 */
    f32 recharge_rate;                          /* 0x128 */
    f32 recharge_cap;                           /* 0x12C */
    f32 tier1_max;                              /* 0x130 */
    f32 tier2_max;                              /* 0x134 */
    f32 tier3_max;                              /* 0x138 */
    f32 tier_blend_vals[4];                     /* 0x13C..0x148 */
} EnbCamEnvBatteryCfg;

typedef struct EnbCamEnvViewOverlay {
    u8 reserved_00[0x24];                       /* 0x00 */
    const EnbCamEnvBatteryCfg *battery_cfg;     /* 0x24 */
    u8 reserved_28[0x4C];                       /* 0x28 */
    const EnbCamEnvInputCfg *input_cfg;         /* 0x74 */
} EnbCamEnvViewOverlay;

typedef struct EnbCamEnvRootOverlay {
    u32 header_word;                            /* 0x00 */
    const EnbCamEnvViewOverlay *env_view;       /* 0x04 */
} EnbCamEnvRootOverlay;

typedef struct EnbWorldCamCtrlState {
    u8 reserved_00[0x04];                       /* 0x00 */
    s32 power_mode;                             /* 0x04 */
    s32 charge_tier;                            /* 0x08 */
    f32 energy;                                 /* 0x0C */
    f32 drain_blend;                            /* 0x10 */
    u8 is_depleted_notified;                    /* 0x14 */
    u8 reserved_15[0x03];                       /* 0x15 */
    f32 mode_blend_timer;                       /* 0x18 */
    f32 mode_blend_vel;                         /* 0x1C */
    f32 charge_delay_timer;                     /* 0x20 */
    u8 reserved_24[0x0C];                       /* 0x24 */
    u8 frustum_storage[0x17C];                  /* 0x30 */
    f32 visor_tint_alpha;                       /* 0x1AC */
    u8 reserved_1b0[0x50];                      /* 0x1B0 */
    u8 subsys_group[0x10];                      /* 0x200 */
} EnbWorldCamCtrlState; /* sizeof >= 0x210 */

void EnbMonitorCam_HandleModeThree(void *cam_input_raw, void *cam_slot, s32 is_idle, s32 any_btn);
void EnbMonitorCam_HandleModeTwo(void *cam_input_raw, void *cam_slot, s32 is_idle, s32 any_btn);
void EnbMonitorCam_HandleModeOne(void *cam_input_raw, void *cam_slot, s32 is_idle, s32 any_btn);
void EnbMonitorCam_HandleModeZero(void *cam_input_raw, void *cam_slot, s32 is_idle, s32 any_btn);
void EnbMonitorCamInput_Reset(void *cam_input);
void EnbMonitorCamInput_Clear(void *cam_input);
void EnbMonitorCam_StepControl(void *ctrl, void *cam_slot, s32 is_idle, s32 any_btn, f32 dt);
void *EnbMonitorCamInput_Init(void *input, u8 mode);
void EnbCamAxisSmoother_Init(void *axis_raw);
void EnbCamAxisSmoother_Step(void *axis_raw, f32 dt);
void EnbCamAxisSmoother_Arm(void *axis_raw);
void EnbWorldCamCtrl_Step(void *cam_ctrl);
void EnbWorldCamCtrl_BroadcastModeChange(void *cam_ctrl, s32 broadcast_flag);
void EnbWorldCamCtrl_Construct(void *graph_a);
void EnbWorldCamCtrl_SetTarget(void *cam_ctrl, const EnbVec4f *target_pos, const EnbVec2f *pitch_yaw);
void EnbWorldCamCtrl_ApplyMtx(void *cam_ctrl, const EnbMat44 *mtx);
void EnbWorldCamCtrl_Update(void *cam_ctrl, f32 dt);
void EnbWorldCamCtrl_RestoreState(void *cam_ctrl, s32 state, f32 blend);
s32 EnbWorldCamCtrl_ToggleMode(void *cam_ctrl);

#endif
