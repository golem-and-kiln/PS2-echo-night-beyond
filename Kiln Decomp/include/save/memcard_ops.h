#ifndef SAVE_MEMCARD_OPS_H
#define SAVE_MEMCARD_OPS_H

#include "types/all_types.h"

s32 EnbMemCard_Init(void);
s32 EnbMemCard_Update(void);
s32 EnbMemCard_StepCheckDir(void);
s32 EnbMemCard_StepMkdir(void);
s32 EnbMemCard_StepChdir(void);
s32 EnbMemCard_StepFormat(void);
s32 EnbMemCard_StepGetDir(void);
s32 EnbMemCard_StepGetInfo(void);
s32 EnbMemCard_PollCardInfoSync(s32 port, s32 slot, s32 *type_out, s32 *free_out, s32 *format_out, s32 state);

#endif /* SAVE_MEMCARD_OPS_H */
