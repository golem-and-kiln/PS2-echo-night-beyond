#ifndef PLAYER_PAD_REPLAY_CTRL_H
#define PLAYER_PAD_REPLAY_CTRL_H

#include "common.h"
#include "types/all_types.h"

void *EnbPadReplayRecorder_Destroy(void *self_raw, s16 delete_flag);
void *EnbPadReplayReader_Destroy(void *self_raw, s16 delete_flag);
void EnbPadSpriteCtrl_InitDefaults(EnbPadSpriteCtrl *pad_ctrl);
void EnbPadSpriteCtrl_SetFlags(EnbPadSpriteCtrl *pad_ctrl, const u8 *flags);
void EnbPadSpriteCtrl_EnableRumble(EnbPadSpriteCtrl *pad_ctrl);
void EnbPadSpriteCtrl_DisableRumble(EnbPadSpriteCtrl *pad_ctrl);
f32 EnbPadSpriteCtrl_Update(EnbPadSpriteCtrl *pad_ctrl, f32 dt);
s32 EnbPadSpriteCtrl_BindBootConfig(EnbPadSpriteCtrl *pad_ctrl, const EnbBootConfig *cfg);
const void *EnbPadReplay_GetTypeDesc(void *ctrl_raw);
void EnbPadSpriteCfg_Construct(EnbSpriteDrawConfig *cfg);
void EnbPadInput_UpdateButtons(
    void *unused_dst,
    void *state_raw,
    u32 cur_buttons,
    u32 prev_buttons,
    s16 *repeat_timers,
    s32 button_count);
void EnbPadReplay_SetRumble(void *state_raw, u8 enable, f32 power);
void EnbPadSpriteCfg_Destroy(void *cfg);
s32 EnbPadSpriteCtrl_AttachSprite(
    EnbSpriteDrawConfig *dst,
    const EnbSpriteDrawConfig *src,
    s32 param_a,
    s32 param_b);
void *EnbPadReplayFileStream_Destroy(void *self_raw, s16 delete_flag);
s32 EnbPadReplayFileStream_ReadThunk(void *stream_raw, void *dst_buf, s32 len);
s32 EnbPadReplayFileStream_SeekThunk(void *stream_raw, s32 pos);
s32 EnbPadReplayFileStream_GetPos(const void *stream_raw);

#endif /* PLAYER_PAD_REPLAY_CTRL_H */
