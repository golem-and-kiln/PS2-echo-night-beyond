/* Pad input repeat/rumble tracking and pad replay reader/recorder stream controllers. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#include "sdk/ee_sdk.h"
#pragma clang diagnostic pop

#include "game_protos.h"
#include "player/pad_replay_ctrl.h"

static void enb_ensure_pad_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbPadReplay_ArenaGuard);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void enb_free_in_pad_arena(void *ptr) {
    enb_ensure_pad_arena();
    EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 3U, ptr);
}

static void *enb_alloc_in_pad_arena(u32 size, const char *tag) {
    enb_ensure_pad_arena();
    return EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, size, tag);
}

static void enb_reset_pad_replay_fields(EnbPadReplayState *state) {
    state->repeat_buttons = 0U;
    state->pressed_buttons = 0U;
    state->cur_buttons = 0U;
    state->right_x = 0.0f;
    state->right_y = 0.0f;
    state->left_x = 0.0f;
    state->left_y = 0.0f;
    CRT__memset(state->repeat_timers, 0, 0x20);
    state->pad_device = NULL;
    state->replay_reader = NULL;
    state->replay_stream = NULL;
    state->rumble_enable = 0U;
    state->rumble_power = 0.0f;
}

static void enb_release_pad_replay_streams(EnbPadReplayState *state) {
    EnbPadReplayOwnedObj *reader = state->replay_reader;
    EnbPadReplayOwnedObj *stream = state->replay_stream;

    if (reader != NULL) {
        EnbPadIniReplay_Reset(reader);
        reader = state->replay_reader;
        if (reader != NULL) {
            reader->vtable->destroy(reader, 1);
        }
    }
    if (stream != NULL) {
        EnbPadDebugLog_FlushStream(stream);
        stream = state->replay_stream;
        if (stream != NULL) {
            stream->vtable->destroy(stream, 1);
        }
    }
}

static s32 enb_pad_replay_configure(
    void *state_raw,
    const void *pad_dev_raw,
    const char *read_path,
    const char *write_path) {
    EnbPadReplayState *state = state_raw;
    void *reader;
    void *stream;
    s32 result = 0;

    enb_release_pad_replay_streams(state);
    enb_reset_pad_replay_fields(state);
    memcpy(&state->pad_device, &pad_dev_raw, sizeof(state->pad_device));

    if (read_path != NULL && read_path[0] != '\0') {
        reader = enb_alloc_in_pad_arena(0x124CU, kEnbStr_PadReplayReader);
        if (reader != NULL) {
            reader = EnbPadIniReplay_Construct(reader);
        }
        state->replay_reader = reader;
        result = EnbPadIniReplay_OpenFile(state->replay_reader, read_path);
    }

    if (write_path != NULL && write_path[0] != '\0') {
        stream = enb_alloc_in_pad_arena(0x41CU, kEnbStr_PadReplayRecorder);
        if (stream != NULL) {
            stream = EnbPadToggleItem_Construct(stream);
        }
        state->replay_stream = stream;
        result = EnbPadDebugLog_OpenStream(state->replay_stream, write_path);
    }
    return result;
}

void *EnbPadReplayRecorder_Destroy(void *self_raw, s16 delete_flag) {
    EnbPadReplayRecorderHost *rec = self_raw;

    if (rec != NULL) {
        rec->vtable = kEnbPadToggleItem_Vtable;
        rec->sub_14.vtable = &kEnbDebugToggleItem_Vtable;
        rec->sub_14.vtable->slot_10(&rec->sub_14);
        rec->vtable = &kEnbDebugMenuItem_Vtable;
        if (delete_flag > 0) {
            enb_free_in_pad_arena(rec);
        }
    }
    return rec;
}

void *EnbPadReplayReader_Destroy(void *self_raw, s16 delete_flag) {
    EnbPadReplayReaderHost *reader = self_raw;
    void *stream_raw;

    if (reader != NULL) {
        reader->vtable = kEnbPadIniReplay_Vtable;
        stream_raw = &reader->stream_18;
        reader->stream_18.vtable = kEnbPadIniStream_Vtable;
        EnbByteQueueStorage_Reset(stream_raw);
        EnbMemStreamBuf_Reset(&reader->stream_18.mem_buf);
        reader->stream_18.mem_buf.vtable = &kEnbDebugToggleItem_Vtable;
        reader->stream_18.mem_buf.vtable->slot_10(&reader->stream_18.mem_buf);
        reader->stream_18.vtable = kEnbIniParser_StreamVtable;
        EnbByteQueueStorage_Reset(stream_raw);
        reader->vtable = &kEnbDebugMenuItem_Vtable;
        if (delete_flag > 0) {
            enb_free_in_pad_arena(reader);
        }
    }
    return reader;
}

void EnbPadSpriteCtrl_InitDefaults(EnbPadSpriteCtrl *pad_ctrl) {
    pad_ctrl->active_a = 1U;
    pad_ctrl->active_b = 1U;
    pad_ctrl->tail_pad[0] = 1U;
}

void EnbPadSpriteCtrl_SetFlags(EnbPadSpriteCtrl *pad_ctrl, const u8 *flags) {
    pad_ctrl->active_a = flags[0];
    pad_ctrl->active_b = flags[1];
}

void EnbPadSpriteCtrl_EnableRumble(EnbPadSpriteCtrl *pad_ctrl) {
    pad_ctrl->tail_pad[0] = 1U;
}

void EnbPadSpriteCtrl_DisableRumble(EnbPadSpriteCtrl *pad_ctrl) {
    pad_ctrl->tail_pad[0] = 0U;
}

f32 EnbPadSpriteCtrl_Update(EnbPadSpriteCtrl *pad_ctrl, f32 dt) {
    void *state_raw = &pad_ctrl->sprite_cfg;
    EnbPadReplayState *state = state_raw;
    const EnbPadReplayPacket *pkt;
    const EnbPadReplayReaderHost *reader;
    u8 motor_power = 0U;

    EnbPadManager_UpdateAll(&pad_ctrl->base);

    if (state->rumble_power > 0.0f) {
        state->rumble_power -= dt;
        if (state->rumble_power <= 0.0f) {
            state->rumble_enable = 0U;
            state->rumble_power = 0.0f;
        }
    }

    if (pad_ctrl->tail_pad[0] != 0U && pad_ctrl->active_a != 0U) {
        motor_power = state->rumble_enable;
    }
    EnbPadDevice_SetActuatorMotor(state->pad_device, motor_power);

    if (state->replay_reader != NULL && EnbPadIniReplay_Poll(state->replay_reader) != 0) {
        reader = state->replay_reader;
        pkt = &reader->packet_10;
    } else {
        const EnbPadDevice *dev = state->pad_device;
        const void *pkt_raw = &dev->buttons;
        pkt = pkt_raw;
    }

    EnbPadInput_UpdateButtons(
        state,
        state,
        pkt->buttons,
        state->cur_buttons,
        state->repeat_timers,
        0x10);

    state->right_x = EnbPad_NormalizeAxis(pkt->right_x, 0x28U);
    state->right_y = EnbPad_NormalizeAxis(pkt->right_y, 0x28U);
    state->left_x = EnbPad_NormalizeAxis(pkt->left_x, 0x28U);
    state->left_y = EnbPad_NormalizeAxis(pkt->left_y, 0x28U);

    if (state->replay_stream != NULL) {
        EnbPadDebugLog_Update(state->replay_stream, pkt);
    }
    return state->left_y;
}

s32 EnbPadSpriteCtrl_BindBootConfig(EnbPadSpriteCtrl *pad_ctrl, const EnbBootConfig *cfg) {
    const void *cfg_raw = cfg->config_bytes;
    const EnbPadBootConfigLayout *layout = cfg_raw;
    EnbPadDevice *pad_dev;
    s32 result;

    EnbPadManager_InitDevices(&pad_ctrl->base, 0);
    pad_dev = EnbPadManager_GetDevice(&pad_ctrl->base, layout->pad_index);
    result = enb_pad_replay_configure(
        &pad_ctrl->sprite_cfg,
        pad_dev,
        layout->replay_read_path,
        layout->replay_write_path);
    pad_ctrl->active_a = 1U;
    pad_ctrl->active_b = 1U;
    return result;
}

const void *EnbPadReplay_GetTypeDesc(void *ctrl_raw) {
    (void)ctrl_raw;
    return kEnbPadReplay_TypeDesc;
}

void EnbPadSpriteCfg_Construct(EnbSpriteDrawConfig *cfg) {
    void *state_raw = cfg;
    EnbPadReplayState *state = state_raw;

    enb_reset_pad_replay_fields(state);
}

void EnbPadInput_UpdateButtons(
    void *unused_dst,
    void *state_raw,
    u32 cur_buttons,
    u32 prev_buttons,
    s16 *repeat_timers,
    s32 button_count) {
    EnbPadReplayState *out = state_raw;
    u32 edge_pressed = (prev_buttons ^ cur_buttons) & cur_buttons;
    u32 repeat_mask = edge_pressed;
    u32 bit = 1U;
    s32 i;

    (void)unused_dst;
    out->cur_buttons = cur_buttons;
    out->pressed_buttons = edge_pressed;

    for (i = 0; i < button_count; i++) {
        if ((cur_buttons & bit) != 0U) {
            s16 timer = (s16)(repeat_timers[i] - 1);
            if ((edge_pressed & bit) != 0U) {
                repeat_timers[i] = 0xF;
                repeat_mask |= bit;
            } else {
                repeat_timers[i] = timer;
                if (repeat_timers[i] < 0) {
                    repeat_timers[i] = 1;
                    repeat_mask |= bit;
                }
            }
        } else {
            repeat_timers[i] = 0;
        }
        bit <<= 1;
    }

    out->repeat_buttons = repeat_mask;
}

void EnbPadReplay_SetRumble(void *state_raw, u8 enable, f32 power) {
    EnbPadReplayState *state = state_raw;

    state->rumble_enable = enable;
    state->rumble_power = power;
}

void EnbPadSpriteCfg_Destroy(void *cfg) {
    EnbPadReplayState *state = cfg;

    enb_release_pad_replay_streams(state);
    enb_reset_pad_replay_fields(state);
}

s32 EnbPadSpriteCtrl_AttachSprite(
    EnbSpriteDrawConfig *dst,
    const EnbSpriteDrawConfig *src,
    s32 param_a,
    s32 param_b) {
    (void)param_a;
    (void)param_b;
    return enb_pad_replay_configure(dst, src, NULL, NULL);
}

void *EnbPadReplayFileStream_Destroy(void *self_raw, s16 delete_flag) {
    EnbPadReplayFileStreamHost *stream = self_raw;

    if (stream != NULL) {
        stream->vtable = kEnbPadIniStream_Vtable;
        EnbByteQueueStorage_Reset(self_raw);
        EnbMemStreamBuf_Reset(&stream->mem_buf);
        stream->mem_buf.vtable = &kEnbDebugToggleItem_Vtable;
        stream->mem_buf.vtable->slot_10(&stream->mem_buf);
        stream->vtable = kEnbIniParser_StreamVtable;
        EnbByteQueueStorage_Reset(self_raw);
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(stream);
        }
    }
    return stream;
}

s32 EnbPadReplayFileStream_ReadThunk(void *stream_raw, void *dst_buf, s32 len) {
    EnbPadReplayFileStreamHost *stream = stream_raw;

    return EnbMemStreamBuf_Read(&stream->mem_buf, dst_buf, len);
}

s32 EnbPadReplayFileStream_SeekThunk(void *stream_raw, s32 pos) {
    EnbPadReplayFileStreamHost *stream = stream_raw;

    return EnbMemStreamBuf_Seek(&stream->mem_buf, pos);
}

s32 EnbPadReplayFileStream_GetPos(const void *stream_raw) {
    const EnbPadReplayFileStreamHost *stream = stream_raw;

    return stream->mem_buf.pos_08;
}
