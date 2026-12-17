/* PS2 DualShock 2 pad polling, mode/actuator configuration, and button repeat handling. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif
#include "player/pad_input.h"

static s32 EnbPad_StepConfigPhase(s32 port, s32 slot, EnbPadSlot *pad) {
    switch (pad->config_phase) {
        case ENB_PAD_PHASE_DETECT: {
            s32 mode_id;
            s32 sub_id;

            pad->active_mode_id = ENB_PAD_MODE_UNREADY;
            if (pad->pad_state == 0) {
                return 0;
            }
            mode_id = (s32)scePadInfoMode(port, slot, 1, 0);
            if (mode_id == 0) {
                return 0;
            }
            sub_id = (s32)scePadInfoMode(port, slot, 2, 0);
            if (sub_id > 0) {
                mode_id = sub_id;
            }
            pad->caps_flags = 0U;
            pad->act_align_done = 0U;
            if (mode_id == 7) {
                pad->config_phase = ENB_PAD_PHASE_READY_ANALOG;
            } else if (mode_id == 4) {
                pad->config_phase = ENB_PAD_PHASE_READY_DIGITAL;
            }
            return 0;
        }

        case ENB_PAD_PHASE_READY_DIGITAL:
        case ENB_PAD_PHASE_READY_ANALOG: {
            u8 start_phase = pad->config_phase;

            if (start_phase == ENB_PAD_PHASE_READY_DIGITAL) {
                (void)scePadInfoMode(port, slot, 4, -1);
                pad->caps_flags |= ENB_PAD_CAP_MAIN_MODE;
            }
            pad->act_count = (s32)scePadInfoAct(port, slot, -1, 0);
            if (pad->act_count != 0) {
                pad->caps_flags |= ENB_PAD_CAP_ACTUATORS;
            }
            if ((s32)scePadInfoPressMode(port, slot) == 1) {
                pad->caps_flags |= ENB_PAD_CAP_PRESS_MODE;
            }
            if ((pad->caps_flags & ENB_PAD_CAP_MAIN_MODE) != 0U &&
                (pad->requested_mode == ENB_PAD_REQ_MAIN_MODE || pad->requested_mode == ENB_PAD_REQ_PRESS_MODE)) {
                pad->config_phase = ENB_PAD_PHASE_PRESS_LOCK_WAIT;
                return 0;
            }
            if (pad->requested_mode == 0U) {
                pad->config_phase = ENB_PAD_PHASE_MAIN_LOCK_WAIT;
                return 0;
            }
            pad->config_phase = (start_phase == ENB_PAD_PHASE_READY_DIGITAL)
                ? ENB_PAD_PHASE_QUERY_ANALOG
                : ENB_PAD_PHASE_QUERY_CAPS;
            return 0;
        }

        case ENB_PAD_PHASE_MAIN_LOCK_WAIT:
            if ((s32)scePadSetMainMode(port, slot, 0, (s32)pad->main_mode_lock) == 1) {
                pad->config_phase = ENB_PAD_PHASE_MAIN_LOCK_POLL;
            }
            return 0;

        case ENB_PAD_PHASE_MAIN_LOCK_POLL:
            if (pad->req_state == 1) {
                pad->config_phase = ENB_PAD_PHASE_MAIN_LOCK_WAIT;
            }
            if (pad->req_state == 0 && (pad->pad_state == 6 || pad->pad_state == 2)) {
                pad->act_align_done = 0U;
                pad->config_phase = ENB_PAD_PHASE_QUERY_ANALOG;
            }
            return 0;

        case ENB_PAD_PHASE_PRESS_LOCK_WAIT:
            if ((s32)scePadSetMainMode(port, slot, 1, (s32)pad->main_mode_lock) == 1) {
                pad->config_phase = ENB_PAD_PHASE_PRESS_LOCK_POLL;
            }
            return 0;

        case ENB_PAD_PHASE_PRESS_LOCK_POLL:
            if (pad->req_state == 1) {
                pad->config_phase = ENB_PAD_PHASE_PRESS_LOCK_WAIT;
            }
            if (pad->req_state == 0 && (pad->pad_state == 6 || pad->pad_state == 2)) {
                pad->act_align_done = 0U;
                if ((s32)scePadInfoPressMode(port, slot) == 1) {
                    pad->caps_flags |= ENB_PAD_CAP_PRESS_MODE;
                }
                pad->config_phase = ENB_PAD_PHASE_QUERY_CAPS;
            }
            return 0;

        case ENB_PAD_PHASE_EXIT_PRESS_RETRY:
            if ((s32)scePadEnterPressMode(port, slot) == 1) {
                pad->config_phase = ENB_PAD_PHASE_EXIT_PRESS_POLL;
            }
            return 0;

        case ENB_PAD_PHASE_EXIT_PRESS_POLL:
            if (pad->req_state == 1) {
                pad->config_phase = ENB_PAD_PHASE_EXIT_PRESS_RETRY;
            }
            if (pad->req_state == 0 && (pad->pad_state == 6 || pad->pad_state == 2)) {
                pad->config_phase = ENB_PAD_PHASE_IDLE;
            }
            return 0;

        case ENB_PAD_PHASE_MAIN_RESET_WAIT:
            if ((s32)scePadExitPressMode(port, slot) == 1) {
                pad->config_phase = ENB_PAD_PHASE_MAIN_RESET_POLL;
            }
            return 0;

        case ENB_PAD_PHASE_MAIN_RESET_POLL:
            if (pad->req_state == 1) {
                pad->config_phase = ENB_PAD_PHASE_MAIN_RESET_WAIT;
            }
            if (pad->req_state == 0 && (pad->pad_state == 6 || pad->pad_state == 2)) {
                pad->config_phase = ENB_PAD_PHASE_QUERY_CAPS;
            }
            return 0;

        case ENB_PAD_PHASE_ACT_ALIGN_START: {
            u8 align_buf[6];
            s32 i;

            for (i = 0; i < 6; i++) {
                align_buf[i] = 0xFFU;
                pad->act_direct[i] = 0U;
            }
            for (i = 0; i < pad->act_count; i++) {
                align_buf[i] = (u8)i;
            }
            if ((s32)scePadSetActAlign(port, slot, align_buf) == 1) {
                pad->config_phase = ENB_PAD_PHASE_ACT_ALIGN_POLL;
            }
            return 0;
        }

        case ENB_PAD_PHASE_ACT_ALIGN_POLL:
            if (pad->req_state == 1) {
                pad->config_phase = ENB_PAD_PHASE_ACT_ALIGN_START;
            }
            if (pad->req_state == 0) {
                pad->act_align_done = 1U;
                pad->config_phase = pad->saved_config_phase;
            }
            return 0;

        case ENB_PAD_PHASE_QUERY_ANALOG:
            if (pad->requested_mode == ENB_PAD_REQ_PRESS_MODE) {
                pad->requested_mode = 0U;
            }
            if (pad->requested_mode == 0U) {
                pad->active_mode_id = ENB_PAD_MODE_UNREADY;
                pad->config_phase = ENB_PAD_PHASE_MAIN_RESET_WAIT;
                return 0;
            }
            pad->active_mode_id = 2U;
            if (pad->act_align_done == 0U && (pad->caps_flags & ENB_PAD_CAP_ACTUATORS) != 0U) {
                pad->saved_config_phase = pad->config_phase;
                pad->config_phase = ENB_PAD_PHASE_ACT_ALIGN_START;
                return 0;
            }
            return 1;

        case ENB_PAD_PHASE_QUERY_CAPS:
            if (pad->requested_mode == ENB_PAD_REQ_MAIN_MODE) {
                pad->requested_mode = ENB_PAD_REQ_NONE;
            }
            if (pad->requested_mode == 0U) {
                pad->active_mode_id = ENB_PAD_MODE_UNREADY;
                pad->config_phase = ENB_PAD_PHASE_DETECT;
                return 0;
            }
            if (pad->requested_mode == ENB_PAD_REQ_PRESS_MODE && (pad->caps_flags & ENB_PAD_CAP_PRESS_MODE) != 0U) {
                pad->active_mode_id = ENB_PAD_MODE_UNREADY;
                pad->config_phase = ENB_PAD_PHASE_EXIT_PRESS_RETRY;
                return 0;
            }
            pad->active_mode_id = 1U;
            if (pad->act_align_done == 0U && (pad->caps_flags & ENB_PAD_CAP_ACTUATORS) != 0U) {
                pad->saved_config_phase = pad->config_phase;
                pad->config_phase = ENB_PAD_PHASE_ACT_ALIGN_START;
                return 0;
            }
            return 1;

        case ENB_PAD_PHASE_IDLE:
            if (pad->requested_mode == 0U) {
                pad->requested_mode = ENB_PAD_REQ_NONE;
            }
            if (pad->requested_mode == ENB_PAD_REQ_MAIN_MODE || pad->requested_mode == ENB_PAD_REQ_PRESS_MODE) {
                pad->active_mode_id = ENB_PAD_MODE_UNREADY;
                pad->config_phase = ENB_PAD_PHASE_DETECT;
                return 0;
            }
            pad->active_mode_id = 0U;
            if (pad->act_align_done == 0U && (pad->caps_flags & ENB_PAD_CAP_ACTUATORS) != 0U) {
                pad->saved_config_phase = pad->config_phase;
                pad->config_phase = ENB_PAD_PHASE_ACT_ALIGN_START;
                return 0;
            }
            return 1;

        default:
            return 1;
    }
}

static s32 EnbPad_PollRawRead(s32 port, s32 slot, EnbPadSlot *pad) {
    u8 raw[36];
    u8 prev_id_nibble = pad->id_nibble;
    u8 cur_id_nibble;
    s32 i;

    if ((s32)scePadRead(port, slot, raw) == 0) {
        return 0;
    }
    if (raw[0] != 0U) {
        return 0;
    }
    cur_id_nibble = (u8)(raw[1] >> 4);
    pad->id_nibble = cur_id_nibble;
    if (prev_id_nibble != 0U && cur_id_nibble != prev_id_nibble) {
        return -1;
    }
    pad->data.valid_status = raw[0];
    pad->data.id_byte = raw[1];
    pad->data.right_x = raw[4];
    pad->data.right_y = raw[5];
    pad->data.left_x = raw[6];
    pad->data.left_y = raw[7];
    for (i = 0; i < 12; i++) {
        pad->data.pressure[i] = raw[8 + i];
        pad->data.ext_bytes[i] = raw[20 + i];
    }
    pad->data.buttons = (u16)(~((u16)raw[2] | ((u16)raw[3] << 8)));
    pad->data.pressed_edges = (u16)((u16)raw[32] | ((u16)raw[33] << 8));
    pad->data.repeat_edges = (u16)((u16)raw[34] | ((u16)raw[35] << 8));
    return 1;
}

u8 EnbPad_GetSlotModeState(s32 port, s32 slot) {
    return gEnbPad_Slots[port][slot].active_mode_id;
}

s32 EnbPad_RequestPressMode(s32 port, s32 slot) {
    EnbPadSlot *pad = &gEnbPad_Slots[port][slot];

    if ((pad->caps_flags & ENB_PAD_CAP_PRESS_MODE) != 0U || pad->active_mode_id != 1U) {
        pad->requested_mode = ENB_PAD_REQ_PRESS_MODE;
        return 1;
    }
    return 0;
}

void EnbPad_RequestMainMode(s32 port, s32 slot, u8 lock_mode) {
    EnbPadSlot *pad = &gEnbPad_Slots[port][slot];

    if ((pad->caps_flags & ENB_PAD_CAP_MAIN_MODE) != 0U) {
        pad->requested_mode = ENB_PAD_REQ_MAIN_MODE;
        pad->main_mode_lock = lock_mode;
    }
}

void EnbPad_SetActuatorMotor(s32 port, s32 slot, u8 strength) {
    EnbPadSlot *pad = &gEnbPad_Slots[port][slot];

    if (pad->act_locked != 0U) {
        return;
    }
    pad->act_direct[0] = (strength > 0U) ? 1U : 0U;
    pad->act_direct[1] = strength;
}

void EnbPad_ConfigureRepeat(s32 port, s32 slot, u16 mask, u8 initial_delay, u8 repeat_interval) {
    EnbPadSlot *pad = &gEnbPad_Slots[port][slot];
    s32 i;

    pad->repeat_mask |= mask;
    for (i = 0; i < ENB_PAD_BUTTON_COUNT; i++) {
        if ((mask & (u16)(1U << i)) != 0U) {
            pad->repeat[i].initial_delay = initial_delay;
            pad->repeat[i].repeat_interval = repeat_interval;
            pad->repeat[i].countdown = 0U;
            pad->repeat[i].state = ENB_PAD_REPEAT_NONE;
        }
    }
}

EnbPadData *EnbPad_GetSlotData(s32 port, s32 slot) {
    return &gEnbPad_Slots[port][slot].data;
}

void EnbPad_UpdateRepeatState(EnbPadSlot *pad) {
    s32 i;

    pad->data.repeat_edges = 0U;
    for (i = 0; i < ENB_PAD_BUTTON_COUNT; i++) {
        u16 bit = (u16)(1U << i);

        if ((pad->repeat_mask & bit) == 0U) {
            continue;
        }
        if ((pad->data.buttons & bit) == 0U) {
            pad->repeat[i].state = ENB_PAD_REPEAT_NONE;
            continue;
        }
        if ((pad->data.pressed_edges & bit) != 0U) {
            pad->data.repeat_edges |= bit;
            pad->repeat[i].state = ENB_PAD_REPEAT_EDGE;
            pad->repeat[i].countdown = pad->repeat[i].initial_delay;
        } else {
            pad->repeat[i].countdown = (u8)(pad->repeat[i].countdown - 1U);
            if (pad->repeat[i].countdown == 0U) {
                pad->data.repeat_edges |= bit;
                pad->repeat[i].state = ENB_PAD_REPEAT_HELD;
                pad->repeat[i].countdown = pad->repeat[i].repeat_interval;
            }
        }
    }
}

void EnbPad_UpdateAll(void) {
    s32 port;
    s32 slot;

    for (port = 0; port < ENB_PAD_PORT_MAX; port++) {
        for (slot = 0; slot < ENB_PAD_SLOT_MAX; slot++) {
            EnbPadSlot *pad;
            s32 ready;

            if ((gEnbPad_PortSlotMask[port] & (1U << slot)) == 0U) {
                continue;
            }
            pad = &gEnbPad_Slots[port][slot];
            pad->pad_state = (s32)scePadGetState(port, slot);
            if (pad->pad_state == 0) {
                pad->config_phase = ENB_PAD_PHASE_DETECT;
            }
            pad->req_state = (s32)scePadGetReqState(port, slot);

            ready = EnbPad_StepConfigPhase(port, slot, pad);
            if (ready != 0) {
                u16 prev_buttons = pad->data.buttons;
                s32 poll_res = EnbPad_PollRawRead(port, slot, pad);

                if (poll_res != 0) {
                    if (poll_res == -1) {
                        pad->config_phase = ENB_PAD_PHASE_DETECT;
                    }
                    pad->data.pressed_edges = (u16)(pad->data.buttons & (u16)(~prev_buttons));
                    EnbPad_UpdateRepeatState(pad);
                }
            }
            if ((pad->caps_flags & ENB_PAD_CAP_ACTUATORS) != 0U && pad->pad_state == 6) {
                SCE__scePadSetActDirect(port, slot, pad->act_direct);
            }
        }
    }
}

s32 EnbPad_OpenPort(s32 port, s32 slot) {
    gEnbPad_PortSlotMask[port] |= (u8)(1U << slot);
    return (s32)SCE__scePadPortOpen(port, slot, gEnbPad_Slots[port][slot].dma_align_buf);
}

s32 EnbPad_InitAll(void) {
    s32 port;
    s32 slot;

    for (port = 0; port < ENB_PAD_PORT_MAX; port++) {
        gEnbPad_PortSlotMask[port] = 0U;
        for (slot = 0; slot < ENB_PAD_SLOT_MAX; slot++) {
            EnbPadSlot *pad = &gEnbPad_Slots[port][slot];

            pad->data.pressed_edges = 0U;
            pad->data.repeat_edges = 0U;
            pad->repeat_mask = 0U;
            pad->config_phase = ENB_PAD_PHASE_DETECT;
            pad->id_nibble = 0U;
            pad->active_mode_id = ENB_PAD_MODE_UNREADY;
            pad->requested_mode = ENB_PAD_REQ_NONE;
            pad->main_mode_lock = 0U;
            pad->act_locked = 0U;
        }
    }
    return (s32)scePadInit(0);
}
