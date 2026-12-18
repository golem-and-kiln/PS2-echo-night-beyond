#ifndef ACTOR_GHOST_SCENE_SLOTS_H
#define ACTOR_GHOST_SCENE_SLOTS_H

#include "types/all_types.h"
#include "game_protos.h"
#include "globals.h"

void EnbGhostActor_StepAnimState(void *actor_raw, f32 dt);
void EnbGhostFilterBase_Cleanup(void *filter_raw);
void EnbGhostActor_BindClipBank(void *actor_raw, void *bank_obj_raw, const void *src_slot_raw, void *owner_raw);
const char *EnbGhostActor_GetTypeLabel(void);
void EnbGhostSlot_ResetLink(void *slot_raw);
void EnbGhostSlot_BindBankHeader(EnbGhostSlotLink *slot, void *bank_raw);
void EnbGhostFilterSlot_Cleanup(void *slot_raw);
s32 EnbGhostFilterSlot_ReleaseTarget(EnbGhostFilterSlot *slot);
void EnbGhostActorSub_Init(void *actor_raw);
void EnbGhostScene_ClearPrimaryType(void *scene_raw);
void EnbGhostActor_BindDefaultSlot(EnbGhostSceneCtrl *ctrl);
void EnbGhostActor_ResetSlotState(EnbGhostSceneCtrl *ctrl);
void EnbGhostActor_NoOpSlot(void);
s32 EnbGhostSceneCtrl_HandleMessage(EnbGhostSceneCtrl *ctrl, const s32 *msg_hdr, void *msg_data);
s32 EnbGhostSceneCtrl_ResolveStandPos(EnbGhostSceneCtrl *ctrl, s32 pos_arg);
void EnbGhostActor_StepSlot20(void *actor_raw);
void EnbGhostActor_StepSlot19(void *actor_raw, void *render_ctx);

#endif /* ACTOR_GHOST_SCENE_SLOTS_H */
