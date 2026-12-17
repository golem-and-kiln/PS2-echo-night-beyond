/* Monitor camera input, axis jitter smoother, and visor/battery camera controller. */

#include <string.h>

#include "camera/world_cam_ctrl.h"
#include "globals.h"
#include "game_protos.h"
#include "types/render.h"

#define ENB_CAM_FRAME_SEC        (1.0f / 60.0f)
#define ENB_CAM_RAND_SCALE       (1.0f / 32768.0f)
#define ENB_CAM_MSG_POWER_UPDATE 0x520BU
#define ENB_CAM_FLAG_TRIGGERED   0x513
#define ENB_CAM_FLAG_SLOT_CMD    0x514

typedef void (*EnbMonitorCamModeFn)(void *cam_input_raw, void *cam_slot, s32 is_idle, s32 any_btn);

static f32 enb_cam_clamp_f32(f32 val, f32 lo, f32 hi) {
    if (val < lo) {
        return lo;
    }
    if (val > hi) {
        return hi;
    }
    return val;
}

static const EnbCamEnvBatteryCfg *enb_cam_get_battery_cfg(void) {
    const EnbCamEnvRootOverlay *root = (const EnbCamEnvRootOverlay *)gEnbScene_DefaultEnvRootPtr;
    return root->env_view->battery_cfg;
}

static const EnbCamEnvInputCfg *enb_cam_get_input_cfg(void) {
    const EnbCamEnvRootOverlay *root = (const EnbCamEnvRootOverlay *)gEnbScene_DefaultEnvRootPtr;
    return root->env_view->input_cfg;
}

static void enb_cam_update_visor_tint(EnbWorldCamCtrlState *cam) {
    const EnbCamEnvBatteryCfg *cfg;

    switch (cam->power_mode) {
    case 0:
        cam->visor_tint_alpha = 0.0f;
        break;
    case 1:
        cfg = enb_cam_get_battery_cfg();
        cam->visor_tint_alpha = ((f32)cfg->mode1_tint_pct * 0.01f) * cam->drain_blend;
        break;
    case 2:
        cfg = enb_cam_get_battery_cfg();
        cam->visor_tint_alpha = ((f32)cfg->mode2_tint_pct * 0.01f) * cam->drain_blend;
        break;
    default:
        break;
    }
}

static void enb_cam_clear_triggered_flag(EnbCamInputState *cam) {
    if (cam->state == 2U) {
        EnbGhostActor_OnSpawnOrUpdateFlag(&gEnbScene_TaskVm, ENB_CAM_FLAG_TRIGGERED, 0);
    }
}

static f32 enb_cam_next_rand_unit(void) {
    s32 sample;

    gEnbBss_Buffer_910 = (gEnbBss_Buffer_910 * 0x41C64E6D) + 0x3039;
    sample = (gEnbBss_Buffer_910 >> 16) & 0x7FFF;
    return (f32)sample * ENB_CAM_RAND_SCALE;
}

/* 0x0026D890 */
void EnbMonitorCam_HandleModeThree(void *cam_input_raw, void *cam_slot, s32 is_idle, s32 any_btn) {
    EnbCamInputState *cam = (EnbCamInputState *)cam_input_raw;

    (void)is_idle;
    (void)any_btn;
    if (cam_slot == cam->cam_slot) {
        return;
    }

    if (cam_slot != NULL) {
        enb_cam_clear_triggered_flag(cam);
        cam->state = 1U;
        cam->timer = 0.0f;
        cam->cam_slot = cam_slot;
    } else {
        enb_cam_clear_triggered_flag(cam);
        cam->state = 0U;
        cam->timer = 0.0f;
        cam->cam_slot = NULL;
    }
}

/* 0x0026D940 */
void EnbMonitorCam_HandleModeTwo(void *cam_input_raw, void *cam_slot, s32 is_idle, s32 any_btn) {
    EnbCamInputState *cam = (EnbCamInputState *)cam_input_raw;
    const EnbCamEnvInputCfg *cfg = enb_cam_get_input_cfg();
    f32 hold_sec = ENB_CAM_FRAME_SEC * (f32)cfg->hold_frames_2;
    s32 should_reset = 0;

    if (cam->timer >= hold_sec) {
        if ((cam_slot != cam->cam_slot) || (is_idle == 0)) {
            should_reset = 1;
        }
    }

    if ((any_btn != 0) || (should_reset != 0)) {
        if (cam_slot == cam->cam_slot) {
            enb_cam_clear_triggered_flag(cam);
            cam->state = 3U;
            cam->timer = 0.0f;
        } else if (cam_slot != NULL) {
            enb_cam_clear_triggered_flag(cam);
            cam->state = 1U;
            cam->timer = 0.0f;
            cam->cam_slot = cam_slot;
        } else {
            enb_cam_clear_triggered_flag(cam);
            cam->state = 0U;
            cam->timer = 0.0f;
            cam->cam_slot = NULL;
        }
        EnbGhostActor_OnSpawnOrUpdateFlag(&gEnbScene_TaskVm, ENB_CAM_FLAG_TRIGGERED, 0);
    }
}

/* 0x0026DAC0 */
void EnbMonitorCam_HandleModeOne(void *cam_input_raw, void *cam_slot, s32 is_idle, s32 any_btn) {
    EnbCamInputState *cam = (EnbCamInputState *)cam_input_raw;

    (void)any_btn;
    if ((is_idle != 0) && (cam_slot == cam->cam_slot)) {
        const EnbCamEnvInputCfg *cfg = enb_cam_get_input_cfg();
        f32 hold_sec = ENB_CAM_FRAME_SEC * (f32)cfg->hold_frames_1;

        if (cam->timer > hold_sec) {
            EnbCamSlotTriggerObj *slot_obj = (EnbCamSlotTriggerObj *)cam_slot;
            s32 res = slot_obj->vptr->on_trigger(cam_slot, (s32)(s8)cam->mode);

            EnbGhostActor_OnSpawnOrUpdateFlag(&gEnbScene_TaskVm, ENB_CAM_FLAG_SLOT_CMD, res);
            if (res != 0) {
                enb_cam_clear_triggered_flag(cam);
                cam->state = 2U;
                cam->timer = 0.0f;
            }
        }
    } else if (cam_slot != NULL) {
        enb_cam_clear_triggered_flag(cam);
        cam->state = 1U;
        cam->timer = 0.0f;
        cam->cam_slot = cam_slot;
    } else {
        enb_cam_clear_triggered_flag(cam);
        cam->state = 0U;
        cam->timer = 0.0f;
        cam->cam_slot = NULL;
    }
}

/* 0x0026DC20 */
void EnbMonitorCam_HandleModeZero(void *cam_input_raw, void *cam_slot, s32 is_idle, s32 any_btn) {
    EnbCamInputState *cam = (EnbCamInputState *)cam_input_raw;

    (void)any_btn;
    if ((cam_slot != NULL) && (is_idle != 0)) {
        enb_cam_clear_triggered_flag(cam);
        cam->state = 1U;
        cam->timer = 0.0f;
        cam->cam_slot = cam_slot;
    }
}

/* 0x0026DCA0 */
void EnbMonitorCamInput_Reset(void *cam_input) {
    EnbCamInputState *cam = (EnbCamInputState *)cam_input;

    enb_cam_clear_triggered_flag(cam);
    cam->state = 3U;
    cam->timer = 0.0f;
}

/* 0x0026DD10 */
void EnbMonitorCamInput_Clear(void *cam_input) {
    EnbCamInputState *cam = (EnbCamInputState *)cam_input;

    cam->state = 0U;
    cam->timer = 0.0f;
    cam->cam_slot = NULL;
}

/* 0x0026DD20 */
void EnbMonitorCam_StepControl(void *ctrl, void *cam_slot, s32 is_idle, s32 any_btn, f32 dt) {
    static const EnbMonitorCamModeFn mode_handlers[4] = {
        EnbMonitorCam_HandleModeZero,
        EnbMonitorCam_HandleModeOne,
        EnbMonitorCam_HandleModeTwo,
        EnbMonitorCam_HandleModeThree,
    };
    EnbCamInputState *cam = (EnbCamInputState *)ctrl;
    u8 prev_state = cam->state;

    if (gEnbBss_Buffer_915 == 0U) {
        memcpy(gEnbBss_Buffer_911, kEnbRoData_Table_1403, 12U);
        memcpy(gEnbBss_Buffer_912, kEnbRoData_Table_1404, 12U);
        memcpy(gEnbBss_Buffer_913, kEnbRoData_Table_1405, 12U);
        memcpy(gEnbBss_Buffer_914, kEnbRoData_Table_1406, 12U);
        gEnbBss_Buffer_915 = 1U;
    }

    mode_handlers[prev_state](cam, cam_slot, is_idle, any_btn);
    if (cam->state == prev_state) {
        cam->timer += dt;
    }
}

/* 0x0026DE50 */
void *EnbMonitorCamInput_Init(void *input, u8 mode) {
    EnbCamInputState *cam = (EnbCamInputState *)input;

    cam->mode = mode;
    cam->state = 0U;
    cam->timer = 0.0f;
    cam->cam_slot = NULL;
    return cam;
}

/* 0x0026DE70 */
void EnbCamAxisSmoother_Init(void *axis_raw) {
    EnbCamSmootherState *axis = (EnbCamSmootherState *)axis_raw;

    axis->flags = (u8)((axis->flags & 0xFCU) | 0x02U);
    axis->cur_val = 0.0f;
    axis->target_val = 0.0f;
    axis->timer = 0.0f;
    axis->cfg = (const EnbCamSmootherCfg *)kEnbRoData_Table_1400;
}

/* 0x0026DEC0 */
void EnbCamAxisSmoother_Step(void *axis_raw, f32 dt) {
    EnbCamSmootherState *axis = (EnbCamSmootherState *)axis_raw;

    if ((axis->flags & 0x01U) != 0U) {
        axis->timer -= dt;
        if (axis->timer <= 0.0f) {
            const EnbCamSmootherCfg *cfg = axis->cfg;

            if ((axis->flags & 0x02U) != 0U) {
                axis->target_val = (axis->target_val < 0.0f) ? 1.0f : -1.0f;
                axis->target_val *= cfg->min_amp + ((cfg->max_amp - cfg->min_amp) * enb_cam_next_rand_unit());
                axis->timer = cfg->min_active_time + ((cfg->max_active_time - cfg->min_active_time) * enb_cam_next_rand_unit());
            } else {
                axis->target_val = 0.0f;
                axis->timer = cfg->min_idle_time + ((cfg->max_idle_time - cfg->min_idle_time) * enb_cam_next_rand_unit());
            }
        }
    }

    axis->cur_val += (axis->target_val - axis->cur_val) * 0.1f;
}

/* 0x0026E0C0 */
void EnbCamAxisSmoother_Arm(void *axis_raw) {
    EnbCamSmootherState *axis = (EnbCamSmootherState *)axis_raw;

    axis->flags = (u8)(axis->flags | 0x01U);
    axis->timer = 0.0f;
    axis->target_val = 0.0f;
}

/* 0x0026E2F0 */
void EnbWorldCamCtrl_Step(void *cam_ctrl) {
    EnbWorldCamCtrlState *cam = (EnbWorldCamCtrlState *)cam_ctrl;
    const EnbCamEnvBatteryCfg *cfg = enb_cam_get_battery_cfg();

    cam->energy = enb_cam_clamp_f32(cam->energy + cfg->step_energy_delta, 0.0f, 100.0f);
    cam->charge_delay_timer = 0.0f;
    cam->mode_blend_timer = 0.0f;
    cam->is_depleted_notified = 0U;

    EnbWorldCamCtrl_BroadcastModeChange(cam, 1);
    EnbPlayerSubsysGroup_Broadcast(cam->subsys_group, ENB_CAM_MSG_POWER_UPDATE, 3U, (void *)(sptr)cam->charge_tier);
}

/* 0x0026E390 */
void EnbWorldCamCtrl_BroadcastModeChange(void *cam_ctrl, s32 broadcast_flag) {
    EnbWorldCamCtrlState *cam = (EnbWorldCamCtrlState *)cam_ctrl;
    const EnbCamEnvBatteryCfg *cfg = enb_cam_get_battery_cfg();
    s32 prev_tier = cam->charge_tier;
    f32 blend_table[5];

    if (cam->energy <= 0.0f) {
        cam->charge_tier = 0;
        cam->charge_delay_timer = cfg->tier_blend_vals[3];
    } else if (cam->energy <= cfg->tier1_max) {
        cam->charge_tier = 1;
    } else if (cam->energy <= cfg->tier2_max) {
        cam->charge_tier = 2;
    } else if (cam->energy < cfg->tier3_max) {
        cam->charge_tier = 3;
    } else {
        cam->charge_tier = 4;
    }

    blend_table[0] = 0.0f;
    blend_table[1] = cfg->tier_blend_vals[0];
    blend_table[2] = cfg->tier_blend_vals[1];
    blend_table[3] = 1.0f;
    blend_table[4] = 1.0f;

    if ((broadcast_flag != 0) && (prev_tier != cam->charge_tier)) {
        f32 dur = cfg->tier_blend_vals[2];
        cam->mode_blend_timer = dur;
        if (dur != 0.0f) {
            cam->mode_blend_vel = (blend_table[cam->charge_tier] - blend_table[prev_tier]) / dur;
        }
        EnbPlayerSubsysGroup_Broadcast(cam->subsys_group, ENB_CAM_MSG_POWER_UPDATE, 2U, (void *)(sptr)cam->charge_tier);
    } else {
        cam->drain_blend = blend_table[cam->charge_tier];
    }
}

/* 0x0026E510 */
void EnbWorldCamCtrl_Construct(void *graph_a) {
    EnbWorldCamCtrlState *cam = (EnbWorldCamCtrlState *)graph_a;

    cam->power_mode = 2;
    cam->charge_tier = 4;
    cam->drain_blend = 1.0f;
    cam->energy = 100.0f;
    cam->mode_blend_timer = 0.0f;
    cam->mode_blend_vel = 0.0f;
    cam->charge_delay_timer = 0.0f;
    cam->is_depleted_notified = 0U;
}

/* 0x0026E550 */
void EnbWorldCamCtrl_SetTarget(void *cam_ctrl, const EnbVec4f *target_pos, const EnbVec2f *pitch_yaw) {
    EnbWorldCamCtrlState *cam = (EnbWorldCamCtrlState *)cam_ctrl;

    EnbVisionFrustum_BuildFromPresetCorners((EnbSpanFrustumState *)cam->frustum_storage, target_pos, pitch_yaw, 1, 1);
}

/* 0x0026E560 */
void EnbWorldCamCtrl_ApplyMtx(void *cam_ctrl, const EnbMat44 *mtx) {
    EnbWorldCamCtrlState *cam = (EnbWorldCamCtrlState *)cam_ctrl;

    EnbVisionFrustum_BuildFromMatrix((EnbSpanFrustumState *)cam->frustum_storage, mtx, 1, 1);
}

/* 0x0026E570 */
void EnbWorldCamCtrl_Update(void *cam_ctrl, f32 dt) {
    EnbWorldCamCtrlState *cam = (EnbWorldCamCtrlState *)cam_ctrl;

    if (cam->mode_blend_timer > 0.0f) {
        const EnbCamEnvBatteryCfg *cfg = enb_cam_get_battery_cfg();
        f32 rem = cam->mode_blend_timer - dt;

        cam->mode_blend_timer = enb_cam_clamp_f32(rem, 0.0f, cfg->tier_blend_vals[2]);
        cam->drain_blend = enb_cam_clamp_f32(cam->drain_blend + (cam->mode_blend_vel * dt), 0.0f, 1.0f);
        enb_cam_update_visor_tint(cam);

        if ((cam->mode_blend_timer == 0.0f) && (cam->charge_tier == 0)) {
            cam->power_mode = 0;
        }
        return;
    }

    if (cam->charge_delay_timer > 0.0f) {
        f32 rem = cam->charge_delay_timer - dt;
        if (rem < 0.0f) {
            rem = 0.0f;
        }
        cam->charge_delay_timer = rem;
        if (rem == 0.0f) {
            cam->is_depleted_notified = 1U;
        }
        return;
    }

    if (cam->power_mode == 0) {
        const EnbCamEnvBatteryCfg *cfg = enb_cam_get_battery_cfg();
        if ((cam->energy < cfg->recharge_cap) && (cam->is_depleted_notified == 1U)) {
            cam->energy = enb_cam_clamp_f32(cam->energy + (dt * cfg->recharge_rate), 0.0f, cfg->recharge_cap);
        }
    } else if (cam->power_mode == 1) {
        const EnbCamEnvBatteryCfg *cfg = enb_cam_get_battery_cfg();
        cam->energy = enb_cam_clamp_f32(cam->energy - (dt * cfg->mode1_drain_rate), 0.0f, 100.0f);
    } else if (cam->power_mode == 2) {
        const EnbCamEnvBatteryCfg *cfg = enb_cam_get_battery_cfg();
        cam->energy = enb_cam_clamp_f32(cam->energy - (dt * cfg->mode2_drain_rate), 0.0f, 100.0f);
    }

    EnbWorldCamCtrl_BroadcastModeChange(cam, 1);

    {
        EnbDebugTextWriterStorage writer;
        const char *tier_names[5];
        s32 idx;

        EnbDebugTextWriter_Construct(&writer);
        for (idx = 0; idx < 5; idx++) {
            tier_names[idx] = (const char *)(uptr)kEnbRoData_Table_1408[idx];
        }

        EnbDebugTextWriter_DrawFormatted(
            &writer,
            (const char *)kEnbRoData_Table_2840,
            100.0f,
            270.0f,
            tier_names[cam->charge_tier],
            (f64)cam->energy
        );
        EnbDebugTextWriter_Destroy(&writer, -1);
    }
}

/* 0x0026E980 */
void EnbWorldCamCtrl_RestoreState(void *cam_ctrl, s32 state, f32 blend) {
    EnbWorldCamCtrlState *cam = (EnbWorldCamCtrlState *)cam_ctrl;

    cam->power_mode = 2;
    cam->charge_tier = 4;
    cam->drain_blend = 1.0f;
    cam->energy = 100.0f;
    cam->mode_blend_timer = 0.0f;
    cam->mode_blend_vel = 0.0f;
    cam->charge_delay_timer = 0.0f;
    cam->is_depleted_notified = 0U;

    cam->power_mode = (s32)enb_cam_clamp_f32((f32)state, 0.0f, 2.0f);
    cam->energy = enb_cam_clamp_f32(blend, 0.0f, 100.0f);
    enb_cam_update_visor_tint(cam);
    EnbWorldCamCtrl_BroadcastModeChange(cam, 1);
}

/* 0x0026EB40 */
s32 EnbWorldCamCtrl_ToggleMode(void *cam_ctrl) {
    EnbWorldCamCtrlState *cam = (EnbWorldCamCtrlState *)cam_ctrl;
    const u8 *mode_cycle = (const u8 *)kEnbRoData_Table_1407;
    u8 next_mode = mode_cycle[cam->power_mode];

    cam->power_mode = (s32)enb_cam_clamp_f32((f32)next_mode, 0.0f, 2.0f);
    enb_cam_update_visor_tint(cam);
    EnbPlayerSubsysGroup_Broadcast(cam->subsys_group, ENB_CAM_MSG_POWER_UPDATE, 1U, (void *)(sptr)cam->power_mode);
    return cam->power_mode;
}
