#ifndef SAVE_MEMCARD_STATUS_H
#define SAVE_MEMCARD_STATUS_H

#include "types/all_types.h"

s32 EnbMemCard_ResolveStatus(s32 status_code);
void EnbMemCard_UpdateErrorState(s32 status_code);

#endif /* SAVE_MEMCARD_STATUS_H */
