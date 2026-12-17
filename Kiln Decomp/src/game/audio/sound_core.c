/* PS2 IOP sound driver RPC wrappers and SPU2 stream reset/control helpers. */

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
#include "core/iop_rpc.h"
#include "audio/sound_core.h"

s32 EnbAudio_SetCoreMasterVolume(s32 core, u16 left_vol, u16 right_vol) {
    return EnbIopRpc_CallWords(
        ENB_IOP_CHAN_SYS,
        1,
        ENB_IOP_CMD_CORE_VOL,
        (u32)core,
        (u32)left_vol,
        (u32)right_vol,
        0U,
        0U);
}

s32 EnbAudio_ResetSoundDriver(void) {
    return EnbIopRpc_CallEmpty(ENB_IOP_CHAN_SOUND, 1, ENB_IOP_CMD_SND_RESET);
}

s32 EnbAudio_SetStreamControl(s32 mode) {
    return EnbIopRpc_CallWord(ENB_IOP_CHAN_SOUND, 1, ENB_IOP_CMD_SND_CTRL, (u32)mode);
}

s32 EnbAudio_StopStream(s32 channel) {
    return EnbIopRpc_CallWord(ENB_IOP_CHAN_SOUND, 1, ENB_IOP_CMD_SND_STOP, (u32)channel);
}

s32 EnbAudio_SetStreamPanVolume(s32 channel, u16 left_vol, u16 right_vol) {
    return EnbIopRpc_CallWords(
        ENB_IOP_CHAN_SOUND,
        1,
        ENB_IOP_CMD_SND_PAN_VOL,
        (u32)channel,
        (u32)left_vol,
        (u32)right_vol,
        0U,
        0U);
}

s32 EnbAudio_QueryStreamPosition(s32 channel, s32 param) {
    return EnbIopRpc_CallWords(
        ENB_IOP_CHAN_SOUND,
        1,
        ENB_IOP_CMD_SND_QUERY_POS,
        (u32)channel,
        (u32)param,
        0U,
        0U,
        0U);
}

s32 EnbAudio_StartStream(s32 channel, s32 iop_addr, s32 size) {
    return (EnbIopRpc_CallWords(
                ENB_IOP_CHAN_SOUND,
                1,
                ENB_IOP_CMD_SND_START,
                (u32)channel,
                (u32)iop_addr,
                (u32)size,
                0U,
                0U) != 0)
        ? 1
        : 0;
}

void EnbAudio_FlushAndResetDriver(void) {
    if (gEnbAudio_ResetPendingFlag != 0U) {
        EnbIopRpc_CallEmpty(ENB_IOP_CHAN_SOUND, 1, ENB_IOP_CMD_STOP_SOUND);
        gEnbAudio_ResetPendingFlag = 0U;
    }
    EnbIopRpc_CallWord(ENB_IOP_CHAN_SOUND, 1, ENB_IOP_CMD_SND_CTRL, 0U);
    EnbIopRpc_CallWord(ENB_IOP_CHAN_SOUND, 1, ENB_IOP_CMD_SND_CTRL, 1U);
    FlushCache(0);
}
