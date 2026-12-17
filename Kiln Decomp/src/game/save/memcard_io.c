/* PS2 Memory Card chunked asynchronous file read and write state machines. */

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
#include "save/memcard_io.h"

static void EnbMemCard_AbortWithPhase(s32 abort_phase) {
    gEnbMemCard_SubPhase = -1;
    gEnbMemCard_CommandPhase = abort_phase;
}

static s32 EnbMemCard_RetryToPhase(s32 call_status, s32 fail_phase) {
    if (call_status == 0) {
        gEnbMemCard_CommandPhase += 1;
        return ENB_MC_STEP_POLL;
    }
    if (gEnbMemCard_RetryCount == ENB_MC_MAX_RETRIES) {
        gEnbMemCard_CommandPhase = fail_phase;
        return ENB_MC_STEP_POLL;
    }
    gEnbMemCard_RetryCount += 1;
    return ENB_MC_STEP_POLL;
}

static s32 EnbMemCard_AdvanceOrCancelClose(s32 call_status, s32 fail_error, s32 fail_return) {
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

static void EnbMemCard_StepSyncBackoff(void) {
    gEnbMemCard_RetryCount += 1;
    gEnbMemCard_CommandPhase -= 1;
}

s32 EnbMemCard_StepReadFile(void) {
    s32 port = gEnbMemCard_ActivePortIndex;
    s32 slot = gEnbMemCard_ActiveSlotIndex;
    s32 sync_result = 0;

    switch (gEnbMemCard_CommandPhase) {
        case 0:
            gEnbMemCard_CommandPhase = 1;
            gEnbMemCard_OpenFileDesc = 0;
            gEnbMemCard_ReadBytesDone = 0U;
            gEnbMemCard_RetryCount = 0;
            /* Falls through to immediately begin card info polling. */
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
            if (gEnbMemCard_SlotModeMatrix[port][slot] == ENB_MC_TYPE_PS2) {
                gEnbMemCard_CommandPhase = 100;
            } else {
                gEnbMemCard_CommandPhase += 1;
            }
            return ENB_MC_STEP_POLL;

        case 2:
            return EnbMemCard_RetryToPhase(
                (s32)SCE__sceMcOpen(port, slot, gEnbMemCard_RequestPath, ENB_MC_OPEN_RDONLY),
                100);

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
                    EnbMemCard_AbortWithPhase(100);
                    return sync_result;
                }
                EnbMemCard_StepSyncBackoff();
                return ENB_MC_STEP_POLL;
            }
            gEnbMemCard_OpenFileDesc = sync_result;
            gEnbMemCard_CommandPhase += 1;
            return ENB_MC_STEP_POLL;

        case 4:
            CRT__memset(gEnbMemCard_ReadChunkBuf, 0, ENB_MC_CHUNK_SIZE);
            gEnbMemCard_RetryCount = 0;
            gEnbMemCard_CommandPhase += 1;
            return ENB_MC_STEP_POLL;

        case 5:
            return EnbMemCard_RetryToPhase(
                (s32)SCE__sceMcRead(gEnbMemCard_OpenFileDesc, gEnbMemCard_ReadChunkBuf, ENB_MC_CHUNK_SIZE),
                100);

        case 6: {
            u32 read_done;
            u32 req_size;
            u8 *dst_bytes;

            if (sceMcSync(1, NULL, &sync_result) == 0) {
                return ENB_MC_STEP_POLL;
            }
            if (sync_result < 0) {
                if (gEnbMemCard_RetryCount == ENB_MC_MAX_RETRIES) {
                    gEnbMemCard_SubPhase = sync_result;
                    gEnbMemCard_CommandPhase = 100;
                    return ENB_MC_STEP_POLL;
                }
                EnbMemCard_StepSyncBackoff();
                return ENB_MC_STEP_POLL;
            }
            gEnbMemCard_RetryCount = 0;
            read_done = gEnbMemCard_ReadBytesDone;
            req_size = (u32)gEnbMemCard_RequestSizeOrMode;
            dst_bytes = gEnbMemCard_RequestReadBuf;
            if (req_size < read_done + (u32)sync_result) {
                u32 copy_len = req_size - read_done;
                CRT__memcpy(dst_bytes + read_done, gEnbMemCard_ReadChunkBuf, copy_len);
                gEnbMemCard_CommandPhase -= 1;
            } else {
                CRT__memcpy(dst_bytes + read_done, gEnbMemCard_ReadChunkBuf, (u32)sync_result);
                gEnbMemCard_ReadBytesDone = read_done + (u32)sync_result;
                gEnbMemCard_CommandPhase += 1;
            }
            return ENB_MC_STEP_POLL;
        }

        case 7:
            gEnbMemCard_CommandPhase += 1;
            gEnbMemCard_RetryCount = 0;
            return ENB_MC_STEP_POLL;

        case 8:
            return EnbMemCard_AdvanceOrCancelClose(
                (s32)SCE__sceMcClose(gEnbMemCard_OpenFileDesc),
                ENB_MC_ERR_READ_FAIL,
                ENB_MC_STEP_ERR);

        case 9:
            if (sceMcSync(1, NULL, &sync_result) == 0) {
                return ENB_MC_STEP_POLL;
            }
            if (sync_result < 0) {
                if (gEnbMemCard_RetryCount == ENB_MC_MAX_RETRIES) {
                    gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
                    gEnbMemCard_ErrorState = ENB_MC_ERR_READ_FAIL;
                    return ENB_MC_STEP_ERR;
                }
                EnbMemCard_StepSyncBackoff();
                return ENB_MC_STEP_POLL;
            }
            gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
            gEnbMemCard_ErrorState = ENB_MC_ERR_READ_OK;
            return ENB_MC_STEP_DONE;

        case 100:
            if (gEnbMemCard_OpenFileDesc < 0) {
                gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
                gEnbMemCard_ErrorState = ENB_MC_ERR_READ_FAIL;
                return gEnbMemCard_SubPhase;
            }
            gEnbMemCard_CommandPhase += 1;
            gEnbMemCard_RetryCount = 0;
            return ENB_MC_STEP_POLL;

        case 101:
            return EnbMemCard_AdvanceOrCancelClose(
                (s32)SCE__sceMcClose(gEnbMemCard_OpenFileDesc),
                ENB_MC_ERR_READ_FAIL,
                ENB_MC_STEP_POLL);

        case 102:
            if (sceMcSync(1, NULL, &sync_result) != 0) {
                gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
                gEnbMemCard_ErrorState = ENB_MC_ERR_READ_FAIL;
                return ENB_MC_STEP_GENERIC_FAIL;
            }
            return ENB_MC_STEP_POLL;

        default:
            return ENB_MC_STEP_POLL;
    }
}

s32 EnbMemCard_StepWriteFile(void) {
    s32 port = gEnbMemCard_ActivePortIndex;
    s32 slot = gEnbMemCard_ActiveSlotIndex;
    s32 sync_result = 0;

    switch (gEnbMemCard_CommandPhase) {
        case 0:
            gEnbMemCard_CommandPhase = 1;
            gEnbMemCard_OpenFileDesc = 0;
            gEnbMemCard_WriteBytesDone = 0U;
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
                if (gEnbMemCard_ErrorState == ENB_MC_ERR_GENERIC) {
                    gEnbMemCard_ErrorState = ENB_MC_ERR_WRITE_FAIL;
                }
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
            gEnbMemCard_RetryCount = 0;
            return ENB_MC_STEP_POLL;

        case 3:
            return EnbMemCard_AdvanceOrCancelClose(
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
                EnbMemCard_StepSyncBackoff();
                return ENB_MC_STEP_POLL;
            }
            if (sync_result == 0) {
                gEnbMemCard_ExistingFileSize = 0U;
            }
            gEnbMemCard_CommandPhase += 1;
            return ENB_MC_STEP_POLL;

        case 5: {
            u32 existing_size = gEnbMemCard_ExistingFileSize;
            u32 total_free_blocks = (u32)gEnbMemCard_SlotFreeSpaceMatrix[port][slot] + ((existing_size + 0x3FFU) >> 10);
            u32 needed_blocks;
            u32 overhead_blocks;

            if (existing_size == 0U && total_free_blocks < (u32)ENB_MC_MIN_FREE_BLOCKS) {
                gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
                gEnbMemCard_ErrorState = ENB_MC_ERR_NO_SYS_SPACE;
                return ENB_MC_STEP_NO_SYS_SPACE;
            }
            overhead_blocks = (existing_size != 0U) ? 0U : 2U;
            needed_blocks = ((u32)gEnbMemCard_RequestSizeOrMode + 0x3FFU) >> 10;
            if ((total_free_blocks - overhead_blocks) < needed_blocks) {
                gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
                gEnbMemCard_ErrorState = ENB_MC_ERR_WRITE_FAIL;
                return ENB_MC_STEP_NO_FILE_SPACE;
            }
            gEnbMemCard_RetryCount = 0;
            gEnbMemCard_CommandPhase = 8;
            return ENB_MC_STEP_POLL;
        }

        case 8: {
            s32 open_flags = (gEnbMemCard_ExistingFileSize != 0U) ? ENB_MC_OPEN_RDWR_EXISTING : ENB_MC_OPEN_RDWR_CREAT;
            return EnbMemCard_AdvanceOrCancelClose(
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
                    EnbMemCard_AbortWithPhase(100);
                    return ENB_MC_STEP_POLL;
                }
                EnbMemCard_StepSyncBackoff();
                return ENB_MC_STEP_POLL;
            }
            gEnbMemCard_OpenFileDesc = sync_result;
            gEnbMemCard_CommandPhase += 1;
            return ENB_MC_STEP_POLL;

        case 10: {
            s32 remaining = gEnbMemCard_RequestSizeOrMode - (s32)gEnbMemCard_WriteBytesDone;
            gEnbMemCard_WriteChunkSize = (remaining <= (s32)ENB_MC_CHUNK_SIZE) ? remaining : (s32)ENB_MC_CHUNK_SIZE;
            gEnbMemCard_RetryCount = 0;
            gEnbMemCard_CommandPhase += 1;
            return ENB_MC_STEP_POLL;
        }

        case 11: {
            const u8 *src_bytes = gEnbMemCard_RequestWriteBuf;
            if ((s32)SCE__sceMcWrite(
                    gEnbMemCard_OpenFileDesc,
                    src_bytes + gEnbMemCard_WriteBytesDone,
                    gEnbMemCard_WriteChunkSize) == 0) {
                gEnbMemCard_CommandPhase += 1;
                return ENB_MC_STEP_POLL;
            }
            if (gEnbMemCard_RetryCount == ENB_MC_MAX_RETRIES) {
                EnbMemCard_AbortWithPhase(100);
                return ENB_MC_STEP_POLL;
            }
            gEnbMemCard_RetryCount += 1;
            return ENB_MC_STEP_POLL;
        }

        case 12:
            if (sceMcSync(1, NULL, &sync_result) == 0) {
                return ENB_MC_STEP_POLL;
            }
            if (sync_result < 0) {
                if (gEnbMemCard_RetryCount == ENB_MC_MAX_RETRIES || sync_result == -8) {
                    EnbMemCard_AbortWithPhase(100);
                    return ENB_MC_STEP_POLL;
                }
                EnbMemCard_StepSyncBackoff();
                return ENB_MC_STEP_POLL;
            }
            gEnbMemCard_WriteBytesDone += (u32)sync_result;
            if (gEnbMemCard_WriteBytesDone < (u32)gEnbMemCard_RequestSizeOrMode) {
                gEnbMemCard_CommandPhase = 10;
            } else {
                gEnbMemCard_CommandPhase += 1;
            }
            return ENB_MC_STEP_POLL;

        case 13:
            if ((s32)SCE__sceMcClose(gEnbMemCard_OpenFileDesc) == 0) {
                gEnbMemCard_CommandPhase += 1;
                return ENB_MC_STEP_POLL;
            }
            if (gEnbMemCard_RetryCount == ENB_MC_MAX_RETRIES) {
                EnbMemCard_AbortWithPhase(100);
                return ENB_MC_STEP_POLL;
            }
            gEnbMemCard_RetryCount += 1;
            return ENB_MC_STEP_POLL;

        case 14:
            if (sceMcSync(1, NULL, &sync_result) == 0) {
                return ENB_MC_STEP_POLL;
            }
            gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
            if (sync_result < 0) {
                if (gEnbMemCard_RetryCount == ENB_MC_MAX_RETRIES) {
                    gEnbMemCard_ErrorState = ENB_MC_ERR_WRITE_FAIL;
                    return sync_result;
                }
                EnbMemCard_StepSyncBackoff();
                return ENB_MC_STEP_POLL;
            }
            gEnbMemCard_ErrorState = ENB_MC_ERR_WRITE_OK;
            return ENB_MC_STEP_DONE;

        case 100:
            if (gEnbMemCard_OpenFileDesc < 0) {
                gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
                gEnbMemCard_ErrorState = ENB_MC_ERR_WRITE_FAIL;
                return ENB_MC_STEP_IO_FAIL;
            }
            gEnbMemCard_CommandPhase += 1;
            gEnbMemCard_RetryCount = 0;
            return ENB_MC_STEP_POLL;

        case 101:
            return EnbMemCard_AdvanceOrCancelClose(
                (s32)SCE__sceMcClose(gEnbMemCard_OpenFileDesc),
                ENB_MC_ERR_WRITE_FAIL,
                ENB_MC_STEP_IO_FAIL);

        case 102:
            if (sceMcSync(1, NULL, &sync_result) != 0) {
                gEnbMemCard_ErrorState = ENB_MC_ERR_WRITE_FAIL;
                return ENB_MC_STEP_IO_FAIL;
            }
            return ENB_MC_STEP_POLL;

        default:
            return ENB_MC_STEP_POLL;
    }
}
