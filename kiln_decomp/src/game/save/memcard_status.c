/* PS2 Memory Card error status resolution and state updates. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "save/memcard_status.h"

s32 EnbMemCard_ResolveStatus(s32 status_code) {
    s32 row_index = gEnbMemCard_ActivePortIndex;
    s32 col_index = gEnbMemCard_ActiveSlotIndex;

    if (status_code >= 0) {
        s32 slot_active = gEnbMemCard_SlotActiveMatrix[row_index][col_index];
        s32 slot_mode = gEnbMemCard_SlotModeMatrix[row_index][col_index];

        if (slot_active != 0) {
            return (slot_mode == 3) ? 1 : 0;
        }
        return (slot_mode == 3) ? 1 : 3;
    }
    if (status_code == -1) {
        return (gEnbMemCard_SlotModeMatrix[row_index][col_index] == 3) ? 1 : 2;
    }
    if (status_code == -2) {
        return (gEnbMemCard_SlotModeMatrix[row_index][col_index] == 3) ? 1 : 4;
    }
    if (status_code < -10 || status_code == -5) {
        return 1;
    }
    return 100;
}

void EnbMemCard_UpdateErrorState(s32 status_code) {
    if (status_code >= 0) {
        gEnbMemCard_ErrorState = 0;
        return;
    }
    switch (status_code) {
        case -2:
            gEnbMemCard_ErrorState = 3;
            break;
        case -3:
            gEnbMemCard_ErrorState = 30;
            break;
        case -4:
        case -5:
        case -7:
            gEnbMemCard_ErrorState = 100;
            break;
        default:
            gEnbMemCard_ErrorState = (status_code < -10) ? 1 : 100;
            break;
    }
}
