/* Echo Night - Beyond IOP Channel 3 ADPCM streaming driver and .HD track parser. */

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
#include "game_protos.h"
#include "core/iop_rpc.h"
#include "audio/sound_synth.h"
#include "audio/sound_stream.h"
#include "audio/stream_iop.h"

static u32 enb_hd_read_u32(const void *base_raw, u32 byte_off) {
    const u8 *p = base_raw;
    p += byte_off;
    return ((u32)p[0]) | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24);
}

static u16 enb_hd_read_u16(const void *base_raw, u32 byte_off) {
    const u8 *p = base_raw;
    p += byte_off;
    return (u16)(((u16)p[0]) | ((u16)p[1] << 8));
}

static u8 enb_hd_read_u8(const void *base_raw, u32 byte_off) {
    const u8 *p = base_raw;
    return p[byte_off];
}

s32 EnbStreamIop_ParseTrackHeader(void *hd_base, void *bd_base, s32 bank_idx, EnbStreamTrackInfo *out_info) {
    const u8 *hd = hd_base;
    u8 *bd = bd_base;
    const u8 *prog_base = hd + enb_hd_read_u32(hd, 0x24U);
    const u8 *sset_base = hd + enb_hd_read_u32(hd, 0x28U);
    const u8 *smpl_base = hd + enb_hd_read_u32(hd, 0x2CU);
    const u8 *vagi_base = hd + enb_hd_read_u32(hd, 0x30U);
    u32 prog_entry_off = enb_hd_read_u32(prog_base, 0x10U + ((u32)bank_idx << 2));
    const u8 *prog;
    u32 split_off;
    const u8 *split_ptr;
    u16 sset_idx;
    u32 sset_entry_off;
    const u8 *sset;
    u16 smpl_idx;
    s32 smpl_max;
    u32 smpl_entry_off;
    u16 vagi_idx;
    s32 vagi_max;
    u32 vagi_entry_off;
    const u8 *vagi;
    const u8 *adpcm;

    if (prog_entry_off == 0xFFFFFFFFU) {
        return 0;
    }

    prog = prog_base + prog_entry_off;
    if (enb_hd_read_u8(prog, 4U) != 1U) {
        return 0;
    }

    split_off = enb_hd_read_u32(prog, 0U);
    split_ptr = prog + split_off;
    do {
        split_ptr += 0x14;
        sset_idx = enb_hd_read_u16(split_ptr, 0U);
    } while (bank_idx < (s32)sset_idx);

    sset_entry_off = enb_hd_read_u32(sset_base, 0x10U + ((u32)sset_idx << 2));
    sset = sset_base + sset_entry_off;
    if (enb_hd_read_u8(sset, 3U) != 1U) {
        return 0;
    }

    smpl_idx = enb_hd_read_u16(sset, 4U);
    smpl_max = (s32)enb_hd_read_u32(smpl_base, 0x0CU);
    if (smpl_max < (s32)smpl_idx) {
        return 0;
    }

    smpl_entry_off = enb_hd_read_u32(smpl_base, 0x10U + ((u32)smpl_idx << 2));
    vagi_idx = enb_hd_read_u16(smpl_base + smpl_entry_off, 0U);
    vagi_max = (s32)enb_hd_read_u32(vagi_base, 0x0CU);
    if (vagi_max < (s32)vagi_idx) {
        return 0;
    }

    vagi_entry_off = enb_hd_read_u32(vagi_base, 0x10U + ((u32)vagi_idx << 2));
    vagi = vagi_base + vagi_entry_off;

    out_info->sample_rate = (u32)enb_hd_read_u16(vagi, 4U);
    out_info->sample_ptr = bd + enb_hd_read_u32(vagi, 0U);
    out_info->vol_right = ENB_AUDIO_VOL_MAX;
    out_info->vol_left = ENB_AUDIO_VOL_MAX;
    out_info->sample_size = 0U;

    adpcm = out_info->sample_ptr;
    for (;;) {
        if (adpcm[-0x0F] == 7U && (adpcm[-0x1F] & 1U) != 0U && out_info->sample_size > 0U) {
            return 1;
        }
        out_info->sample_size += 0x10U;
        adpcm += 0x10;
    }
}

s32 EnbStreamIop_IsPlaying(void) {
    u32 status;

    if (gEnbStreamIop_State.state == 0U) {
        return 0;
    }
    status = (u32)EnbIopRpc_CallEmpty(3, 1, 0x02070000U) & 0xFFU;
    if (status == 0U || status == 8U) {
        return 0;
    }
    return 1;
}

s32 EnbStreamIop_SetVolume(s32 left_vol, s32 right_vol) {
    gEnbStreamIop_State.vol_left = (s16)left_vol;
    gEnbStreamIop_State.vol_right = (s16)right_vol;
    return EnbIopRpc_CallWords(
        3,
        1,
        0x02080000U,
        gEnbStreamIop_State.vol_left,
        gEnbStreamIop_State.vol_right);
}

s32 EnbStreamIop_Stop(void) {
    if (gEnbStreamIop_State.state == 0U) {
        return 0;
    }

    EnbIopRpc_CallEmpty(3, 1, 0x02060000U);
    if (gEnbStreamIop_State.dma_id != 0) {
        while (sceSifDmaStat(gEnbStreamIop_State.dma_id) >= 0) {
        }
        gEnbStreamIop_State.dma_id = 0;
    }

    if (gEnbStreamIop_State.iop_buf != NULL) {
        EnbIopRpc_FreeIopHeap(gEnbStreamIop_State.iop_buf);
        gEnbStreamIop_State.iop_buf = NULL;
    }

    gEnbStreamIop_State.state = 0U;
    gEnbStreamIop_State.started_flag = 0U;
    return 1;
}

s32 EnbStreamIop_Start(void *sample_ptr, u32 sample_size, u32 sample_rate, s32 left_vol, s32 right_vol, s32 loop_flag) {
    s32 iop_ret;

    if (sample_ptr == NULL || sample_size == 0U) {
        return 0;
    }

    if (gEnbStreamIop_State.state == 1U ||
        gEnbStreamIop_State.state == 2U ||
        gEnbStreamIop_State.state == 3U) {
        EnbStreamIop_Stop();
    }

    EnbIopRpc_CallWords(3, 1, 0x020A0000U, loop_flag & 0xFF);
    gEnbStreamIop_State.loop_flag = (u8)loop_flag;

    if (gEnbStreamIop_State.iop_buf == NULL) {
        gEnbStreamIop_State.iop_buf = EnbIopRpc_AllocIopHeap(gEnbStreamIop_State.buf_size + 0x40);
    }

    gEnbStreamIop_State.ee_sample_ptr = sample_ptr;
    gEnbStreamIop_State.sample_rate = sample_rate;
    gEnbStreamIop_State.sample_size = sample_size;

    iop_ret = EnbIopRpc_CallWords(
        3,
        1,
        0x02000000U,
        gEnbStreamIop_State.iop_buf,
        sample_size,
        sample_rate,
        gEnbStreamIop_State.buf_size >> 1);
    if (iop_ret != 1) {
        EnbIopRpc_CallEmpty(3, 1, 0x02060000U);
        return 0;
    }

    gEnbStreamIop_State.vol_left = (s16)left_vol;
    gEnbStreamIop_State.vol_right = (s16)right_vol;
    EnbIopRpc_CallWords(
        3,
        1,
        0x02080000U,
        gEnbStreamIop_State.vol_left,
        gEnbStreamIop_State.vol_right);

    gEnbStreamIop_State.state = 1U;
    gEnbStreamIop_State.started_flag = 0U;
    return 1;
}

void EnbStreamIop_Update(void) {
    EnbStreamIop_StepState();
}

s32 EnbStreamIop_InitDriver(void) {
    EnbIopRpc_RegisterHandler(3, EnbStreamIop_RpcServerCallback);
    if (EnbIopRpc_CallEmpty(3, 1, 0x00010000U) == 0) {
        return 0;
    }

    EnbIopRpc_StartServerThread();
    CRT__memset(&gEnbStreamIop_State, 0, sizeof(gEnbStreamIop_State));
    gEnbStreamIop_State.buf_size = 0x4000;
    return 1;
}

void EnbStreamIop_StepState(void) {
    if (gEnbStreamIop_State.state == 1U) {
        if (EnbIopRpc_CallEmpty(3, 1, 0x02070000U) == 3) {
            EnbIopRpc_CallEmpty(3, 1, 0x02010000U);
            gEnbStreamIop_State.started_flag = 1U;
            gEnbStreamIop_State.state = 2U;
        }
    } else if (gEnbStreamIop_State.state == 2U) {
        if (EnbIopRpc_CallEmpty(3, 1, 0x02070000U) == 8) {
            EnbStreamIop_Stop();
        }
    }

    if (gEnbStreamIop_State.dma_id != 0 && sceSifDmaStat(gEnbStreamIop_State.dma_id) < 0) {
        if (gEnbStreamIop_State.state != 0U) {
            EnbIopRpc_CallEmpty(3, 1, 0x02050000U);
        }
        gEnbStreamIop_State.dma_id = 0;
    }
}

s32 EnbStreamIop_UploadChunk(u32 src_offset, u32 byte_count) {
    u32 i;

    if (gEnbStreamIop_State.dma_id != 0) {
        return 0;
    }

    for (i = 0U; i < byte_count; i++) {
        gEnbStreamIop_DmaStagingBuf[i] = gEnbStreamIop_State.ee_sample_ptr[src_offset + i];
    }

    gEnbStreamIop_DmaTransfer.src = (uptr)gEnbStreamIop_DmaStagingBuf;
    gEnbStreamIop_DmaTransfer.dest = (uptr)gEnbStreamIop_State.iop_buf;
    gEnbStreamIop_DmaTransfer.size = (s32)byte_count;
    gEnbStreamIop_DmaTransfer.attr = 0;
    FlushCache(0);

    gEnbStreamIop_State.dma_id = (s32)sceSifSetDma(&gEnbStreamIop_DmaTransfer, 1);
    return (gEnbStreamIop_State.dma_id != 0) ? 1 : 0;
}

void *EnbStreamIop_RpcServerCallback(u32 subcmd, const void *data, s32 size, s32 *out_reply_size) {
    (void)size;
    if ((subcmd & 0x0FFF0000U) == 0x02040000U) {
        const u32 *words = data;
        gEnbStreamIop_RpcReplyWord = EnbStreamIop_UploadChunk(words[0], words[1]);
    }
    *out_reply_size = 4;
    return &gEnbStreamIop_RpcReplyWord;
}

void EnbAudio_CalcStereoPanDefault(s32 *out_left, s32 *out_right, s32 volume, s32 pan) {
    if (out_left == NULL || out_right == NULL) {
        return;
    }
    EnbAudio_CalcStereoPanVolumes(out_left, out_right, volume, pan, 0x7FF);
}

s32 EnbAudio_EnqueueVolumeEvent(s32 voice_idx, s32 value) {
    return EnbAudio_EnqueuePitchOrPanEvent(0, voice_idx, value);
}
