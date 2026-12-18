/* Echo Night - Beyond SPU2/IOP stream slots, sound bank loading, and audio driver lifecycle. */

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
#include "audio/sound_stream.h"

static u32 *enb_stream_midi_queue_words(void) {
    return enb_ee_uncached_ptr(gEnbAudio_EeMidiQueuePtr);
}

static u8 *enb_stream_midi_queue_bytes_at(u32 byte_offset) {
    u8 *base = enb_ee_uncached_ptr(gEnbAudio_EeMidiQueuePtr);
    return enb_ee_uncached_ptr(base + 4U + byte_offset);
}

static uptr enb_stream_u32_to_uptr(u32 addr) {
    return (uptr)addr;
}

static s32 enb_stream_free_iop_addr(u32 iop_addr) {
    return (s32)Sce_InternalHelper_651((uptr)iop_addr);
}

static u32 enb_stream_align16(u32 size) {
    return (size + 0xFU) & ~0xFU;
}

void EnbAudio_StartStreamSlot(s32 slot_idx) {
    if (slot_idx < 0 || slot_idx >= 5) {
        return;
    }

    gEnbAudio_ActiveStreamParam = gEnbAudio_StreamSlots[slot_idx];
    EnbIopRpc_CallPayload(
        ENB_IOP_CHAN_AUDIO,
        1,
        0x18,
        4,
        0x00400700U,
        &gEnbAudio_ActiveStreamParam);
}

s32 EnbAudio_ClearStreamSlot(s32 slot_idx) {
    if (slot_idx < 0 || slot_idx >= 5) {
        return -1;
    }

    if (gEnbAudio_StreamSlots[slot_idx].flags != -1) {
        gEnbAudio_StreamSlots[slot_idx].flags = -1;
        FlushCache(0);
    }
    return 0;
}

s32 EnbAudio_AllocStreamSlot(s32 flags, s32 left_vol, s32 right_vol, s32 spu_lo, s32 size_lo, s32 loop_start, s32 pitch, s32 mode) {
    s32 slot_idx = 0;

    while (slot_idx < ENB_AUDIO_STREAM_MAX && gEnbAudio_StreamSlots[slot_idx].flags != -1) {
        slot_idx++;
    }
    if (slot_idx >= ENB_AUDIO_STREAM_MAX) {
        return -2;
    }

    {
        EnbAudioStreamParam *slot = &gEnbAudio_StreamSlots[slot_idx];
        slot->mode = mode;
        slot->flags = flags | 0x100;
        slot->left_vol = (s16)left_vol;
        slot->right_vol = (s16)right_vol;
        slot->spu_addr = (s16)spu_lo;
        slot->size = (s16)size_lo;
        slot->loop_start = (s16)loop_start;
        slot->pitch = (s16)pitch;
    }

    FlushCache(0);
    return slot_idx;
}

s32 EnbAudio_FlushMidiQueue(void) {
    u32 *queue_hdr;
    u32 byte_count;
    s32 dma_id;

    if (gEnbAudio_DriverInitialized == 0U) {
        return -1;
    }

    queue_hdr = enb_stream_midi_queue_words();
    byte_count = *queue_hdr + 4U;

    gEnbAudio_MidiDmaTransfer.src = (uptr)gEnbAudio_EeMidiQueuePtr;
    gEnbAudio_MidiDmaTransfer.dest = enb_stream_u32_to_uptr(gEnbAudio_IopMidiBufAddr);
    gEnbAudio_MidiDmaTransfer.size = (s32)enb_stream_align16(byte_count);
    gEnbAudio_MidiDmaTransfer.attr = 0;

    dma_id = (s32)sceSifSetDma(&gEnbAudio_MidiDmaTransfer, 1);
    if (dma_id == 0) {
        return -1;
    }

    while (sceSifDmaStat(dma_id) >= 0) {
    }

    *queue_hdr = 0U;
    EnbIopRpc_CallEmpty(ENB_IOP_CHAN_AUDIO, 1, 0x00010800U);
    return 0;
}

s32 EnbAudio_EnqueuePitchOrPanEvent(s32 mode, s32 voice_idx, s32 value) {
    u32 *queue_hdr;
    u32 write_off;
    EnbAudioVoiceSlot *slot;
    const EnbAudioBankSlot *bank;
    u8 *pkt;

    if (gEnbAudio_DriverInitialized == 0U) {
        return -1;
    }
    if (voice_idx < 0 || voice_idx >= ENB_AUDIO_VOICE_MAX) {
        return -1;
    }

    queue_hdr = enb_stream_midi_queue_words();
    write_off = *queue_hdr;
    if ((write_off + 0x0AU) >= 0x3FCU) {
        return -2;
    }

    slot = &gEnbAudio_VoiceSlots[voice_idx & 0x7F];
    if (slot->key_slot == -1) {
        return 0;
    }

    bank = &gEnbAudio_BankSlots[slot->bank];
    pkt = enb_stream_midi_queue_bytes_at(write_off);
    pkt[0] = 0xFFU;
    pkt[1] = (u8)bank->bank_id;
    pkt[2] = 0x07U;

    if (mode == 0) {
        pkt[3] = 0xFDU;
        pkt[4] = 0U;
        pkt[5] = slot->prog;
        pkt[6] = slot->note;
        pkt[7] = (u8)voice_idx;
        pkt[8] = (u8)value;
        pkt[9] = 0U;
    } else if (mode == 1) {
        s32 clamped = value;
        if (gEnbAudio_ReverbEnabled == 0U || bank->initialized == 0) {
            clamped = 0x3F;
        }
        pkt[3] = 0xFDU;
        pkt[4] = 1U;
        pkt[5] = slot->prog;
        pkt[6] = slot->note;
        pkt[7] = (u8)voice_idx;
        pkt[8] = (u8)clamped;
        pkt[9] = 0U;
    } else if (mode == 2) {
        s32 bend_msb = (value >> 7) + 0x40;
        pkt[3] = 0xFDU;
        pkt[4] = 2U;
        pkt[5] = slot->prog;
        pkt[6] = slot->note;
        pkt[7] = (u8)voice_idx;
        pkt[8] = (u8)(value & 0x7F);
        pkt[9] = (u8)(bend_msb & 0x7F);
    }

    *queue_hdr = write_off + 0x0AU;
    return 0;
}

s32 EnbAudio_FreeBankSlot(s32 bank_idx) {
    s32 i;
    EnbAudioBankSlot *bank;

    if (bank_idx < 0 || bank_idx >= ENB_AUDIO_BANK_MAX) {
        return -1;
    }

    for (i = 0; i < ENB_AUDIO_VOICE_MAX; i++) {
        if (gEnbAudio_VoiceSlots[i].bank == bank_idx) {
            gEnbAudio_VoiceSlots[i].bank = -1;
            gEnbAudio_VoiceSlots[i].prog = 0xFFU;
            gEnbAudio_VoiceSlots[i].note = 0xFFU;
            gEnbAudio_VoiceSlots[i].key_slot = -1;
        }
    }

    bank = &gEnbAudio_BankSlots[bank_idx];
    if (gEnbAudio_SpuRamAllocPtr == (bank->spu_bd_addr + bank->bd_size)) {
        gEnbAudio_SpuRamAllocPtr = bank->spu_bd_addr;
    }
    bank->spu_bd_addr = 0U;

    if (bank->iop_sq_addr != 0U) {
        if (enb_stream_free_iop_addr(bank->iop_sq_addr) == 0) {
            return -1;
        }
        bank->iop_sq_addr = 0U;
    }
    if (bank->iop_hd_addr != 0U) {
        if (enb_stream_free_iop_addr(bank->iop_hd_addr) == 0) {
            return -1;
        }
        bank->iop_hd_addr = 0U;
    }
    if (bank->iop_bd_addr != 0U) {
        if (enb_stream_free_iop_addr(bank->iop_bd_addr) == 0) {
            return -1;
        }
        bank->iop_bd_addr = 0U;
    }

    gEnbAudio_SpuRamAllocPtr = ENB_AUDIO_SPU_RAM_BASE;
    for (i = 0; i < ENB_AUDIO_BANK_MAX; i++) {
        if (gEnbAudio_BankSlots[i].spu_bd_addr >= gEnbAudio_SpuRamAllocPtr) {
            gEnbAudio_SpuRamAllocPtr = gEnbAudio_BankSlots[i].spu_bd_addr + gEnbAudio_BankSlots[i].bd_size;
        }
    }

    FlushCache(0);
    return 0;
}

s32 EnbAudio_LoadSoundBank(s32 bank_idx, void *hd_buf, u32 hd_size, void *bd_buf, s32 bd_size, s32 bd_flags) {
    s32 slot_idx = 0;
    s32 resolved_slot = 0;
    EnbAudioBankSlot *bank;
    u32 max_chunk = 0x00100000U;
    u32 iop_tmp_buf = 0U;
    u32 bd_rem;
    u8 *bd_cursor = bd_buf;
    u32 spu_cursor;
    u32 final_hd_addr;

    while (slot_idx < ENB_AUDIO_BANK_MAX && gEnbAudio_BankSlots[slot_idx].iop_hd_addr != 0U) {
        slot_idx++;
    }
    if (slot_idx >= ENB_AUDIO_BANK_MAX) {
        return -2;
    }
    resolved_slot = slot_idx;
    bank = &gEnbAudio_BankSlots[slot_idx];

    if (bank_idx == -1) {
        bank_idx = resolved_slot;
    }
    if (bank_idx < 0 || bank_idx > ENB_AUDIO_BANK_MAX) {
        return -1;
    }

    bank->bank_id = (s16)bank_idx;
    bank->bd_flags = (s8)bd_flags;
    bank->hd_size = enb_stream_align16(hd_size);

    bank->iop_hd_addr = (u32)(uptr)sceSifAllocIopHeap(bank->hd_size);
    bank->iop_bd_addr = (u32)(uptr)sceSifAllocIopHeap(bank->hd_size);
    if (bank->iop_hd_addr == 0U || bank->iop_bd_addr == 0U ||
        (bank->iop_hd_addr + bank->hd_size) >= 0x00200000U ||
        (bank->iop_bd_addr + bank->hd_size) >= 0x00200000U) {
        EnbAudio_FreeBankSlot(resolved_slot);
        return -1;
    }

    EnbAudio_StartBdDmaUpload(bank->iop_hd_addr, hd_buf, (s32)bank->hd_size);
    while (EnbAudio_StepBdDmaUpload() == 0) {
    }

    EnbIopRpc_CallWords(
        ENB_IOP_CHAN_AUDIO,
        1,
        0x00010700U,
        bank->iop_bd_addr,
        bank->iop_hd_addr,
        bank->hd_size);

    bd_rem = enb_stream_align16((u32)bd_size);
    bank->bd_size = bd_rem;
    if (bank->spu_bd_addr == 0U) {
        bank->spu_bd_addr = gEnbAudio_SpuRamAllocPtr;
    }
    if (bank->spu_bd_addr >= gEnbAudio_SpuRamAllocPtr) {
        gEnbAudio_SpuRamAllocPtr = bank->spu_bd_addr + bank->bd_size;
    }
    if ((s32)(ENB_AUDIO_SPU_RAM_LIMIT - bank->spu_bd_addr) < (s32)bank->bd_size) {
        EnbAudio_FreeBankSlot(resolved_slot);
        return -1;
    }

    do {
        max_chunk >>= 1;
        iop_tmp_buf = (u32)(uptr)sceSifAllocIopHeap(max_chunk);
    } while (iop_tmp_buf == 0U);

    spu_cursor = bank->spu_bd_addr;
    while ((s32)bd_rem > 0) {
        u32 chunk = (bd_rem > max_chunk) ? max_chunk : bd_rem;
        u32 padded_chunk = (chunk & 0x3FU) ? ((chunk >> 6) + 1U) << 6 : chunk;
        s32 dma_id;
        s32 xfer_ret;

        gEnbAudio_DmaTransfer.src = (uptr)bd_cursor;
        gEnbAudio_DmaTransfer.dest = enb_stream_u32_to_uptr(iop_tmp_buf);
        gEnbAudio_DmaTransfer.size = (s32)chunk;
        gEnbAudio_DmaTransfer.attr = 0;

        EnbIopRpc_CallWords(ENB_IOP_CHAN_AUDIO, 1, 0x800U, bank->port_idx, 1);
        dma_id = (s32)sceSifSetDma(&gEnbAudio_DmaTransfer, 1);
        if (dma_id == 0) {
            enb_stream_free_iop_addr(iop_tmp_buf);
            EnbAudio_FreeBankSlot(resolved_slot);
            return -1;
        }
        while (sceSifDmaStat(dma_id) >= 0) {
        }

        xfer_ret = EnbIopRpc_CallWords(
            ENB_IOP_CHAN_AUDIO,
            1,
            0x900U,
            bank->port_idx,
            0,
            iop_tmp_buf,
            spu_cursor);
        if (xfer_ret != (s32)padded_chunk) {
            enb_stream_free_iop_addr(iop_tmp_buf);
            EnbAudio_FreeBankSlot(resolved_slot);
            return -1;
        }

        bd_rem -= gEnbAudio_DmaTransfer.size;
        bd_cursor += gEnbAudio_DmaTransfer.size;
        spu_cursor += gEnbAudio_DmaTransfer.size;
    }

    EnbIopRpc_CallWords(ENB_IOP_CHAN_AUDIO, 1, 0x800U, bank->port_idx, 1);
    enb_stream_free_iop_addr(iop_tmp_buf);

    final_hd_addr = (bank->initialized != 0) ? bank->iop_hd_addr : bank->iop_bd_addr;
    if (EnbIopRpc_CallWords(
            ENB_IOP_CHAN_AUDIO,
            1,
            0x00010100U,
            bank->bank_id,
            bank->spu_bd_addr,
            final_hd_addr,
            bank->bd_flags) != 0) {
        EnbAudio_FreeBankSlot(resolved_slot);
        return -1;
    }

    FlushCache(0);
    return resolved_slot;
}

void EnbAudio_ResetAllBanksAndStreams(void) {
    s32 i;

    if (gEnbAudio_DriverInitialized != 0U) {
        EnbIopRpc_CallEmpty(ENB_IOP_CHAN_AUDIO, 1, 0x500U);
    }

    for (i = 0; i < ENB_AUDIO_BANK_MAX; i++) {
        EnbIopRpc_CallWords(ENB_IOP_CHAN_AUDIO, 1, 0x00011100U, i);
    }

    gEnbAudio_ReverbEnabled = 1U;
    EnbIopRpc_CallWord(ENB_IOP_CHAN_AUDIO, 1, 0xC00U, 1U);

    for (i = 0; i < ENB_AUDIO_BANK_MAX; i++) {
        EnbAudioBankSlot *bank = &gEnbAudio_BankSlots[i];
        bank->initialized = 1;
        if (bank->iop_hd_addr != 0U && bank->spu_bd_addr != 0U && bank->iop_bd_addr != 0U) {
            EnbIopRpc_CallWords(
                ENB_IOP_CHAN_AUDIO,
                1,
                0x00010100U,
                bank->bank_id,
                bank->spu_bd_addr,
                bank->iop_hd_addr,
                bank->bd_flags);
        }
    }

    for (i = 0; i < ENB_AUDIO_SEQ_MAX; i++) {
        EnbAudioSeqSlot *seq = &gEnbAudio_SeqSlots[i];
        if (seq->seq_iop_addr != 0U && seq->bank_idx != -1) {
            EnbAudioBankSlot *bank = &gEnbAudio_BankSlots[seq->bank_idx];
            EnbIopRpc_CallWords(
                ENB_IOP_CHAN_AUDIO,
                1,
                0x00020700U,
                seq->seq_size,
                bank->spu_bd_addr,
                bank->iop_hd_addr,
                bank->bd_flags,
                1);
        }
    }

    if (gEnbAudio_DriverInitialized != 0U) {
        EnbIopRpc_CallEmpty(ENB_IOP_CHAN_AUDIO, 1, 0x400U);
    }
}

void EnbAudio_EnableDriver(void) {
    if (gEnbAudio_DriverInitialized != 1U) {
        EnbIopRpc_CallEmpty(ENB_IOP_CHAN_AUDIO, 1, 0x400U);
    }
    gEnbAudio_DriverInitialized = 1U;
}

s32 EnbAudio_StepBdDmaUpload(void) {
    s32 dma_id;

    if (gEnbAudio_UploadState.active == 0) {
        return 1;
    }
    if (sceSifDmaStat(gEnbAudio_UploadState.dma_id) >= 0) {
        return 0;
    }

    EnbIopRpc_CallWords(
        ENB_IOP_CHAN_AUDIO,
        1,
        0xB00U,
        gEnbAudio_UploadState.iop_addr,
        gEnbAudio_UploadState.chunk_raw);

    gEnbAudio_UploadState.remaining_bytes -= gEnbAudio_UploadState.chunk_raw;
    if (gEnbAudio_UploadState.remaining_bytes <= 0) {
        gEnbAudio_UploadState.active = 0;
        return 1;
    }

    gEnbAudio_UploadState.iop_addr += 0x4000U;
    gEnbAudio_UploadState.ee_ptr += 0x4000;
    if (gEnbAudio_UploadState.remaining_bytes > 0x4000) {
        gEnbAudio_UploadState.chunk_aligned = 0x4000U;
        gEnbAudio_UploadState.chunk_raw = 0x4000;
    } else {
        gEnbAudio_UploadState.chunk_aligned = enb_stream_align16((u32)gEnbAudio_UploadState.remaining_bytes);
        gEnbAudio_UploadState.chunk_raw = gEnbAudio_UploadState.remaining_bytes;
    }

    gEnbAudio_DmaTransfer.src = (uptr)gEnbAudio_UploadState.ee_ptr;
    gEnbAudio_DmaTransfer.dest = enb_stream_u32_to_uptr(gEnbAudio_IopTransferBufAddr);
    gEnbAudio_DmaTransfer.size = (s32)gEnbAudio_UploadState.chunk_aligned;
    gEnbAudio_DmaTransfer.attr = 0;

    FlushCache(0);
    dma_id = (s32)sceSifSetDma(&gEnbAudio_DmaTransfer, 1);
    gEnbAudio_UploadState.dma_id = dma_id;
    return 0;
}

s32 EnbAudio_StartBdDmaUpload(u32 iop_dest, void *ee_src, s32 size) {
    s32 dma_id;

    gEnbAudio_UploadState.iop_addr = iop_dest;
    gEnbAudio_UploadState.ee_ptr = ee_src;
    gEnbAudio_UploadState.active = 1;
    gEnbAudio_UploadState.remaining_bytes = size;

    if ((u32)size > 0x4000U) {
        gEnbAudio_UploadState.chunk_aligned = 0x4000U;
        gEnbAudio_UploadState.chunk_raw = 0x4000;
    } else {
        gEnbAudio_UploadState.chunk_aligned = enb_stream_align16((u32)size);
        gEnbAudio_UploadState.chunk_raw = size;
    }

    gEnbAudio_DmaTransfer.src = (uptr)ee_src;
    gEnbAudio_DmaTransfer.dest = enb_stream_u32_to_uptr(gEnbAudio_IopTransferBufAddr);
    gEnbAudio_DmaTransfer.size = (s32)gEnbAudio_UploadState.chunk_aligned;
    gEnbAudio_DmaTransfer.attr = 0;

    FlushCache(0);
    dma_id = (s32)sceSifSetDma(&gEnbAudio_DmaTransfer, 1);
    gEnbAudio_UploadState.dma_id = dma_id;
    return (dma_id != 0) ? 0 : -1;
}

void EnbAudio_ShutdownDriver(void) {
    s32 i;

    if (gEnbAudio_DriverInitialized != 0U) {
        EnbIopRpc_CallEmpty(ENB_IOP_CHAN_AUDIO, 1, 0x500U);
    }
    gEnbAudio_DriverInitialized = 0U;

    for (i = 0; i < ENB_AUDIO_SEQ_MAX; i++) {
        EnbAudioSeqSlot *seq = &gEnbAudio_SeqSlots[i];
        if (seq->seq_iop_addr != 0U) {
            if (enb_stream_free_iop_addr(seq->seq_iop_addr) == 0) {
                seq->seq_iop_addr = 0U;
                seq->active = 0;
                FlushCache(0);
            }
        }
    }

    for (i = 0; i < ENB_AUDIO_BANK_MAX; i++) {
        if (gEnbAudio_BankSlots[i].iop_hd_addr != 0U) {
            EnbAudio_FreeBankSlot(i);
        }
    }

    EnbIopRpc_CallEmpty(ENB_IOP_CHAN_AUDIO, 1, 0x200U);
    FlushCache(0);
}

s32 EnbAudio_InitDriver(void) {
    s32 i;
    u32 *queue_words;

    EnbIopRpc_CallEmpty(ENB_IOP_CHAN_AUDIO, 1, 0x100U);
    gEnbAudio_IopMidiBufAddr = (u32)EnbIopRpc_CallEmpty(ENB_IOP_CHAN_AUDIO, 1, 0x00011D00U);
    gEnbAudio_MasterVolume = ENB_AUDIO_VOL_MAX;
    EnbIopRpc_CallWords(ENB_IOP_CHAN_AUDIO, 1, 0x300U, ENB_AUDIO_VOL_MAX, ENB_AUDIO_VOL_MAX);
    gEnbAudio_LastActiveMask = 0U;
    gEnbAudio_IopTransferBufAddr = (u32)EnbIopRpc_CallEmpty(ENB_IOP_CHAN_AUDIO, 1, 0xA00U);
    gEnbAudio_EeMidiQueuePtr = gEnbAudio_MidiPacketQueueBuf;

    queue_words = gEnbAudio_EeMidiQueuePtr;
    *queue_words = 0U;

    gEnbAudio_SpuRamAllocPtr = ENB_AUDIO_SPU_RAM_BASE;
    gEnbAudio_SpuRamBaseAddr = ENB_AUDIO_SPU_RAM_BASE;
    gEnbAudio_ReverbEnabled = 1U;
    gEnbAudio_DriverInitialized = 0U;

    for (i = 0; i < ENB_AUDIO_BANK_MAX; i++) {
        EnbAudioBankSlot *bank = &gEnbAudio_BankSlots[i];
        bank->spu_bd_addr = 0U;
        bank->iop_sq_addr = 0U;
        bank->iop_bd_addr = 0U;
        bank->iop_hd_addr = 0U;
        bank->bd_flags = 0;
        bank->bank_id = -1;
        bank->port_idx = 0U;
        bank->bd_size = 0xFFFFFFFFU;
        bank->initialized = 1;
    }

    for (i = 0; i < ENB_AUDIO_SEQ_MAX; i++) {
        EnbAudioSeqSlot *seq = &gEnbAudio_SeqSlots[i];
        seq->seq_iop_addr = 0U;
        seq->seq_size = 0;
        seq->active = 0;
    }

    for (i = 0; i < ENB_AUDIO_VOICE_MAX; i++) {
        EnbAudioVoiceSlot *voice = &gEnbAudio_VoiceSlots[i];
        voice->key_slot = -1;
        voice->note = 0xFFU;
        voice->prog = 0xFFU;
        voice->bank = -1;
    }

    for (i = 0; i < ENB_AUDIO_STREAM_MAX; i++) {
        EnbAudioStreamParam *stream = &gEnbAudio_StreamSlots[i];
        stream->flags = -1;
        stream->pitch = 0;
        stream->loop_start = 0;
        stream->size = 0;
        stream->spu_addr = 0;
        stream->right_vol = 0;
        stream->left_vol = 0;
        stream->mode = 0;
    }

    gEnbAudio_UploadState.active = 0;
    FlushCache(0);
    return 0;
}
