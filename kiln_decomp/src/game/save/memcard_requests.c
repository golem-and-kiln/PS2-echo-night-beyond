/* PS2 Memory Card slot queries and asynchronous command request submitters. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "save/memcard_requests.h"

static s32 EnbMemCard_BeginRequest(
    s32 port,
    s32 slot,
    EnbMemCardCommand command,
    s32 initial_error,
    s32 reset_subphase) {
    if (gEnbMemCard_ActiveCommand != ENB_MC_CMD_NONE) {
        return ENB_MC_REQ_BUSY;
    }
    if (port < 0 || port >= ENB_MC_PORT_MAX || slot < 0 || slot >= ENB_MC_SLOT_MAX) {
        return ENB_MC_REQ_INVALID;
    }
    gEnbMemCard_ActivePortIndex = port;
    gEnbMemCard_ActiveSlotIndex = slot;
    gEnbMemCard_ActiveCommand = (s32)command;
    gEnbMemCard_CommandPhase = 0;
    if (reset_subphase != 0) {
        gEnbMemCard_SubPhase = 0;
    }
    if (initial_error >= 0) {
        gEnbMemCard_ErrorState = initial_error;
    }
    return ENB_MC_REQ_OK;
}

s32 EnbMemCard_GetErrorState(void) {
    return gEnbMemCard_ErrorState;
}

s32 EnbMemCard_GetSlotActive(s32 port, s32 slot) {
    return gEnbMemCard_SlotActiveMatrix[port][slot];
}

s32 EnbMemCard_GetSlotMode(s32 port, s32 slot) {
    return gEnbMemCard_SlotModeMatrix[port][slot];
}

s32 EnbMemCard_CheckSlotSpace(s32 port, s32 slot) {
    s32 free_space = gEnbMemCard_SlotFreeSpaceMatrix[port][slot];

    if (free_space == 0 && gEnbMemCard_SlotModeMatrix[port][slot] == 0) {
        gEnbMemCard_ErrorState = ENB_MC_ERR_NO_CARD;
        return ENB_MC_REQ_INVALID;
    }
    if (free_space < ENB_MC_MIN_FREE_BLOCKS) {
        gEnbMemCard_ErrorState = ENB_MC_ERR_NO_SPACE;
        free_space = 0;
    }
    gEnbMemCard_ErrorState = ENB_MC_ERR_OK;
    return free_space;
}

s32 EnbMemCard_RequestMkdir(s32 port, s32 slot, const char *dir_path) {
    s32 status = EnbMemCard_BeginRequest(port, slot, ENB_MC_CMD_MKDIR, -1, 0);

    if (status == ENB_MC_REQ_OK) {
        gEnbMemCard_RequestPath = dir_path;
    }
    return status;
}

s32 EnbMemCard_RequestFormat(s32 port, s32 slot) {
    return EnbMemCard_BeginRequest(port, slot, ENB_MC_CMD_FORMAT, ENB_MC_ERR_FORMAT_PENDING, 0);
}

s32 EnbMemCard_RequestWriteFile(s32 port, s32 slot, const char *path, const void *data, s32 size) {
    s32 status = EnbMemCard_BeginRequest(port, slot, ENB_MC_CMD_WRITE_FILE, ENB_MC_ERR_WRITE_PENDING, 1);

    if (status == ENB_MC_REQ_OK) {
        gEnbMemCard_RequestPath = path;
        gEnbMemCard_RequestWriteBuf = data;
        gEnbMemCard_RequestSizeOrMode = size;
    }
    return status;
}

s32 EnbMemCard_RequestReadSlot(s32 port, s32 slot, const char *path, void *dst_buf, s32 size) {
    s32 status = EnbMemCard_BeginRequest(port, slot, ENB_MC_CMD_READ_SLOT, ENB_MC_ERR_READ_PENDING, 1);

    if (status == ENB_MC_REQ_OK) {
        gEnbMemCard_RequestPath = path;
        gEnbMemCard_RequestReadBuf = dst_buf;
        gEnbMemCard_RequestSizeOrMode = size;
    }
    return status;
}

s32 EnbMemCard_RequestWriteSlot(s32 port, s32 slot, const char *path, const void *src_buf, s32 size) {
    s32 status = EnbMemCard_BeginRequest(port, slot, ENB_MC_CMD_WRITE_SLOT, ENB_MC_ERR_WRITE_PENDING, 1);

    if (status == ENB_MC_REQ_OK) {
        gEnbMemCard_RequestPath = path;
        gEnbMemCard_RequestWriteBuf = src_buf;
        gEnbMemCard_RequestSizeOrMode = size;
    }
    return status;
}

s32 EnbMemCard_RequestGetDir(
    s32 port,
    s32 slot,
    const char *path,
    s32 mode,
    s32 max_entries,
    void *dir_table) {
    s32 status = EnbMemCard_BeginRequest(port, slot, ENB_MC_CMD_GET_DIR, -1, 0);

    if (status == ENB_MC_REQ_OK) {
        gEnbMemCard_RequestPath = path;
        gEnbMemCard_RequestSizeOrMode = mode;
        gEnbMemCard_RequestMaxEntries = max_entries;
        gEnbMemCard_RequestDirTable = dir_table;
    }
    return status;
}

s32 EnbMemCard_RequestGetInfo(s32 port, s32 slot) {
    return EnbMemCard_BeginRequest(port, slot, ENB_MC_CMD_GET_INFO, -1, 0);
}
