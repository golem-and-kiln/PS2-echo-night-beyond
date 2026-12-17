#ifndef FIELD_MAIN_GAME_NODE_DTORS_H
#define FIELD_MAIN_GAME_NODE_DTORS_H

#include "common.h"
#include "types/all_types.h"

const void *EnbMainGameSceneMgr_GetPrimaryMsgMap(void);
void *EnbMainGameResNode_Destroy(void *self_raw, s16 delete_flag);
void *EnbMainGameBaseNode_Destroy(void *self_raw, s16 delete_flag);
void *EnbMainGameDerivedNode_Destroy(void *self_raw, s16 delete_flag);
void *EnbMainGameListNode_Destroy(void *self_raw, s16 delete_flag);
void *EnbMainGameOwnedBufNode_Destroy(void *self_raw, s16 delete_flag);
void EnbMainGameTimer_ClearBounds(void *self_raw, void *out_rect_raw);
void *EnbMainGameTimer_GetAnchorPtr(void *self_raw);
u32 EnbMainGameState_IsBusyOrClosing(const void *state_raw);
s32 EnbMainGameState_GetActiveSlot(const void *state_raw);
s32 EnbMainGameState_GetInvalidSlot(void *self_raw);
void *EnbMainGameCamScene_Destroy(void *self_raw, s16 delete_flag);
void *EnbMainGameCamChild_Destroy(void *self_raw, s16 delete_flag);

#endif /* FIELD_MAIN_GAME_NODE_DTORS_H */
