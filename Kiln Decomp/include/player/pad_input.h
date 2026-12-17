#ifndef PLAYER_PAD_INPUT_H
#define PLAYER_PAD_INPUT_H

#include "types/all_types.h"

u8 EnbPad_GetSlotModeState(s32 port, s32 slot);
s32 EnbPad_RequestPressMode(s32 port, s32 slot);
void EnbPad_RequestMainMode(s32 port, s32 slot, u8 lock_mode);
void EnbPad_SetActuatorMotor(s32 port, s32 slot, u8 strength);
void EnbPad_ConfigureRepeat(s32 port, s32 slot, u16 mask, u8 initial_delay, u8 repeat_interval);
EnbPadData *EnbPad_GetSlotData(s32 port, s32 slot);
void EnbPad_UpdateAll(void);
s32 EnbPad_OpenPort(s32 port, s32 slot);
s32 EnbPad_InitAll(void);
void EnbPad_UpdateRepeatState(EnbPadSlot *pad);

#endif /* PLAYER_PAD_INPUT_H */
