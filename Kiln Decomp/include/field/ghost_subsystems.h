#ifndef FIELD_GHOST_SUBSYSTEMS_H
#define FIELD_GHOST_SUBSYSTEMS_H

#include "types/all_types.h"

#define ENB_WORLD_VOICE_ENTITY_ID 99
#define ENB_FOG_STAT_MSG_ID 0x4E20
#define ENB_FOG_STAT_PARAM 0x4E0001

s32 EnbWorld_DispatchEntityMsg(void *world_raw, s32 target_id, s32 msg_id, s32 param3);
void *EnbWorld_FindEntityById(void *world_raw, s32 target_id);
void *EnbSfxManagerObj_Destroy(void *sfx_raw, s16 delete_flag);
void *EnbSfxActiveSlot_Construct(void *sfx_raw);
void *EnbArrayStorage_ResetZero(void *arr_raw);
void *EnbSfxManager_SetActiveGlobal(void *mgr_raw);
void *EnbWorldSceneRef_Destroy(void *ref_raw, s16 delete_flag);
void *EnbWorldSceneSlotC_Destroy(void *slot_raw, s16 delete_flag);
void *EnbWorldSceneSlotB_Destroy(void *slot_raw, s16 delete_flag);
void *EnbWorldSceneSlotA_Destroy(void *slot_raw, s16 delete_flag);
void *EnbWorldAudioBankGroup_Destroy(void *group_raw, s16 delete_flag);
void *EnbWorldAudioSub38_Destroy(void *sub_raw, s16 delete_flag);
void *EnbWorldTrackSubB_Destroy(void *sub_raw, s16 delete_flag);
void *EnbWorldTrackSubA_Destroy(void *sub_raw, s16 delete_flag);
void *EnbGhostModelBundle_Destroy(void *bundle_raw, s16 delete_flag);
void *EnbGhostEffectSub_Destroy(void *sub_raw, s16 delete_flag);
void *EnbGhostEffectTableCore_Destroy(void *core_raw, s16 delete_flag);
void *EnbGhostSoundPairSub_Destroy(void *sub_raw, s16 delete_flag);
void *EnbGhostEffectHolderSub_Destroy(void *sub_raw, s16 delete_flag);
void *EnbWorldAudioBankGroup_Construct(void *slot_raw);
void *EnbGhostActiveSlot_Destroy(void *slot_raw, s16 delete_flag);
void *EnbWorldAudioSub38_Construct(void *sub_raw);
void *EnbAudioEmitterSlot_DestroyBase(void *slot_raw, s16 delete_flag);
void *EnbAudioVoiceSub_DestroyBase(void *slot_raw, s16 delete_flag);
void *EnbWorldAudioBankGroup_InitSlot(void *slot_raw);
void *EnbGhostStateSub_Construct(void *sub_raw);
void *EnbGhostStateEntry_Construct(void *entry_raw);
const char *EnbGhostDraw_GetDefaultText(void *unused_obj);
s32 EnbGhostDrawRef_Eval(void *ref_raw, const EnbVec3f *local_pos, const EnbVec4f *ray_dir);
void *EnbGhostDrawRef_Init(void *ref_raw, void *target);
void EnbGhostScene_NotifyRenderPass(void *scene_raw, void *render_ctx);
void EnbGhostScene_SetFogDensity(void *scene_raw, s32 flag, f32 duration);

#endif /* FIELD_GHOST_SUBSYSTEMS_H */
