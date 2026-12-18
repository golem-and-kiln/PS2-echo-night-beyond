#ifndef FIELD_WORLD_DESTRUCTORS_H
#define FIELD_WORLD_DESTRUCTORS_H

#include "types/all_types.h"

void *EnbWorld_Destroy(void *self_raw, s16 delete_flag);
void *EnbWorldTrackGroup_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostModelNode_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostModelBind_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostEffectHolder_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostEffectTable_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostRenderUnit_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostStateEntry_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostVmdController_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostTrailSlot_Destroy(void *self_raw, s16 delete_flag);
void *EnbVoiceMemory_Destroy(void *self_raw, s16 delete_flag);
void *EnbVoiceBankSlot_Destroy(void *self_raw, s16 delete_flag);
void *EnbAudioEmitterNode_Destroy(void *self_raw, s16 delete_flag);
void *EnbAudioVoiceSlot_Destroy(void *self_raw, s16 delete_flag);
void *EnbAudioEmitterHolder_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostActiveMgr_Destroy(void *self_raw, s16 delete_flag);
void EnbGhostLayout_DeleteArrayElemSlot1(void *elem_raw);
void *EnbSfxEmitter_Destroy(void *self_raw, s16 delete_flag);
void *EnbSceneTrailMgr_Destroy(void *self_raw, s16 delete_flag);
void *EnbAudioChannelEntry_Destroy(void *self_raw, s16 delete_flag);
void *EnbSceneVmdModelSlot_Destroy(void *self_raw, s16 delete_flag);
void *EnbSceneVmdEffectObj_Destroy(void *self_raw, s16 delete_flag);
void *EnbSceneVmdHandleSlot_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostLayout_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostLightRig_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostPathChain_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostLightNode_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostRenderGroup_Destroy(void *self_raw, s16 delete_flag);
void *EnbGhostRenderSubNode_Destroy(void *self_raw, s16 delete_flag);
void *EnbMapEnvGroup_Destroy(void *self_raw, s16 delete_flag);
void *EnbMapObjSlot_Destroy(void *self_raw, s16 delete_flag);
void EnbWorld_DeleteArrayElemSlot0(void *elem_raw);
void *EnbMapObjSubGroup_Destroy(void *self_raw, s16 delete_flag);

#endif /* FIELD_WORLD_DESTRUCTORS_H */
