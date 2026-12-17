#ifndef BOOT_MEMORY_TRACKER_H
#define BOOT_MEMORY_TRACKER_H

#include "common.h"
#include "types/all_types.h"

/*
 * Note: Binary range 0x00188C40..0x001897EF covers GS Texture/CLUT DMA Upload
 * helpers (0x00188C40..0x0018919F) and Pad Manager / Pad Device wrappers
 * (0x001891A0..0x001897AF). (EnbMemTracker_* resides separately at 0x001AC060.)
 */

#define ENB_GS_TEX_MAX_UPLOAD_QWC  0x8000
#define ENB_GS_TEX_CHUNK_MAX_BYTES 0x7FFF0
#define ENB_GS_TEX_MAX_CHUNKS      2

#define ENB_GS_PSM_PSMT8           0x13
#define ENB_GS_PSM_PSMT4           0x14
#define ENB_GS_PSM_PSMT8H          0x1B
#define ENB_GS_PSM_PSMT4HL         0x24
#define ENB_GS_PSM_PSMT4HH         0x2C

#define ENB_GS_REG_BITBLTBUF       0x50ULL
#define ENB_GS_REG_TRXPOS          0x51ULL
#define ENB_GS_REG_TRXREG          0x52ULL
#define ENB_GS_REG_TRXDIR          0x53ULL

#define ENB_PAD_DEVICE_MAX         8
#define ENB_PAD_STICK_CENTER       0x80U

/* GS texture/CLUT DMA packet builders (0x00188C40..0x0018919F) */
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
    s32 byte_size);
void EnbGsTex_UploadImageAndClut(EnbGifStreamCursor *cursor, const void *tex_desc_raw, u8 check_cache);

/* Pad manager and device wrappers (0x001891A0..0x001897AF) */
EnbPadDevice *EnbPadManager_GetDevice(EnbPadManager *mgr, s32 index);
void EnbPadManager_UpdateAll(EnbPadManager *mgr);
void EnbPadManager_ReleaseAll(EnbPadManager *mgr);
void EnbPadManager_InitDevices(EnbPadManager *mgr, s32 use_multitap);
EnbPadManager *EnbPadManager_Construct(EnbPadManager *mgr);
f32 EnbPad_NormalizeAxis(u8 raw_val, u8 deadzone);
void EnbPadDevice_SetActuatorMotor(EnbPadDevice *dev, u8 strength);
void EnbPadDevice_Update(void *self_raw);
s32 EnbPadDevice_Open(void *self_raw, s32 device_idx, s32 port, s32 slot);

/* External callees pending integration into include/game_protos.h */
s32 EnbGsTex_CalcClutBytes(s32 tex_psm, s32 clut_psm);
s32 EnbGsTex_CalcImageBytes(s32 width, s32 height, s32 psm);
u8 EnbGsTexCache_CheckAndQueue(void *tex_cache, const EnbGsTexDesc *tex_desc);

#endif /* BOOT_MEMORY_TRACKER_H */
