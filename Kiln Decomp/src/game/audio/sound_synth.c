/* Echo Night - Beyond fixed-point audio trig, stereo pan, and MIDI/SIF synth commands. */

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

static u32 *enb_audio_midi_queue_words(void) {
    return enb_ee_uncached_ptr(gEnbAudio_EeMidiQueuePtr);
}

static u8 *enb_audio_midi_queue_bytes_at(u32 byte_offset) {
    u8 *base = enb_ee_uncached_ptr(gEnbAudio_EeMidiQueuePtr);
    return enb_ee_uncached_ptr(base + 4U + byte_offset);
}

static s32 enb_audio_div_by_4_trunc(s32 val) {
    if (val >= 0) {
        return val >> 2;
    }
    return (val + 3) >> 2;
}

static s16 enb_audio_interp_rising(s32 step_idx, s32 weight) {
    if (step_idx >= 0x7F) {
        return kEnbAudio_QuarterSinTable[0x7F];
    }
    {
        s32 next_val = kEnbAudio_QuarterSinTable[step_idx + 1];
        s32 cur_val = kEnbAudio_QuarterSinTable[step_idx];
        s32 delta = enb_audio_div_by_4_trunc((cur_val - next_val) * weight);
        return (s16)(next_val + delta);
    }
}

static s16 enb_audio_interp_falling(s32 step_idx, s32 weight) {
    if (step_idx <= 0) {
        return kEnbAudio_QuarterSinTable[0x7F];
    }
    {
        s32 next_val = kEnbAudio_QuarterSinTable[0x7F - step_idx];
        s32 cur_val = kEnbAudio_QuarterSinTable[0x80 - step_idx];
        s32 delta = enb_audio_div_by_4_trunc((cur_val - next_val) * weight);
        return (s16)(next_val + delta);
    }
}

s16 EnbAudio_FixedSin(s32 angle) {
    s32 phase = angle & 0x1FF;
    s32 step_idx = phase >> 2;
    s32 rem = phase & 3;
    s32 weight;
    s32 quadrant;

    if (phase < 0 && rem != 0) {
        rem -= 4;
    }
    weight = 4 - rem;

    if (angle >= 0) {
        quadrant = angle >> 9;
    } else {
        quadrant = (angle + 0x1FF) >> 9;
    }

    switch (quadrant) {
        case 0:
            return enb_audio_interp_rising(step_idx, weight);
        case 1:
            return enb_audio_interp_falling(step_idx, weight);
        case 2:
            return (s16)(-enb_audio_interp_rising(step_idx, weight));
        case 3:
            return (s16)(-enb_audio_interp_falling(step_idx, weight));
        default:
            return 0;
    }
}

s16 EnbAudio_FixedCos(s32 angle) {
    s32 shifted = angle + ENB_AUDIO_TRIG_QUARTER;

    if (shifted >= ENB_AUDIO_TRIG_CYCLE) {
        shifted -= ENB_AUDIO_TRIG_CYCLE;
    }
    return EnbAudio_FixedSin(shifted);
}

void EnbAudio_CalcSignedStereoPan(s32 *out_left, s32 *out_right, s32 volume, s32 pan, s32 pan_range) {
    s32 clamped_vol = volume;
    s32 clamped_pan = pan;

    if (clamped_vol >= 0x80) {
        clamped_vol = 0x7F;
    }
    if (clamped_vol < 0) {
        clamped_vol = 0;
    }

    if (clamped_pan > pan_range) {
        clamped_pan = pan_range;
    }
    if (clamped_pan < (s32)(-(u32)pan_range)) {
        clamped_pan = (s32)(-(u32)pan_range);
    }

    if (clamped_pan >= 0) {
        *out_left = (clamped_vol * EnbAudio_FixedCos(clamped_pan)) / 127;
        *out_right = (clamped_vol * EnbAudio_FixedSin(clamped_pan)) / 127;
    } else {
        s32 abs_pan = (s32)(-(u32)clamped_pan);
        *out_left = (clamped_vol * EnbAudio_FixedCos(abs_pan)) / 127;
        *out_right = ((-clamped_vol) * EnbAudio_FixedSin(abs_pan)) / 127;
    }
}

void EnbAudio_CalcStereoPanVolumes(s32 *out_left, s32 *out_right, s32 volume, s32 pan, s32 pan_range) {
    EnbAudio_CalcSignedStereoPan(out_left, out_right, volume, pan, pan_range);

    if (*out_left < 0) {
        *out_left = -(*out_left);
    }
    *out_left = 0x8000 - *out_left;

    if (*out_right < 0) {
        *out_right = -(*out_right);
    }
    *out_right = 0x8000 - *out_right;
}

void EnbAudio_WriteMidiEventPacket(u8 *dst, u32 key_idx, s32 bank_slot, s32 prog, s32 note, s32 mode, s32 vel) {
    u32 packet_id = key_idx + 0x10000000U;

    dst[0] = 0xFEU;
    dst[1] = 0x01U;
    dst[2] = (u8)(packet_id & 0xFFU);
    dst[3] = (u8)((packet_id >> 8) & 0xFFU);
    dst[4] = (u8)((packet_id >> 16) & 0xFFU);
    dst[5] = (u8)((packet_id >> 24) & 0xFFU);
    dst[6] = (u8)(0xA0U | ((u32)bank_slot & 0x0FU));
    dst[7] = (u8)prog;
    dst[8] = (u8)note;
    dst[9] = (u8)mode;
    dst[10] = (u8)vel;
    dst[11] = 0U;
    dst[12] = 0U;
}

s32 EnbAudio_SetVoicePitchOrGain(s32 channel, s32 value) {
    return EnbIopRpc_CallWords(ENB_IOP_CHAN_AUDIO, 1, 0x1000U, (u32)(channel & 0xFFFF), (u32)(value & 0xFFFF));
}

s32 EnbAudio_SetEffectParam(s32 cmd, s32 value) {
    return EnbIopRpc_CallWords(ENB_IOP_CHAN_AUDIO, 1, 0xD00U, (u32)(cmd & 0xFFFF), (u32)(value & 0xFFFF));
}

s32 EnbAudio_SetSoundMasterVolume(s32 volume) {
    return EnbIopRpc_CallWord(ENB_IOP_CHAN_AUDIO, 1, 0x300U, (u32)(volume & 0xFFFF));
}

s32 EnbAudio_SetEffectMode(s32 mode) {
    return EnbIopRpc_CallWord(ENB_IOP_CHAN_AUDIO, 1, 0x1300U, (u32)mode);
}

void *EnbAudio_PollIopStatus(void) {
    void *reply;

    EnbIopRpc_CallPayload(ENB_IOP_CHAN_AUDIO, 1, 0, 0xA0, 0x810200U, NULL);
    reply = EnbIopRpc_GetTxRxBuffer();
    if (reply != NULL) {
        u8 *src = reply;
        u32 i;
        for (i = 0U; i < 0xA0U; i++) {
            gEnbAudio_StatusReplyBuf[i] = src[i];
        }
    }
    return reply;
}

void EnbAudio_FlushVoiceBatch(s32 unused_a0, s32 count, const EnbAudioMidiFlushVoice *voices) {
    s32 voice_idx = 0;

    (void)unused_a0;
    if (count <= 0) {
        return;
    }

    while (count > 0) {
        s32 batch_count = 0;

        CRT__memset(&gEnbAudio_MidiFlushPacket, 0, sizeof(gEnbAudio_MidiFlushPacket));
        while (batch_count < 16 && count > 0) {
            const EnbAudioVoiceSlot *slot = &gEnbAudio_VoiceSlots[voice_idx & 0x7F];
            if (slot->bank >= 0 && slot->bank < ENB_AUDIO_BANK_MAX) {
                EnbAudio_CalcSignedStereoPan(
                    &gEnbAudio_TmpPanLeftVol,
                    &gEnbAudio_TmpPanRightVol,
                    voices->volume,
                    -voices->pan,
                    0x7FF);
                gEnbAudio_MidiFlushPacket.left_vol[batch_count] = (u16)gEnbAudio_TmpPanLeftVol;
                gEnbAudio_MidiFlushPacket.right_vol[batch_count] = (u16)gEnbAudio_TmpPanRightVol;
                gEnbAudio_MidiFlushPacket.bank_iop_hd[batch_count] = gEnbAudio_BankSlots[slot->bank].iop_hd_addr;
                gEnbAudio_MidiFlushPacket.prog[batch_count] = (s16)slot->prog;
                gEnbAudio_MidiFlushPacket.voice_idx[batch_count] = (s16)voice_idx;
                batch_count++;
            }
            voices++;
            voice_idx++;
            count--;
        }

        if (batch_count > 0) {
            EnbIopRpc_CallPayload(
                ENB_IOP_CHAN_AUDIO,
                1,
                0xC0,
                0,
                0x411C00U,
                &gEnbAudio_MidiFlushPacket);
        }
    }
}

s32 EnbAudio_EnqueueNoteOff(s32 voice_idx) {
    u32 *queue_hdr;
    u32 write_off;
    EnbAudioVoiceSlot *slot;

    if (gEnbAudio_DriverInitialized == 0U) {
        return -1;
    }
    if (voice_idx < 0 || voice_idx >= ENB_AUDIO_VOICE_MAX) {
        return -1;
    }

    queue_hdr = enb_audio_midi_queue_words();
    write_off = *queue_hdr;
    if ((write_off + 0x10U) >= 0x3FCU) {
        return -2;
    }

    slot = &gEnbAudio_VoiceSlots[voice_idx];
    if (slot->key_slot != -1) {
        u8 *pkt = enb_audio_midi_queue_bytes_at(write_off);
        pkt[0] = 0xFFU;
        pkt[1] = (u8)gEnbAudio_BankSlots[slot->bank].bank_id;
        pkt[2] = 0x0DU;
        EnbAudio_WriteMidiEventPacket(
            pkt + 3,
            (u32)voice_idx,
            slot->key_slot,
            slot->prog,
            slot->note,
            0,
            0x40);
        *queue_hdr = write_off + 0x10U;
        slot->key_slot = -1;
    }
    return 0;
}

s32 EnbAudio_EnqueueNoteOnDefault(s32 voice_idx, s32 bank_idx, s32 key_slot, s32 prog, s32 note) {
    return EnbAudio_EnqueueNoteOn(voice_idx, bank_idx, key_slot, prog, note, 1, 0x3F);
}

s32 EnbAudio_EnqueueNoteOn(s32 voice_idx, s32 bank_idx, s32 key_slot, s32 prog, s32 note, s32 flag_mode, s32 pan_or_vel) {
    u32 *queue_hdr;
    u32 write_off;
    u8 *pkt;
    EnbAudioVoiceSlot *slot;
    const EnbAudioBankSlot *bank;

    if (gEnbAudio_DriverInitialized == 0U) {
        return -1;
    }

    queue_hdr = enb_audio_midi_queue_words();
    write_off = *queue_hdr;
    if ((write_off + 0x10U) >= 0x3FCU) {
        return -2;
    }

    if (voice_idx < 0 || voice_idx >= ENB_AUDIO_VOICE_MAX) {
        return -1;
    }

    slot = &gEnbAudio_VoiceSlots[voice_idx & 0x7F];
    slot->bank = (s8)bank_idx;
    slot->prog = (u8)prog;
    slot->note = (u8)note;
    slot->key_slot = (s8)key_slot;

    bank = &gEnbAudio_BankSlots[bank_idx];
    pkt = enb_audio_midi_queue_bytes_at(write_off);
    pkt[0] = 0xFFU;
    pkt[1] = (u8)bank->bank_id;
    pkt[2] = 0x0DU;

    if (gEnbAudio_ReverbEnabled == 0U || bank->initialized == 0) {
        pan_or_vel = 0x3F;
    }

    EnbAudio_WriteMidiEventPacket(
        pkt + 3,
        (u32)voice_idx,
        key_slot & 0xFF,
        prog & 0xFF,
        note & 0xFF,
        flag_mode & 0xFF,
        pan_or_vel & 0xFF);
    *queue_hdr = write_off + 0x10U;
    return voice_idx;
}

s32 EnbAudio_ConfigureBankSlot(s32 bank_idx, s32 mode) {
    return EnbIopRpc_CallWords(ENB_IOP_CHAN_AUDIO, 1, 0x11600U, (u32)bank_idx, (u32)mode);
}
