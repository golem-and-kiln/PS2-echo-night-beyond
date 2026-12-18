/* PS2 Memory Card slot-record and host-file copy asynchronous step handlers. */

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
#include "save/memcard_ops.h"
#include "save/memcard_status.h"
#include "save/memcard_slots.h"

static u8 EnbMemCard_ComputeChunkChecksum(const u8 *buf, s32 len) {
    u32 sum = 0U;
    s32 i;

    for (i = 0; i < len; i++) {
        sum = (sum + (u8)(~buf[i])) & 0xFFU;
    }
    return (u8)sum;
}

static s32 EnbMemCard_AdvanceOrAbortPhase(s32 call_status, s32 fail_error, s32 fail_phase) {
    if (call_status == 0) {
        gEnbMemCard_CommandPhase += 1;
        return ENB_MC_STEP_POLL;
    }
    if (gEnbMemCard_RetryCount == ENB_MC_MAX_RETRIES) {
        gEnbMemCard_ErrorState = fail_error;
        gEnbMemCard_CommandPhase = fail_phase;
        return ENB_MC_STEP_POLL;
    }
    gEnbMemCard_RetryCount += 1;
    return ENB_MC_STEP_POLL;
}

static s32 EnbMemCard_AdvanceOrCancelToPhase(s32 call_status, s32 fail_error, s32 fail_phase) {
    if (call_status == 0) {
        gEnbMemCard_CommandPhase += 1;
        return ENB_MC_STEP_POLL;
    }
    if (gEnbMemCard_RetryCount == ENB_MC_MAX_RETRIES) {
        gEnbMemCard_SubPhase = -1;
        gEnbMemCard_ErrorState = fail_error;
        gEnbMemCard_CommandPhase = fail_phase;
        return ENB_MC_STEP_POLL;
    }
    gEnbMemCard_RetryCount += 1;
    return ENB_MC_STEP_POLL;
}

static s32 EnbMemCard_AdvanceOrFailClose(s32 call_status, s32 fail_error, s32 fail_return) {
    if (call_status == 0) {
        gEnbMemCard_CommandPhase += 1;
        return ENB_MC_STEP_POLL;
    }
    if (gEnbMemCard_RetryCount == ENB_MC_MAX_RETRIES) {
        gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
        gEnbMemCard_ErrorState = fail_error;
        return fail_return;
    }
    gEnbMemCard_RetryCount += 1;
    return ENB_MC_STEP_POLL;
}

static void EnbMemCard_StepBackoff(void) {
    gEnbMemCard_RetryCount += 1;
    gEnbMemCard_CommandPhase -= 1;
}

static s32 EnbMemCard_CalcAlignedSlotBytes(u32 payload_size) {
    s32 raw_bytes = (s32)payload_size + 6;

    if ((s32)payload_size > (s32)ENB_MC_SLOT_CHUNK0_MAX) {
        raw_bytes += ((s32)payload_size + 3) / (s32)ENB_MC_SLOT_CHUNKN_MAX;
    }
    return (raw_bytes + (s32)(ENB_MC_SLOT_PACKET_ALIGN - 1U)) & -(s32)ENB_MC_SLOT_PACKET_ALIGN;
}

s32 EnbMemCard_StepCopyHostFile(void) {
    s32 port = gEnbMemCard_ActivePortIndex;
    s32 slot = gEnbMemCard_ActiveSlotIndex;
    s32 sync_result = 0;

    switch (gEnbMemCard_CommandPhase) {
        case 0:
            gEnbMemCard_CommandPhase = 1;
            gEnbMemCard_OpenFileDesc = 0;
            gEnbMemCard_CopyFileSize = 0;
            gEnbMemCard_CopyBytesDone = 0;
            gEnbMemCard_RetryCount = 0;
            return ENB_MC_STEP_POLL;

        case 1:
            gEnbMemCard_SubPhase = EnbMemCard_PollCardInfoSync(
                port,
                slot,
                &gEnbMemCard_SlotModeMatrix[port][slot],
                &gEnbMemCard_SlotFreeSpaceMatrix[port][slot],
                &gEnbMemCard_SlotActiveMatrix[port][slot],
                gEnbMemCard_SubPhase);
            if (gEnbMemCard_SubPhase > 0) {
                return ENB_MC_STEP_POLL;
            }
            gEnbMemCard_ErrorState = EnbMemCard_ResolveStatus(gEnbMemCard_SubPhase);
            if (gEnbMemCard_ErrorState != ENB_MC_ERR_OK) {
                gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
                return ENB_MC_STEP_ABORT;
            }
            gEnbMemCard_CommandPhase += 1;
            return ENB_MC_STEP_POLL;

        case 2:
            if (gEnbMemCard_SlotModeMatrix[port][slot] != ENB_MC_TYPE_PS2) {
                gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
                gEnbMemCard_ErrorState = ENB_MC_ERR_WRITE_FAIL;
                return ENB_MC_STEP_BAD_TYPE;
            }
            gEnbMemCard_CommandPhase += 1;
            return ENB_MC_STEP_POLL;

        case 3:
            return EnbMemCard_AdvanceOrFailClose(
                (s32)SCE__sceMcGetDir(port, slot, gEnbMemCard_RequestPath, 0, 1, gEnbMemCard_DirEntryScratch),
                ENB_MC_ERR_GENERIC,
                ENB_MC_STEP_ERR);

        case 4:
            if (sceMcSync(1, NULL, &sync_result) == 0) {
                return ENB_MC_STEP_POLL;
            }
            if (sync_result < 0) {
                if (gEnbMemCard_RetryCount == ENB_MC_MAX_RETRIES) {
                    if (sync_result == -2) {
                        gEnbMemCard_ErrorState = ENB_MC_ERR_NOT_FOUND;
                        return sync_result;
                    }
                    if (sync_result == -4) {
                        gEnbMemCard_ExistingFileSize = 0U;
                        gEnbMemCard_CommandPhase += 1;
                        return ENB_MC_STEP_POLL;
                    }
                    gEnbMemCard_ErrorState = ENB_MC_ERR_GENERIC;
                    return sync_result;
                }
                EnbMemCard_StepBackoff();
                return ENB_MC_STEP_POLL;
            }
            if (sync_result == 0) {
                gEnbMemCard_ExistingFileSize = 0U;
            }
            gEnbMemCard_CommandPhase += 1;
            return ENB_MC_STEP_POLL;

        case 5: {
            u32 existing_blocks = (gEnbMemCard_ExistingFileSize + 0x3FFU) >> 10;
            s32 avail_blocks = (s32)existing_blocks + gEnbMemCard_SlotFreeSpaceMatrix[port][slot];
            char host_path[76];
            s32 needed_blocks;
            s32 reserve;

            if (gEnbMemCard_ExistingFileSize == 0U && avail_blocks < ENB_MC_MIN_FREE_BLOCKS) {
                gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
                gEnbMemCard_ErrorState = ENB_MC_ERR_NO_SYS_SPACE;
                return ENB_MC_STEP_NO_SYS_SPACE;
            }
            CRT__strcpy(host_path, gEnbMemCard_CurrentDirBuf);
            gEnbMemCard_HostFileDesc = (s32)SCE__sceOpen(host_path, 1);
            if (gEnbMemCard_HostFileDesc < 0) {
                gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
                gEnbMemCard_ErrorState = ENB_MC_ERR_WRITE_FAIL;
                return gEnbMemCard_HostFileDesc;
            }
            if (gEnbMemCard_RequestMaxEntries != 0) {
                gEnbMemCard_CopyFileSize = gEnbMemCard_RequestMaxEntries;
            } else {
                gEnbMemCard_CopyFileSize = (s32)sceLseek(gEnbMemCard_HostFileDesc, 0, 2);
                sceLseek(gEnbMemCard_HostFileDesc, 0, 0);
            }
            reserve = (gEnbMemCard_ExistingFileSize == 0U) ? 2 : 0;
            needed_blocks = (gEnbMemCard_CopyFileSize + 0x3FF) >> 10;
            if ((avail_blocks - reserve) < needed_blocks) {
                gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
                gEnbMemCard_ErrorState = ENB_MC_ERR_WRITE_FAIL;
                return ENB_MC_STEP_NO_FILE_SPACE;
            }
            gEnbMemCard_RetryCount = 0;
            gEnbMemCard_CommandPhase = 8;
            return ENB_MC_STEP_POLL;
        }

        case 8: {
            s32 open_flags = (gEnbMemCard_ExistingFileSize != 0U)
                ? ENB_MC_OPEN_RDWR_EXISTING
                : ENB_MC_OPEN_RDWR_CREAT;
            return EnbMemCard_AdvanceOrFailClose(
                (s32)SCE__sceMcOpen(port, slot, gEnbMemCard_RequestPath, open_flags),
                ENB_MC_ERR_WRITE_FAIL,
                ENB_MC_STEP_SYNC_LOST);
        }

        case 9:
            if (sceMcSync(1, NULL, &sync_result) == 0) {
                return ENB_MC_STEP_POLL;
            }
            if (sync_result < 0) {
                if (gEnbMemCard_RetryCount == ENB_MC_MAX_RETRIES) {
                    EnbMemCard_UpdateErrorState(sync_result);
                    if (gEnbMemCard_ErrorState == ENB_MC_ERR_GENERIC) {
                        gEnbMemCard_ErrorState = ENB_MC_ERR_WRITE_FAIL;
                    }
                    gEnbMemCard_SubPhase = -1;
                    gEnbMemCard_CommandPhase = 100;
                    return ENB_MC_STEP_POLL;
                }
                EnbMemCard_StepBackoff();
                return ENB_MC_STEP_POLL;
            }
            gEnbMemCard_OpenFileDesc = sync_result;
            gEnbMemCard_CommandPhase += 1;
            return ENB_MC_STEP_POLL;

        case 10:
            gEnbMemCard_CopyChunkSize = (s32)SCE__sceRead(
                gEnbMemCard_HostFileDesc,
                gEnbMemCard_ReadChunkBuf,
                ENB_MC_CHUNK_SIZE);
            if (gEnbMemCard_CopyChunkSize <= 0) {
                gEnbMemCard_CommandPhase = 13;
                return ENB_MC_STEP_POLL;
            }
            gEnbMemCard_RetryCount = 0;
            gEnbMemCard_CommandPhase += 1;
            return ENB_MC_STEP_POLL;

        case 11:
            return EnbMemCard_AdvanceOrCancelToPhase(
                (s32)SCE__sceMcWrite(
                    gEnbMemCard_OpenFileDesc,
                    gEnbMemCard_ReadChunkBuf,
                    gEnbMemCard_CopyChunkSize),
                gEnbMemCard_ErrorState,
                100);

        case 12:
            if (sceMcSync(1, NULL, &sync_result) == 0) {
                return ENB_MC_STEP_POLL;
            }
            if (sync_result < 0) {
                if (gEnbMemCard_RetryCount == ENB_MC_MAX_RETRIES || sync_result == ENB_MC_STEP_MC_IO_FAIL) {
                    gEnbMemCard_SubPhase = -1;
                    gEnbMemCard_CommandPhase = 100;
                    return ENB_MC_STEP_POLL;
                }
                EnbMemCard_StepBackoff();
                return ENB_MC_STEP_POLL;
            }
            gEnbMemCard_RetryCount = 0;
            gEnbMemCard_CopyBytesDone += gEnbMemCard_CopyChunkSize;
            if (gEnbMemCard_CopyBytesDone < gEnbMemCard_CopyFileSize) {
                gEnbMemCard_CommandPhase -= 2;
            } else {
                gEnbMemCard_CommandPhase += 1;
            }
            return ENB_MC_STEP_POLL;

        case 13:
            sceClose(gEnbMemCard_HostFileDesc);
            gEnbMemCard_CommandPhase += 1;
            return ENB_MC_STEP_POLL;

        case 14:
            return EnbMemCard_AdvanceOrCancelToPhase(
                (s32)SCE__sceMcClose(gEnbMemCard_OpenFileDesc),
                gEnbMemCard_ErrorState,
                100);

        case 15:
            if (sceMcSync(1, NULL, &sync_result) == 0) {
                return ENB_MC_STEP_POLL;
            }
            if (sync_result < 0) {
                if (gEnbMemCard_RetryCount == ENB_MC_MAX_RETRIES) {
                    gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
                    gEnbMemCard_ErrorState = ENB_MC_ERR_WRITE_FAIL;
                    return sync_result;
                }
                EnbMemCard_StepBackoff();
                return ENB_MC_STEP_POLL;
            }
            gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
            gEnbMemCard_ErrorState = ENB_MC_ERR_WRITE_OK;
            return ENB_MC_STEP_DONE;

        case 100:
            if (gEnbMemCard_HostFileDesc != 0) {
                sceClose(gEnbMemCard_HostFileDesc);
            }
            if (gEnbMemCard_OpenFileDesc < 0) {
                gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
                gEnbMemCard_ErrorState = ENB_MC_ERR_WRITE_FAIL;
                return ENB_MC_STEP_IO_FAIL;
            }
            gEnbMemCard_RetryCount = 0;
            /* Falls through to close MC descriptor. */
        case 101:
            return EnbMemCard_AdvanceOrFailClose(
                (s32)SCE__sceMcClose(gEnbMemCard_OpenFileDesc),
                ENB_MC_ERR_WRITE_FAIL,
                ENB_MC_STEP_IO_FAIL);

        case 102:
            if (sceMcSync(1, NULL, &sync_result) == 0) {
                return ENB_MC_STEP_POLL;
            }
            gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
            gEnbMemCard_ErrorState = ENB_MC_ERR_WRITE_FAIL;
            return ENB_MC_STEP_IO_FAIL;

        default:
            return ENB_MC_STEP_POLL;
    }
}

s32 EnbMemCard_StepReadSlot(void) {
    s32 port = gEnbMemCard_ActivePortIndex;
    s32 slot = gEnbMemCard_ActiveSlotIndex;
    s32 sync_result = 0;

    switch (gEnbMemCard_CommandPhase) {
        case 0:
            gEnbMemCard_CommandPhase = 1;
            gEnbMemCard_OpenFileDesc = -1;
            gEnbMemCard_RetryCount = 0;
            gEnbMemCard_SlotReadBytesDone = 0U;
            /* Falls through to immediately begin polling card info. */
        case 1:
            gEnbMemCard_SubPhase = EnbMemCard_PollCardInfoSync(
                port,
                slot,
                &gEnbMemCard_SlotModeMatrix[port][slot],
                &gEnbMemCard_SlotFreeSpaceMatrix[port][slot],
                &gEnbMemCard_SlotActiveMatrix[port][slot],
                gEnbMemCard_SubPhase);
            if (gEnbMemCard_SubPhase > 0) {
                return ENB_MC_STEP_POLL;
            }
            gEnbMemCard_ErrorState = EnbMemCard_ResolveStatus(gEnbMemCard_SubPhase);
            if (gEnbMemCard_ErrorState != ENB_MC_ERR_OK) {
                gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
                return ENB_MC_STEP_ABORT;
            }
            if (gEnbMemCard_SlotModeMatrix[port][slot] != ENB_MC_TYPE_PS2) {
                gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
                gEnbMemCard_ErrorState = ENB_MC_ERR_NO_CARD;
                return ENB_MC_STEP_ABORT;
            }
            gEnbMemCard_RetryCount = 0;
            gEnbMemCard_CommandPhase += 1;
            return ENB_MC_STEP_POLL;

        case 2:
            return EnbMemCard_AdvanceOrFailClose(
                (s32)SCE__sceMcOpen(port, slot, gEnbMemCard_RequestPath, ENB_MC_OPEN_RDONLY),
                ENB_MC_ERR_READ_FAIL,
                ENB_MC_STEP_ABORT);

        case 3:
            if (sceMcSync(1, NULL, &sync_result) == 0) {
                return ENB_MC_STEP_POLL;
            }
            if (sync_result < 0) {
                if (gEnbMemCard_RetryCount == ENB_MC_MAX_RETRIES) {
                    EnbMemCard_UpdateErrorState(sync_result);
                    if (gEnbMemCard_ErrorState == ENB_MC_ERR_GENERIC) {
                        gEnbMemCard_ErrorState = ENB_MC_ERR_READ_FAIL;
                    }
                    gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
                    return sync_result;
                }
                EnbMemCard_StepBackoff();
                return ENB_MC_STEP_POLL;
            }
            gEnbMemCard_OpenFileDesc = sync_result;
            gEnbMemCard_RetryCount = 0;
            gEnbMemCard_CommandPhase += 1;
            return ENB_MC_STEP_POLL;

        case 4:
            return EnbMemCard_AdvanceOrAbortPhase(
                (s32)SCE__sceMcRead(gEnbMemCard_OpenFileDesc, &gEnbMemCard_SlotRecordSize, 4),
                ENB_MC_ERR_READ_FAIL,
                100);

        case 5:
            if (sceMcSync(1, NULL, &sync_result) == 0) {
                return ENB_MC_STEP_POLL;
            }
            if (sync_result < 0) {
                if (gEnbMemCard_RetryCount == ENB_MC_MAX_RETRIES) {
                    gEnbMemCard_ErrorState = ENB_MC_ERR_READ_FAIL;
                    gEnbMemCard_CommandPhase = 100;
                    return ENB_MC_STEP_POLL;
                }
                EnbMemCard_StepBackoff();
                return ENB_MC_STEP_POLL;
            }
            gEnbMemCard_CommandPhase += 1;
            return ENB_MC_STEP_POLL;

        case 6: {
            s32 total_aligned = EnbMemCard_CalcAlignedSlotBytes(gEnbMemCard_SlotRecordSize);
            s32 sentinel_raw = (s32)gEnbMemCard_SlotRecordSize + 5;

            if ((s32)gEnbMemCard_SlotRecordSize > (s32)ENB_MC_SLOT_CHUNK0_MAX) {
                sentinel_raw += ((s32)gEnbMemCard_SlotRecordSize + 3) / (s32)ENB_MC_SLOT_CHUNKN_MAX;
            }
            gEnbMemCard_RetryCount = 0;
            gEnbMemCard_SlotReadTotalBytes = total_aligned;
            gEnbMemCard_SlotTailOffset = sentinel_raw - (total_aligned - (s32)ENB_MC_SLOT_PACKET_ALIGN);
            gEnbMemCard_CommandPhase += 1;
            return ENB_MC_STEP_POLL;
        }

        case 7:
            return EnbMemCard_AdvanceOrAbortPhase(
                (s32)SCE__sceMcSeek(
                    gEnbMemCard_OpenFileDesc,
                    gEnbMemCard_SlotReadTotalBytes - (s32)ENB_MC_SLOT_PACKET_ALIGN,
                    0),
                ENB_MC_ERR_READ_FAIL,
                100);

        case 8:
            if (sceMcSync(1, NULL, &sync_result) == 0) {
                return ENB_MC_STEP_POLL;
            }
            if (sync_result < 0) {
                if (gEnbMemCard_RetryCount == ENB_MC_MAX_RETRIES) {
                    gEnbMemCard_ErrorState = ENB_MC_ERR_READ_FAIL;
                    gEnbMemCard_CommandPhase = 100;
                    return ENB_MC_STEP_POLL;
                }
                EnbMemCard_StepBackoff();
                return ENB_MC_STEP_POLL;
            }
            gEnbMemCard_RetryCount = 0;
            gEnbMemCard_CommandPhase += 1;
            return ENB_MC_STEP_POLL;

        case 9:
            return EnbMemCard_AdvanceOrAbortPhase(
                (s32)SCE__sceMcRead(
                    gEnbMemCard_OpenFileDesc,
                    gEnbMemCard_ReadChunkBuf,
                    ENB_MC_SLOT_PACKET_ALIGN),
                ENB_MC_ERR_READ_FAIL,
                100);

        case 10:
            if (sceMcSync(1, NULL, &sync_result) == 0) {
                return ENB_MC_STEP_POLL;
            }
            if (sync_result < 0) {
                if (gEnbMemCard_RetryCount == ENB_MC_MAX_RETRIES) {
                    gEnbMemCard_ErrorState = ENB_MC_ERR_READ_FAIL;
                    gEnbMemCard_CommandPhase = 100;
                    return ENB_MC_STEP_POLL;
                }
                EnbMemCard_StepBackoff();
                return ENB_MC_STEP_POLL;
            }
            if (gEnbMemCard_ReadChunkBuf[gEnbMemCard_SlotTailOffset] != 1U) {
                gEnbMemCard_ErrorState = ENB_MC_ERR_READ_FAIL;
                gEnbMemCard_CommandPhase = 100;
                return ENB_MC_STEP_POLL;
            }
            gEnbMemCard_RetryCount = 0;
            gEnbMemCard_CommandPhase += 1;
            return ENB_MC_STEP_POLL;

        case 11:
            return EnbMemCard_AdvanceOrAbortPhase(
                (s32)SCE__sceMcSeek(gEnbMemCard_OpenFileDesc, 4, 0),
                ENB_MC_ERR_READ_FAIL,
                100);

        case 12:
            if (sceMcSync(1, NULL, &sync_result) == 0) {
                return ENB_MC_STEP_POLL;
            }
            if (sync_result < 0) {
                if (gEnbMemCard_RetryCount == ENB_MC_MAX_RETRIES) {
                    gEnbMemCard_ErrorState = ENB_MC_ERR_READ_FAIL;
                    gEnbMemCard_CommandPhase = 100;
                    return ENB_MC_STEP_POLL;
                }
                EnbMemCard_StepBackoff();
                return ENB_MC_STEP_POLL;
            }
            gEnbMemCard_CommandPhase += 1;
            CRT__memset(gEnbMemCard_ReadChunkBuf, 0, ENB_MC_CHUNK_SIZE);
            gEnbMemCard_RetryCount = 0;
            return ENB_MC_STEP_POLL;

        case 13: {
            u32 read_bytes = (gEnbMemCard_SlotReadBytesDone != 0U)
                ? ENB_MC_CHUNK_SIZE
                : (ENB_MC_CHUNK_SIZE - 4U);
            return EnbMemCard_AdvanceOrAbortPhase(
                (s32)SCE__sceMcRead(gEnbMemCard_OpenFileDesc, gEnbMemCard_ReadChunkBuf, read_bytes),
                ENB_MC_ERR_READ_FAIL,
                100);
        }

        case 14: {
            u32 chunk_cap;
            u32 remaining;
            s32 chunk_len;
            s32 copy_len;

            if (sceMcSync(1, NULL, &sync_result) == 0) {
                return ENB_MC_STEP_POLL;
            }
            if (sync_result < 0) {
                if (gEnbMemCard_RetryCount == ENB_MC_MAX_RETRIES) {
                    if (sync_result == -2) {
                        gEnbMemCard_ErrorState = ENB_MC_ERR_NOT_FOUND;
                    } else if (sync_result < ENB_MC_STEP_ABORT) {
                        gEnbMemCard_ErrorState = ENB_MC_ERR_NO_CARD;
                    } else {
                        gEnbMemCard_ErrorState = ENB_MC_ERR_READ_FAIL;
                    }
                    gEnbMemCard_LastSyncResult = sync_result;
                    gEnbMemCard_CommandPhase = 100;
                    return ENB_MC_STEP_POLL;
                }
                EnbMemCard_StepBackoff();
                return ENB_MC_STEP_POLL;
            }

            chunk_cap = (gEnbMemCard_SlotReadBytesDone != 0U)
                ? ENB_MC_SLOT_CHUNKN_MAX
                : ENB_MC_SLOT_CHUNK0_MAX;
            remaining = gEnbMemCard_SlotRecordSize - gEnbMemCard_SlotReadBytesDone;
            chunk_len = (remaining > chunk_cap) ? (s32)chunk_cap : (s32)remaining;
            if (chunk_len != 0) {
                u8 csum = EnbMemCard_ComputeChunkChecksum(gEnbMemCard_ReadChunkBuf, chunk_len);
                u32 max_copy;

                if (csum != gEnbMemCard_ReadChunkBuf[chunk_len]) {
                    gEnbMemCard_LastSyncResult = ENB_MC_ERR_CHECKSUM_FAIL;
                    gEnbMemCard_ErrorState = ENB_MC_ERR_READ_FAIL;
                    gEnbMemCard_CommandPhase = 100;
                    return ENB_MC_STEP_POLL;
                }
                u8 *read_dst = gEnbMemCard_RequestReadBuf;
                max_copy = ((u32)gEnbMemCard_RequestSizeOrMode < gEnbMemCard_SlotRecordSize)
                    ? ((u32)gEnbMemCard_RequestSizeOrMode - gEnbMemCard_SlotReadBytesDone)
                    : remaining;
                copy_len = ((s32)max_copy > (s32)chunk_cap) ? (s32)chunk_cap : (s32)max_copy;
                CRT__memcpy(
                    read_dst + gEnbMemCard_SlotReadBytesDone,
                    gEnbMemCard_ReadChunkBuf,
                    copy_len);
                if (copy_len < (s32)chunk_cap) {
                    gEnbMemCard_CommandPhase += 1;
                    return ENB_MC_STEP_POLL;
                }
            } else {
                copy_len = chunk_len;
            }
            gEnbMemCard_RetryCount = 0;
            gEnbMemCard_SlotReadBytesDone += (u32)copy_len;
            gEnbMemCard_CommandPhase -= 1;
            return ENB_MC_STEP_POLL;
        }

        case 15:
            gEnbMemCard_CommandPhase += 1;
            gEnbMemCard_RetryCount = 0;
            return ENB_MC_STEP_POLL;

        case 16:
            return EnbMemCard_AdvanceOrFailClose(
                (s32)SCE__sceMcClose(gEnbMemCard_OpenFileDesc),
                ENB_MC_ERR_READ_FAIL,
                ENB_MC_STEP_GENERIC_FAIL);

        case 17:
            if (sceMcSync(1, NULL, &sync_result) == 0) {
                return ENB_MC_STEP_POLL;
            }
            if (sync_result < 0) {
                if (gEnbMemCard_RetryCount == ENB_MC_MAX_RETRIES) {
                    gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
                    gEnbMemCard_ErrorState = ENB_MC_ERR_READ_FAIL;
                    return ENB_MC_STEP_GENERIC_FAIL;
                }
                EnbMemCard_StepBackoff();
                return ENB_MC_STEP_POLL;
            }
            gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
            gEnbMemCard_ErrorState = ENB_MC_ERR_READ_OK;
            return ENB_MC_STEP_DONE;

        case 100:
            if (sceMcSync(1, NULL, &sync_result) == 0) {
                return ENB_MC_STEP_POLL;
            }
            if (gEnbMemCard_OpenFileDesc < 0) {
                gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
                return ENB_MC_STEP_GENERIC_FAIL;
            }
            gEnbMemCard_CommandPhase += 1;
            gEnbMemCard_RetryCount = 0;
            return ENB_MC_STEP_POLL;

        case 101:
            return EnbMemCard_AdvanceOrFailClose(
                (s32)SCE__sceMcClose(gEnbMemCard_OpenFileDesc),
                ENB_MC_ERR_READ_FAIL,
                ENB_MC_STEP_ERR);

        case 102:
            if (sceMcSync(1, NULL, &sync_result) == 0) {
                return ENB_MC_STEP_POLL;
            }
            gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
            return ENB_MC_STEP_ABORT_POLL;

        default:
            return ENB_MC_STEP_POLL;
    }
}

s32 EnbMemCard_StepWriteSlot(void) {
    s32 port = gEnbMemCard_ActivePortIndex;
    s32 slot = gEnbMemCard_ActiveSlotIndex;
    s32 sync_result = 0;

    switch (gEnbMemCard_CommandPhase) {
        case 0:
            gEnbMemCard_CommandPhase = 1;
            gEnbMemCard_OpenFileDesc = 0;
            gEnbMemCard_SlotWriteBytesDone = 0U;
            gEnbMemCard_RetryCount = 0;
            gEnbMemCard_SlotWritePacketSize = 0;
            return ENB_MC_STEP_POLL;

        case 1:
            gEnbMemCard_SubPhase = EnbMemCard_PollCardInfoSync(
                port,
                slot,
                &gEnbMemCard_SlotModeMatrix[port][slot],
                &gEnbMemCard_SlotFreeSpaceMatrix[port][slot],
                &gEnbMemCard_SlotActiveMatrix[port][slot],
                gEnbMemCard_SubPhase);
            if (gEnbMemCard_SubPhase > 0) {
                return ENB_MC_STEP_POLL;
            }
            gEnbMemCard_ErrorState = EnbMemCard_ResolveStatus(gEnbMemCard_SubPhase);
            if (gEnbMemCard_ErrorState != ENB_MC_ERR_OK) {
                gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
                return ENB_MC_STEP_ERR;
            }
            gEnbMemCard_CommandPhase += 1;
            return ENB_MC_STEP_POLL;

        case 2:
            if (gEnbMemCard_SlotModeMatrix[port][slot] != ENB_MC_TYPE_PS2) {
                gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
                gEnbMemCard_ErrorState = ENB_MC_ERR_NO_CARD;
                return ENB_MC_STEP_BAD_TYPE;
            }
            gEnbMemCard_CommandPhase += 1;
            gEnbMemCard_RetryCount = 0;
            return ENB_MC_STEP_POLL;

        case 3:
            return EnbMemCard_AdvanceOrFailClose(
                (s32)SCE__sceMcGetDir(port, slot, gEnbMemCard_RequestPath, 0, 1, gEnbMemCard_DirEntryScratch),
                ENB_MC_ERR_GENERIC,
                ENB_MC_STEP_ERR);

        case 4:
            if (sceMcSync(1, NULL, &sync_result) == 0) {
                return ENB_MC_STEP_POLL;
            }
            if (sync_result < 0) {
                if (gEnbMemCard_RetryCount == ENB_MC_MAX_RETRIES) {
                    if (sync_result == -2) {
                        gEnbMemCard_ErrorState = ENB_MC_ERR_NOT_FOUND;
                        return sync_result;
                    }
                    if (sync_result == -4) {
                        gEnbMemCard_ExistingFileSize = 0U;
                        gEnbMemCard_CommandPhase += 1;
                        return ENB_MC_STEP_POLL;
                    }
                    gEnbMemCard_ErrorState = ENB_MC_ERR_GENERIC;
                    return sync_result;
                }
                EnbMemCard_StepBackoff();
                return ENB_MC_STEP_POLL;
            }
            if (sync_result == 0) {
                gEnbMemCard_ExistingFileSize = 0U;
            }
            gEnbMemCard_CommandPhase += 1;
            return ENB_MC_STEP_POLL;

        case 5: {
            u32 existing_blocks = (gEnbMemCard_ExistingFileSize + 0x3FFU) >> 10;
            s32 avail_blocks = (s32)existing_blocks + gEnbMemCard_SlotFreeSpaceMatrix[port][slot];
            s32 total_aligned;
            s32 reserve;

            if (gEnbMemCard_ExistingFileSize == 0U && avail_blocks < ENB_MC_MIN_FREE_BLOCKS) {
                gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
                gEnbMemCard_ErrorState = ENB_MC_ERR_NO_SYS_SPACE;
                return ENB_MC_STEP_NO_SYS_SPACE;
            }
            total_aligned = EnbMemCard_CalcAlignedSlotBytes((u32)gEnbMemCard_RequestSizeOrMode);
            gEnbMemCard_SlotWriteTotalBytes = total_aligned;
            reserve = (gEnbMemCard_ExistingFileSize == 0U) ? 2 : 0;
            if ((avail_blocks - reserve) < ((total_aligned + 0x3FF) >> 10)) {
                gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
                gEnbMemCard_ErrorState = ENB_MC_ERR_NO_SYS_SPACE;
                return ENB_MC_STEP_NO_SYS_SPACE;
            }
            gEnbMemCard_CommandPhase = 9;
            return ENB_MC_STEP_POLL;
        }

        case 9:
            gEnbMemCard_CommandPhase += 1;
            gEnbMemCard_RetryCount = 0;
            /* Falls through to immediately issue open. */
        case 10: {
            s32 open_flags = (gEnbMemCard_ExistingFileSize != 0U)
                ? ENB_MC_OPEN_RDWR_EXISTING
                : ENB_MC_OPEN_RDWR_CREAT;
            return EnbMemCard_AdvanceOrFailClose(
                (s32)SCE__sceMcOpen(port, slot, gEnbMemCard_RequestPath, open_flags),
                ENB_MC_ERR_WRITE_FAIL,
                ENB_MC_STEP_ABORT);
        }

        case 11:
            if (sceMcSync(1, NULL, &sync_result) == 0) {
                return ENB_MC_STEP_POLL;
            }
            if (sync_result < 0) {
                if (gEnbMemCard_RetryCount == ENB_MC_MAX_RETRIES) {
                    EnbMemCard_UpdateErrorState(sync_result);
                    if (gEnbMemCard_ErrorState == ENB_MC_ERR_GENERIC) {
                        gEnbMemCard_ErrorState = ENB_MC_ERR_WRITE_FAIL;
                    }
                    gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
                    return ENB_MC_STEP_OPEN_READ_ABORT;
                }
                EnbMemCard_StepBackoff();
                return ENB_MC_STEP_POLL;
            }
            gEnbMemCard_OpenFileDesc = sync_result;
            gEnbMemCard_RetryCount = 0;
            gEnbMemCard_CommandPhase += 1;
            return ENB_MC_STEP_POLL;

        case 12:
            return EnbMemCard_AdvanceOrAbortPhase(
                (s32)SCE__sceMcSeek(
                    gEnbMemCard_OpenFileDesc,
                    gEnbMemCard_SlotWriteTotalBytes - (s32)ENB_MC_SLOT_PACKET_ALIGN,
                    0),
                ENB_MC_ERR_WRITE_FAIL,
                100);

        case 13:
            if (sceMcSync(1, NULL, &sync_result) == 0) {
                return ENB_MC_STEP_POLL;
            }
            if (sync_result < 0) {
                if (gEnbMemCard_RetryCount == ENB_MC_MAX_RETRIES) {
                    gEnbMemCard_ErrorState = ENB_MC_ERR_WRITE_FAIL;
                    gEnbMemCard_CommandPhase = 100;
                    return ENB_MC_STEP_POLL;
                }
                EnbMemCard_StepBackoff();
                return ENB_MC_STEP_POLL;
            }
            gEnbMemCard_RetryCount = 0;
            gEnbMemCard_CommandPhase += 1;
            return ENB_MC_STEP_POLL;

        case 14:
            gEnbMemCard_RetryCount = 0;
            CRT__memset(gEnbMemCard_ReadChunkBuf, 0, ENB_MC_SLOT_PACKET_ALIGN);
            gEnbMemCard_CommandPhase += 1;
            /* Falls through to write 32-byte zeroed trailer block. */
        case 15:
            return EnbMemCard_AdvanceOrAbortPhase(
                (s32)SCE__sceMcWrite(
                    gEnbMemCard_OpenFileDesc,
                    gEnbMemCard_ReadChunkBuf,
                    ENB_MC_SLOT_PACKET_ALIGN),
                ENB_MC_ERR_WRITE_FAIL,
                100);

        case 16:
            if (sceMcSync(1, NULL, &sync_result) == 0) {
                return ENB_MC_STEP_POLL;
            }
            if (sync_result < 0) {
                if (gEnbMemCard_RetryCount == ENB_MC_MAX_RETRIES || sync_result == ENB_MC_STEP_MC_IO_FAIL) {
                    gEnbMemCard_ErrorState = ENB_MC_ERR_WRITE_FAIL;
                    gEnbMemCard_CommandPhase = 100;
                    return ENB_MC_STEP_POLL;
                }
                EnbMemCard_StepBackoff();
                return ENB_MC_STEP_POLL;
            }
            gEnbMemCard_RetryCount = 0;
            gEnbMemCard_CommandPhase += 1;
            return ENB_MC_STEP_POLL;

        case 17:
            return EnbMemCard_AdvanceOrAbortPhase(
                (s32)SCE__sceMcSeek(gEnbMemCard_OpenFileDesc, 0, 0),
                ENB_MC_ERR_WRITE_FAIL,
                100);

        case 18:
            if (sceMcSync(1, NULL, &sync_result) == 0) {
                return ENB_MC_STEP_POLL;
            }
            if (sync_result < 0) {
                if (gEnbMemCard_RetryCount == ENB_MC_MAX_RETRIES) {
                    gEnbMemCard_ErrorState = ENB_MC_ERR_WRITE_FAIL;
                    gEnbMemCard_CommandPhase = 100;
                    return ENB_MC_STEP_POLL;
                }
                EnbMemCard_StepBackoff();
                return ENB_MC_STEP_POLL;
            }
            gEnbMemCard_CommandPhase += 1;
            return ENB_MC_STEP_POLL;

        case 19: {
            s32 chunk_cap;
            s32 remaining;
            s32 chunk_len;
            s32 hdr_bytes;
            s32 out_len;

            if ((u32)gEnbMemCard_RequestSizeOrMode < gEnbMemCard_SlotWriteBytesDone) {
                gEnbMemCard_CommandPhase = 22;
                return ENB_MC_STEP_POLL;
            }
            CRT__memset(gEnbMemCard_ReadChunkBuf, 0, sizeof(gEnbMemCard_ReadChunkBuf));
            remaining = gEnbMemCard_RequestSizeOrMode - (s32)gEnbMemCard_SlotWriteBytesDone;
            if (gEnbMemCard_SlotWriteBytesDone == 0U) {
                u32 rec_size = (u32)gEnbMemCard_RequestSizeOrMode;

                chunk_cap = (s32)ENB_MC_SLOT_CHUNK0_MAX;
                chunk_len = (remaining < chunk_cap) ? remaining : chunk_cap;
                gEnbMemCard_ReadChunkBuf[0] = (u8)(rec_size & 0xFFU);
                gEnbMemCard_ReadChunkBuf[1] = (u8)((rec_size >> 8) & 0xFFU);
                gEnbMemCard_ReadChunkBuf[2] = (u8)((rec_size >> 16) & 0xFFU);
                gEnbMemCard_ReadChunkBuf[3] = (u8)((rec_size >> 24) & 0xFFU);
                hdr_bytes = 4;
            } else {
                chunk_cap = (s32)ENB_MC_SLOT_CHUNKN_MAX;
                chunk_len = (remaining < chunk_cap) ? remaining : chunk_cap;
                hdr_bytes = 0;
            }

            out_len = hdr_bytes + chunk_len;
            if (chunk_len != 0) {
                u8 *payload_dst = gEnbMemCard_ReadChunkBuf + hdr_bytes;
                const u8 *write_src = gEnbMemCard_RequestWriteBuf;

                CRT__memcpy(
                    payload_dst,
                    write_src + gEnbMemCard_SlotWriteBytesDone,
                    chunk_len);
                gEnbMemCard_ReadChunkBuf[out_len] = EnbMemCard_ComputeChunkChecksum(payload_dst, chunk_len);
                out_len += 1;
            }
            if (chunk_len < chunk_cap) {
                gEnbMemCard_ReadChunkBuf[out_len] = 1U;
                out_len += 1;
                gEnbMemCard_SlotWriteBytesDone += 1U;
            }
            gEnbMemCard_SlotWriteBytesDone += (u32)chunk_len;
            if ((out_len & (s32)(ENB_MC_SLOT_PACKET_ALIGN - 1U)) != 0) {
                out_len = (out_len & -(s32)ENB_MC_SLOT_PACKET_ALIGN) + (s32)ENB_MC_SLOT_PACKET_ALIGN;
            }
            gEnbMemCard_SlotWritePacketSize = out_len;
            gEnbMemCard_RetryCount = 0;
            gEnbMemCard_CommandPhase += 1;
            return ENB_MC_STEP_POLL;
        }

        case 20:
            return EnbMemCard_AdvanceOrAbortPhase(
                (s32)SCE__sceMcWrite(
                    gEnbMemCard_OpenFileDesc,
                    gEnbMemCard_ReadChunkBuf,
                    gEnbMemCard_SlotWritePacketSize),
                ENB_MC_ERR_WRITE_FAIL,
                100);

        case 21:
            if (sceMcSync(1, NULL, &sync_result) == 0) {
                return ENB_MC_STEP_POLL;
            }
            if (sync_result < 0) {
                if (gEnbMemCard_RetryCount == ENB_MC_MAX_RETRIES || sync_result == ENB_MC_STEP_MC_IO_FAIL) {
                    gEnbMemCard_ErrorState = ENB_MC_ERR_WRITE_FAIL;
                    gEnbMemCard_CommandPhase = 100;
                    return ENB_MC_STEP_POLL;
                }
                EnbMemCard_StepBackoff();
                return ENB_MC_STEP_POLL;
            }
            gEnbMemCard_RetryCount = 0;
            gEnbMemCard_CommandPhase = 19;
            return ENB_MC_STEP_POLL;

        case 22:
            return EnbMemCard_AdvanceOrAbortPhase(
                (s32)SCE__sceMcClose(gEnbMemCard_OpenFileDesc),
                ENB_MC_ERR_WRITE_FAIL,
                100);

        case 23:
            if (sceMcSync(1, NULL, &sync_result) == 0) {
                return ENB_MC_STEP_POLL;
            }
            gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
            if (sync_result < 0) {
                if (gEnbMemCard_RetryCount == ENB_MC_MAX_RETRIES) {
                    gEnbMemCard_ErrorState = ENB_MC_ERR_WRITE_FAIL;
                    return ENB_MC_STEP_MC_IO_FAIL;
                }
                EnbMemCard_StepBackoff();
                return ENB_MC_STEP_POLL;
            }
            gEnbMemCard_ErrorState = ENB_MC_ERR_WRITE_OK;
            return ENB_MC_STEP_DONE;

        case 100:
            if (sceMcSync(1, NULL, &sync_result) == 0) {
                return ENB_MC_STEP_POLL;
            }
            if (gEnbMemCard_OpenFileDesc < 0) {
                gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
                gEnbMemCard_ErrorState = ENB_MC_ERR_WRITE_FAIL;
                return (gEnbMemCard_LastSyncResult >= 0) ? gEnbMemCard_LastSyncResult : ENB_MC_STEP_IO_FAIL;
            }
            gEnbMemCard_RetryCount = 0;
            gEnbMemCard_CommandPhase += 1;
            return ENB_MC_STEP_POLL;

        case 101:
            return EnbMemCard_AdvanceOrFailClose(
                (s32)SCE__sceMcClose(gEnbMemCard_OpenFileDesc),
                ENB_MC_ERR_WRITE_FAIL,
                ENB_MC_STEP_IO_FAIL);

        case 102:
            if (sceMcSync(1, NULL, &sync_result) == 0) {
                return ENB_MC_STEP_POLL;
            }
            gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
            gEnbMemCard_ErrorState = ENB_MC_ERR_WRITE_FAIL;
            return (gEnbMemCard_LastSyncResult >= 0) ? gEnbMemCard_LastSyncResult : ENB_MC_STEP_IO_FAIL;

        default:
            return ENB_MC_STEP_POLL;
    }
}
