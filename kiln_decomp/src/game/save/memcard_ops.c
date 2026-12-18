/* PS2 Memory Card initialization and asynchronous directory/format step handlers. */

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
#include "save/memcard_io.h"
#include "save/memcard_slots.h"
#include "save/memcard_status.h"

static s32 EnbMemCard_HandleIssueResult(s32 call_status, s32 fail_error, s32 fail_return) {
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

static s32 EnbMemCard_RetryOrFail(s32 sync_result, s32 fail_error) {
    if (gEnbMemCard_RetryCount == ENB_MC_MAX_RETRIES) {
        gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
        gEnbMemCard_ErrorState = fail_error;
        return sync_result;
    }
    gEnbMemCard_RetryCount += 1;
    gEnbMemCard_CommandPhase -= 1;
    return ENB_MC_STEP_POLL;
}

s32 EnbMemCard_Init(void) {
    s32 init_res = (s32)sceMcInit();

    if (init_res == 0) {
        s32 port;
        s32 slot;

        gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
        gEnbMemCard_CommandPhase = 0;
        for (port = 0; port < 2; port++) {
            for (slot = 0; slot < 4; slot++) {
                gEnbMemCard_SlotStatusMatrix[port][slot] = 0;
            }
        }
    }
    return init_res;
}

s32 EnbMemCard_Update(void) {
    s32 step_result;

    switch (gEnbMemCard_ActiveCommand) {
        case ENB_MC_CMD_NONE:
            return ENB_MC_CMD_NONE;
        case ENB_MC_CMD_GET_INFO:
            step_result = EnbMemCard_StepGetInfo();
            break;
        case ENB_MC_CMD_GET_DIR:
            step_result = EnbMemCard_StepGetDir();
            break;
        case ENB_MC_CMD_WRITE_SLOT:
            step_result = EnbMemCard_StepWriteSlot();
            break;
        case ENB_MC_CMD_READ_SLOT:
            step_result = EnbMemCard_StepReadSlot();
            break;
        case ENB_MC_CMD_WRITE_FILE:
            step_result = EnbMemCard_StepWriteFile();
            break;
        case ENB_MC_CMD_COPY_HOST_FILE:
            step_result = EnbMemCard_StepCopyHostFile();
            break;
        case ENB_MC_CMD_FORMAT:
            step_result = EnbMemCard_StepFormat();
            break;
        case ENB_MC_CMD_CHDIR:
            step_result = EnbMemCard_StepChdir();
            break;
        case ENB_MC_CMD_MKDIR:
            step_result = EnbMemCard_StepMkdir();
            break;
        case ENB_MC_CMD_READ_FILE:
            step_result = EnbMemCard_StepReadFile();
            break;
        case ENB_MC_CMD_CHECK_DIR:
            step_result = EnbMemCard_StepCheckDir();
            break;
        default:
            step_result = ENB_MC_REQ_INVALID;
            break;
    }

    if (step_result < 0) {
        gEnbMemCard_CommandPhase = 0;
        if (gEnbMemCard_ActiveCommand != ENB_MC_CMD_NONE) {
            gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
            return step_result;
        }
        return ENB_MC_STEP_GENERIC_FAIL;
    }
    if (step_result > 0) {
        gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
        gEnbMemCard_CommandPhase = 0;
        return ENB_MC_REQ_OK;
    }
    return gEnbMemCard_ActiveCommand;
}

s32 EnbMemCard_StepCheckDir(void) {
    s32 port = gEnbMemCard_ActivePortIndex;
    s32 slot = gEnbMemCard_ActiveSlotIndex;

    if (gEnbMemCard_CommandPhase == 0) {
        gEnbMemCard_CommandPhase = 1;
        gEnbMemCard_RetryCount = 0;
        return ENB_MC_STEP_POLL;
    }
    if (gEnbMemCard_CommandPhase == 1) {
        s32 rc = (s32)SCE__sceMcGetDir(port, slot, gEnbMemCard_RequestPath, 0, 1, gEnbMemCard_DirEntryScratch);
        return EnbMemCard_HandleIssueResult(rc, ENB_MC_ERR_GENERIC, ENB_MC_STEP_ERR);
    }
    if (gEnbMemCard_CommandPhase == 2) {
        s32 sync_result = 0;

        if (sceMcSync(1, NULL, &sync_result) == 0) {
            return ENB_MC_STEP_POLL;
        }
        if (sync_result < 0) {
            if (gEnbMemCard_RetryCount == ENB_MC_MAX_RETRIES) {
                gEnbMemCard_ErrorState = (sync_result == -2) ? ENB_MC_ERR_NOT_FOUND : ENB_MC_ERR_GENERIC;
                return sync_result;
            }
            gEnbMemCard_RetryCount += 1;
            gEnbMemCard_CommandPhase -= 1;
            return ENB_MC_STEP_POLL;
        }
        if (sync_result > 0) {
            gEnbMemCard_ErrorState = ENB_MC_ERR_DIR_EXISTS;
        } else {
            gEnbMemCard_ErrorState = ENB_MC_ERR_DIR_MISSING;
        }
        gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
        return ENB_MC_STEP_DONE;
    }
    return ENB_MC_STEP_POLL;
}

s32 EnbMemCard_StepMkdir(void) {
    s32 port = gEnbMemCard_ActivePortIndex;
    s32 slot = gEnbMemCard_ActiveSlotIndex;

    if (gEnbMemCard_CommandPhase == 0) {
        gEnbMemCard_CommandPhase = 1;
        gEnbMemCard_RetryCount = 0;
        return ENB_MC_STEP_POLL;
    }
    if (gEnbMemCard_CommandPhase == 1) {
        s32 rc = (s32)sceMcMkdir(port, slot, gEnbMemCard_RequestPath);
        return EnbMemCard_HandleIssueResult(rc, ENB_MC_ERR_GENERIC, ENB_MC_STEP_ABORT);
    }
    if (gEnbMemCard_CommandPhase == 2) {
        s32 sync_result = 0;

        if (sceMcSync(1, NULL, &sync_result) == 0) {
            return ENB_MC_STEP_POLL;
        }
        if (sync_result == 0) {
            gEnbMemCard_ErrorState = ENB_MC_ERR_OK;
            gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
            return ENB_MC_STEP_DONE;
        }
        return EnbMemCard_RetryOrFail(sync_result, ENB_MC_ERR_GENERIC);
    }
    return ENB_MC_STEP_POLL;
}

s32 EnbMemCard_StepChdir(void) {
    s32 port = gEnbMemCard_ActivePortIndex;
    s32 slot = gEnbMemCard_ActiveSlotIndex;

    if (gEnbMemCard_CommandPhase == 0) {
        gEnbMemCard_CommandPhase = 1;
        gEnbMemCard_RetryCount = 0;
        return ENB_MC_STEP_POLL;
    }
    if (gEnbMemCard_CommandPhase == 1) {
        s32 rc = (s32)SCE__sceMcChdir(port, slot, gEnbMemCard_RequestPath, gEnbMemCard_CurrentDirBuf);
        return EnbMemCard_HandleIssueResult(rc, ENB_MC_ERR_GENERIC, ENB_MC_STEP_ABORT);
    }
    if (gEnbMemCard_CommandPhase == 2) {
        s32 sync_result = 0;

        if (sceMcSync(1, NULL, &sync_result) == 0) {
            return ENB_MC_STEP_POLL;
        }
        if (sync_result == 0) {
            gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
            gEnbMemCard_ErrorState = ENB_MC_ERR_OK;
            return ENB_MC_STEP_DONE;
        }
        {
            s32 fail_err = (sync_result == -2) ? ENB_MC_ERR_NOT_FOUND : ENB_MC_ERR_GENERIC;
            return EnbMemCard_RetryOrFail(sync_result, fail_err);
        }
    }
    return ENB_MC_STEP_POLL;
}

s32 EnbMemCard_StepFormat(void) {
    s32 port = gEnbMemCard_ActivePortIndex;
    s32 slot = gEnbMemCard_ActiveSlotIndex;

    if (gEnbMemCard_CommandPhase == 0) {
        gEnbMemCard_CommandPhase = 1;
        gEnbMemCard_RetryCount = 0;
        return ENB_MC_STEP_POLL;
    }
    if (gEnbMemCard_CommandPhase == 1) {
        s32 rc = (s32)SCE__sceMcFormat(port, slot);
        return EnbMemCard_HandleIssueResult(rc, ENB_MC_ERR_FORMAT_FAIL, ENB_MC_STEP_ABORT);
    }
    if (gEnbMemCard_CommandPhase == 2) {
        s32 sync_result = 0;

        if (sceMcSync(1, NULL, &sync_result) == 0) {
            return ENB_MC_STEP_POLL;
        }
        if (sync_result == 0) {
            gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
            gEnbMemCard_ErrorState = ENB_MC_ERR_FORMAT_OK;
            return ENB_MC_STEP_DONE;
        }
        return EnbMemCard_RetryOrFail(sync_result, ENB_MC_ERR_FORMAT_FAIL);
    }
    return ENB_MC_STEP_POLL;
}

s32 EnbMemCard_StepGetDir(void) {
    s32 port = gEnbMemCard_ActivePortIndex;
    s32 slot = gEnbMemCard_ActiveSlotIndex;

    if (gEnbMemCard_CommandPhase == 0) {
        gEnbMemCard_CommandPhase = 1;
        gEnbMemCard_RetryCount = 0;
        return ENB_MC_STEP_POLL;
    }
    if (gEnbMemCard_CommandPhase == 1) {
        s32 rc = (s32)SCE__sceMcGetDir(
            port,
            slot,
            gEnbMemCard_RequestPath,
            gEnbMemCard_RequestSizeOrMode,
            gEnbMemCard_RequestMaxEntries,
            gEnbMemCard_RequestDirTable);
        return EnbMemCard_HandleIssueResult(rc, ENB_MC_ERR_GENERIC, ENB_MC_STEP_ERR);
    }
    if (gEnbMemCard_CommandPhase == 2) {
        s32 sync_result = 0;

        if (sceMcSync(1, NULL, &sync_result) == 0) {
            return ENB_MC_STEP_POLL;
        }
        if (sync_result < 0) {
            if (gEnbMemCard_RetryCount == ENB_MC_MAX_RETRIES) {
                gEnbMemCard_ErrorState = (sync_result == -2) ? ENB_MC_ERR_NOT_FOUND : ENB_MC_ERR_GENERIC;
                return sync_result;
            }
            gEnbMemCard_RetryCount += 1;
            gEnbMemCard_CommandPhase -= 1;
            return ENB_MC_STEP_POLL;
        }
        gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
        gEnbMemCard_ErrorState = ENB_MC_ERR_OK;
        gEnbMemCard_LastSyncResult = sync_result;
        return ENB_MC_STEP_DONE;
    }
    {
        s32 sync_result = 0;

        if (sceMcSync(1, NULL, &sync_result) != 0) {
            gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
            gEnbMemCard_ErrorState = ENB_MC_ERR_GENERIC;
            return ENB_MC_STEP_ERR;
        }
    }
    return ENB_MC_STEP_POLL;
}

s32 EnbMemCard_StepGetInfo(void) {
    s32 port = gEnbMemCard_ActivePortIndex;
    s32 slot = gEnbMemCard_ActiveSlotIndex;

    if (gEnbMemCard_CommandPhase == 0) {
        gEnbMemCard_CommandPhase = 1;
        gEnbMemCard_RetryCount = 0;
        return ENB_MC_STEP_POLL;
    }
    if (gEnbMemCard_CommandPhase == 1) {
        s32 rc = (s32)SCE__sceMcGetInfo(
            port,
            slot,
            &gEnbMemCard_SlotModeMatrix[port][slot],
            &gEnbMemCard_SlotFreeSpaceMatrix[port][slot],
            &gEnbMemCard_SlotActiveMatrix[port][slot]);
        if (rc == 0) {
            gEnbMemCard_CommandPhase += 1;
            return ENB_MC_STEP_POLL;
        }
        if (gEnbMemCard_RetryCount == ENB_MC_MAX_RETRIES) {
            gEnbMemCard_ErrorState = ENB_MC_ERR_GENERIC;
            return ENB_MC_STEP_ABORT;
        }
        gEnbMemCard_RetryCount += 1;
        return ENB_MC_STEP_POLL;
    }
    if (gEnbMemCard_CommandPhase == 2) {
        s32 sync_result = 0;

        if (sceMcSync(1, NULL, &sync_result) == 0) {
            return ENB_MC_STEP_POLL;
        }
        gEnbMemCard_SlotStatusMatrix[port][slot] = sync_result;
        if (sync_result < 0 && sync_result < -10) {
            if (gEnbMemCard_RetryCount == ENB_MC_MAX_RETRIES) {
                gEnbMemCard_ErrorState = EnbMemCard_ResolveStatus(sync_result);
                return ENB_MC_STEP_ABORT;
            }
            gEnbMemCard_RetryCount += 1;
            gEnbMemCard_CommandPhase -= 1;
            return ENB_MC_STEP_POLL;
        }
        gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
        gEnbMemCard_ErrorState = EnbMemCard_ResolveStatus(sync_result);
        return (gEnbMemCard_ErrorState != ENB_MC_ERR_OK) ? ENB_MC_STEP_ABORT : ENB_MC_STEP_DONE;
    }
    {
        s32 sync_result = 0;

        if (sceMcSync(1, NULL, &sync_result) != 0) {
            gEnbMemCard_ActiveCommand = ENB_MC_CMD_NONE;
            gEnbMemCard_ErrorState = ENB_MC_ERR_GENERIC;
            return ENB_MC_STEP_ABORT;
        }
    }
    return ENB_MC_STEP_POLL;
}

s32 EnbMemCard_PollCardInfoSync(
    s32 port,
    s32 slot,
    s32 *type_out,
    s32 *free_out,
    s32 *format_out,
    s32 state) {
    s32 sync_result = 0;

    switch (state) {
        case 0:
        case 2:
        case 4:
            if ((s32)SCE__sceMcGetInfo(port, slot, type_out, free_out, format_out) == 0) {
                return state + 1;
            }
            return (state == 4) ? -100 : (state + 2);
        case 1:
        case 3:
            if (sceMcSync(1, NULL, &sync_result) == 0) {
                return state;
            }
            return (sync_result == 0) ? (state + 1) : sync_result;
        case 5:
            if (sceMcSync(1, NULL, &sync_result) == 0) {
                return state;
            }
            gEnbMemCard_SlotStatusMatrix[port][slot] = sync_result;
            return sync_result;
        default:
            return state;
    }
}
