#ifndef ENB_FIELD_GHOST_SCENE_OBJ_H
#define ENB_FIELD_GHOST_SCENE_OBJ_H

#include "common.h"
#include "types/all_types.h"

/* 0x00153F80 */
void *EnbGhostSubsys_Destroy(void *self_raw, s16 delete_flag);
/* 0x001540D0 */
void *EnbGhostSubsysEntry_Destroy(void *entry_raw, s16 delete_flag);
/* 0x00154120 */
void EnbGhostCamCtrl_BindTypeMsg(void *ctrl_raw, void **type_id_slot, s32 msg_tag, s32 trigger_flag);
/* 0x00154270 */
void *EnbSceneEntityObj_Destroy(void *obj_raw, s16 delete_flag);
/* 0x00154390 */
void *EnbGhostFilterObj_Construct(void *filter_raw);
/* 0x00154430 */
s32 EnbGhostCamCtrl_TryArmSmoothers(void *ctrl_raw, s32 flag_arg);
/* 0x00154490 */
s32 EnbGhostCamCtrl_LookAtTarget(void *ctrl_raw, const EnbVec4f *target_pos);
/* 0x00154AD0 */
void EnbGhostCamCtrl_ClearTypeSlots(void *ctrl_raw);

#endif
