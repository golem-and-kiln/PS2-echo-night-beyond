/* GS texture/CLUT DMA packet uploaders and DualShock 2 pad device manager. */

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
#include "player/pad_input.h"
#include "boot/memory_tracker.h"

static const EnbPadDeviceVtable sEnbPadDevice_Vtable = {
    0U,
    0U,
    NULL,
    EnbPadDevice_Open,
    EnbPadDevice_Update,
};

static const EnbPadManagerVtable sEnbPadManager_Vtable = {
    0U,
    0U,
    NULL,
    NULL,
    NULL,
    NULL,
};

static s32 enb_div_pow2_trunc(s32 value, s32 shift) {
    if (value >= 0) {
        return value >> shift;
    }
    return (value + ((1 << shift) - 1)) >> shift;
}

static void enb_pad_device_reset_inputs(EnbPadDevice *dev) {
    dev->buttons = 0U;
    dev->left_x = ENB_PAD_STICK_CENTER;
    dev->left_y = ENB_PAD_STICK_CENTER;
    dev->right_x = ENB_PAD_STICK_CENTER;
    dev->right_y = ENB_PAD_STICK_CENTER;
}

static void enb_pad_manager_step_frames(EnbPadManager *mgr, s32 frame_count) {
    while (frame_count > 0) {
        s32 i;
        frame_count--;
        EnbPad_UpdateAll();
        for (i = 0; i < mgr->device_count; i++) {
            EnbPadDevice *dev = mgr->devices[i];
            dev->vtable->update(dev);
        }
        sceGsSyncV(0);
    }
}

void EnbGsTex_PushUploadPacket(
    EnbGifStreamCursor *cursor,
    s32 dbp,
    s32 dbw,
    s32 dpsm,
    s32 dsax,
    s32 dsay,
    s32 rrw,
    s32 rrh,
    const void *src_ptr,
    s32 byte_size) {
    s32 qwc_remaining = enb_div_pow2_trunc(byte_size + 0x0F, 4);
    uptr src_addr = (uptr)src_ptr;
    s32 bytes_per_row;
    s32 row_offset = 0;
    s32 chunk_limit = ENB_GS_TEX_MAX_CHUNKS;
    u64 bitbltbuf;
    u64 trxreg;

    if (qwc_remaining == 0 || src_ptr == NULL) {
        return;
    }

    bytes_per_row = byte_size / rrh;
    bitbltbuf = (((u64)(u32)dbp) << 32) | (((u64)(u32)dbw) << 48) | (((u64)(u32)dpsm) << 56);
    trxreg = ((u64)(u32)rrw) | (((u64)(u32)rrh) << 32);

    while (qwc_remaining > 0 && chunk_limit > 0) {
        s32 rows_in_chunk;
        s32 chunk_qwc;
        u64 trxpos;
        u64 img_tag_lo;
        u64 ref_dma_tag;
        u32 vif_direct;

        if (qwc_remaining >= ENB_GS_TEX_MAX_UPLOAD_QWC) {
            rows_in_chunk = ENB_GS_TEX_CHUNK_MAX_BYTES / bytes_per_row;
            chunk_qwc = enb_div_pow2_trunc(rows_in_chunk * bytes_per_row, 4);
        } else {
            rows_in_chunk = (qwc_remaining << 4) / bytes_per_row;
            chunk_qwc = qwc_remaining;
        }

        trxpos = (((u64)(u32)dsax) << 32) | (((u64)(u32)(dsay + row_offset)) << 48);
        img_tag_lo = ((u64)(s64)chunk_qwc) | 0x0800000000008000ULL;
        ref_dma_tag = (((u64)(u32)src_addr) << 32) | 0x30000000ULL | (u64)(u32)chunk_qwc;
        vif_direct = 0x51000000U | ((u32)chunk_qwc & 0xFFFFU);

        /* DMA CNT QWC=7 + VIF1 DIRECTHL QWC=7 */
        cursor->write_ptr[0] = 0x10000007ULL;
        cursor->write_ptr[1] = 0x5100000700000000ULL;
        cursor->write_ptr += 2;

        /* GIFTag NLOOP=5, NREG=1, PACKED A+D */
        cursor->write_ptr[0] = 0x1000000000000005ULL;
        cursor->write_ptr[1] = ENB_GIF_REG_AD;
        cursor->write_ptr += 2;

        /* TEXFLUSH, BITBLTBUF, TRXPOS, TRXREG, TRXDIR */
        cursor->write_ptr[0] = 0ULL;
        cursor->write_ptr[1] = ENB_GS_REG_TEXFLUSH;
        cursor->write_ptr[2] = bitbltbuf;
        cursor->write_ptr[3] = ENB_GS_REG_BITBLTBUF;
        cursor->write_ptr[4] = trxpos;
        cursor->write_ptr[5] = ENB_GS_REG_TRXPOS;
        cursor->write_ptr[6] = trxreg;
        cursor->write_ptr[7] = ENB_GS_REG_TRXREG;
        cursor->write_ptr[8] = 0ULL;
        cursor->write_ptr[9] = ENB_GS_REG_TRXDIR;
        cursor->write_ptr += 10;

        /* GIFTag FLG=IMAGE, EOP=1, NLOOP=chunk_qwc */
        cursor->write_ptr[0] = img_tag_lo;
        cursor->write_ptr[1] = 0ULL;
        cursor->write_ptr += 2;

        /* DMA REF + VIF1 DIRECTHL for image data */
        cursor->write_ptr[0] = ref_dma_tag;
        cursor->write_ptr[1] = ((u64)vif_direct) << 32;
        cursor->write_ptr += 2;

        row_offset += rows_in_chunk;
        qwc_remaining -= chunk_qwc;
        src_addr += (uptr)((u32)chunk_qwc << 4);
        chunk_limit--;
    }
}

void EnbGsTex_UploadImageAndClut(EnbGifStreamCursor *cursor, const void *tex_desc_raw, u8 check_cache) {
    const EnbGsTexDesc *tex_desc = tex_desc_raw;
    u64 tex0;
    u32 tex_psm;
    s32 tex_w;
    s32 tex_h;
    s32 img_bytes;

    if (check_cache == 1U) {
        if (EnbGsTexCache_CheckAndQueue(gEnbGs_TexCachePtr, tex_desc) == 1U) {
            return;
        }
    }

    tex0 = tex_desc->tex0;
    tex_psm = (u32)((tex0 >> 20) & 0x3FU);

    /* DMA CNT QWC=0 + VIF1 FLUSH */
    cursor->write_ptr[0] = 0x10000000ULL;
    cursor->write_ptr[1] = 0x1100000000000000ULL;
    cursor->write_ptr += 2;

    tex_w = 1 << (u32)((tex0 >> 26) & 0x0FU);
    tex_h = 1 << (u32)((tex0 >> 30) & 0x0FU);
    img_bytes = EnbGsTex_CalcImageBytes(tex_w, tex_h, (s32)tex_psm);

    EnbGsTex_PushUploadPacket(
        cursor,
        (s32)(tex0 & 0x3FFFU),
        tex_desc->upload_dbw,
        tex_desc->upload_psm,
        0,
        0,
        tex_desc->upload_width,
        tex_desc->upload_height,
        tex_desc->tex_data + 0x20U,
        img_bytes);

    if (tex_psm == ENB_GS_PSM_PSMT8 || tex_psm == ENB_GS_PSM_PSMT8H) {
        u32 clut_psm = (u32)((tex0 >> 51) & 0x0FU);
        s32 clut_bytes = EnbGsTex_CalcClutBytes((s32)tex_psm, (s32)clut_psm);
        const void *clut_ptr = (tex_desc->clut_offset != 0U)
            ? (const void *)(tex_desc->tex_data + 0x20U + tex_desc->clut_offset)
            : NULL;

        EnbGsTex_PushUploadPacket(
            cursor,
            (s32)((tex0 >> 37) & 0x3FFFU),
            1,
            (s32)clut_psm,
            0,
            0,
            16,
            16,
            clut_ptr,
            clut_bytes);
    } else if (tex_psm == ENB_GS_PSM_PSMT4 || tex_psm == ENB_GS_PSM_PSMT4HL || tex_psm == ENB_GS_PSM_PSMT4HH) {
        u32 clut_psm = (u32)((tex0 >> 51) & 0x0FU);
        s32 clut_bytes = EnbGsTex_CalcClutBytes((s32)tex_psm, (s32)clut_psm);
        const void *clut_ptr = (tex_desc->clut_offset != 0U)
            ? (const void *)(tex_desc->tex_data + 0x20U + tex_desc->clut_offset)
            : NULL;

        EnbGsTex_PushUploadPacket(
            cursor,
            (s32)((tex0 >> 37) & 0x3FFFU),
            1,
            (s32)clut_psm,
            0,
            0,
            8,
            2,
            clut_ptr,
            clut_bytes);
    }
}

EnbPadDevice *EnbPadManager_GetDevice(EnbPadManager *mgr, s32 index) {
    if (index < 0 || (u32)index >= ENB_PAD_DEVICE_MAX) {
        return NULL;
    }
    return mgr->devices[index];
}

void EnbPadManager_UpdateAll(EnbPadManager *mgr) {
    s32 i;

    EnbPad_UpdateAll();
    for (i = 0; i < mgr->device_count; i++) {
        EnbPadDevice *dev = mgr->devices[i];
        dev->vtable->update(dev);
    }
}

void EnbPadManager_ReleaseAll(EnbPadManager *mgr) {
    s32 i;

    for (i = 0; i < ENB_PAD_DEVICE_MAX; i++) {
        if (mgr->devices[i] != NULL) {
            if (mgr->devices[i]->vtable != NULL && mgr->devices[i]->vtable->destroy != NULL) {
                mgr->devices[i]->vtable->destroy(mgr->devices[i], 1);
            }
            mgr->devices[i] = NULL;
        }
    }
    mgr->device_count = 0;
}

void EnbPadManager_InitDevices(EnbPadManager *mgr, s32 use_multitap) {
    u32 mtap_mask = 0U;
    u32 table_base;
    u32 slot_idx = 0U;

    if (use_multitap != 0) {
        SCE__sceMtapInit();
        Sce_InternalHelper_2713(0);
        Sce_InternalHelper_2713(1);
    }

    EnbPad_InitAll();

    if (use_multitap != 0) {
        if (Sce_InternalHelper_2715(0) != 0) {
            mtap_mask |= 1U;
        }
        if (Sce_InternalHelper_2715(1) != 0) {
            mtap_mask |= 2U;
        }
    }

    mgr->device_count = 0;
    table_base = mtap_mask * 16U;

    while (mgr->device_count < ENB_PAD_DEVICE_MAX && slot_idx < ENB_PAD_DEVICE_MAX) {
        s32 port = (s32)kEnbPad_PortSlotMap[table_base + (slot_idx * 2U)];
        s32 slot = (s32)kEnbPad_PortSlotMap[table_base + (slot_idx * 2U) + 1U];
        EnbPadDevice *dev;

        if (port < 0) {
            break;
        }

        dev = EnbMemoryArena_AllocTracked(sizeof(EnbPadDevice));
        if (dev != NULL) {
            dev->vtable = &sEnbPadDevice_Vtable;
            dev->device_idx = -1;
            dev->port = -1;
            dev->slot = -1;
            enb_pad_device_reset_inputs(dev);
        }

        mgr->devices[mgr->device_count] = dev;
        dev->vtable->open(dev, mgr->device_count, port, slot);
        mgr->device_count++;
        slot_idx++;
    }

    enb_pad_manager_step_frames(mgr, 30);
    enb_pad_manager_step_frames(mgr, 90);
}

EnbPadManager *EnbPadManager_Construct(EnbPadManager *mgr) {
    mgr->vtable = &sEnbPadManager_Vtable;
    mgr->device_count = 0;
    mgr->active_flag = 0U;
    CRT__memset(mgr->devices, 0, sizeof(mgr->devices));
    return mgr;
}

f32 EnbPad_NormalizeAxis(u8 raw_val, u8 deadzone) {
    s32 dz = (s32)deadzone;
    s32 val = (s32)raw_val;
    s32 upper_thresh = dz + 0x80;
    s32 lower_thresh;

    if (upper_thresh >= 0xFF) {
        upper_thresh = 0xFE;
    }

    lower_thresh = 0x80 - dz;
    if (lower_thresh <= 0) {
        lower_thresh = 1;
    }

    if (val > upper_thresh) {
        return (f32)(val - upper_thresh) / (f32)(0xFF - upper_thresh);
    }
    if (val < lower_thresh) {
        return -(f32)(lower_thresh - val) / (f32)lower_thresh;
    }
    return 0.0f;
}

void EnbPadDevice_SetActuatorMotor(EnbPadDevice *dev, u8 strength) {
    EnbPad_SetActuatorMotor(dev->port, dev->slot, strength);
}

void EnbPadDevice_Update(void *self_raw) {
    EnbPadDevice *dev = self_raw;
    EnbPadData *pad_data;

    dev->mode_state = (u32)EnbPad_GetSlotModeState(dev->port, dev->slot);
    if (dev->mode_state == 0U) {
        EnbPad_RequestMainMode(dev->port, dev->slot, 3U);
    } else if (dev->mode_state == 1U) {
        EnbPad_RequestPressMode(dev->port, dev->slot);
    }

    pad_data = EnbPad_GetSlotData(dev->port, dev->slot);
    if (dev->mode_state == 1U || dev->mode_state == 2U) {
        dev->buttons = pad_data->buttons;
        dev->left_x = pad_data->left_x;
        dev->left_y = pad_data->left_y;
        dev->right_x = pad_data->right_x;
        dev->right_y = pad_data->right_y;
    } else {
        enb_pad_device_reset_inputs(dev);
    }
}

s32 EnbPadDevice_Open(void *self_raw, s32 device_idx, s32 port, s32 slot) {
    EnbPadDevice *dev = self_raw;

    dev->device_idx = device_idx;
    dev->port = port;
    dev->slot = slot;
    EnbPad_OpenPort(port, slot);
    EnbPad_ConfigureRepeat(port, slot, 0xFFFFU, 30U, 4U);
    enb_pad_device_reset_inputs(dev);
    return 1;
}
