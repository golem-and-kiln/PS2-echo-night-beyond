#ifndef ENB_FIELD_SCENE_VTABLE_DTORS_H
#define ENB_FIELD_SCENE_VTABLE_DTORS_H

#include "common.h"
#include "types/all_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 0x00182950 */
s32 EnbMapProbe_IsEnabled(void);

/* 0x00182960 */
void *EnbGhostVmdSlotA_Destroy(void *self_raw, s16 delete_flag);

/* 0x00182A00 */
void *EnbGhostVmdSlotB_Destroy(void *self_raw, s16 delete_flag);

/* 0x00182A50 */
void *EnbGhostVmdSlotC_Destroy(void *self_raw, s16 delete_flag);

/* 0x00182AB0 */
void *EnbGhostVmdSlotD_Destroy(void *self_raw, s16 delete_flag);

/* 0x00182B00 */
void *EnbGhostVmdSlotE_Destroy(void *self_raw, s16 delete_flag);

/* 0x00182B60 */
void *EnbSceneVtable_VoiceBankSlotDestroy(void *self_raw, s16 delete_flag);

/* 0x00182BC0 */
void *EnbGhostEffectSlot_Destroy(void *self_raw, s16 delete_flag);

/* 0x00182C10 */
void EnbGhostEffectSlot_UpdateNoop(void);

/* 0x00182C20 */
void EnbGhostEffectSlot_ResetNoop(void);

/* 0x00182C30 */
void EnbGhostEffectSlot_DrawNoop(void);

/* 0x00182C40 */
void *EnbSceneVtable_GhostEffectSubDestroy(void *self_raw, s16 delete_flag);

/* 0x00182CA0 */
void *EnbGhostModelNodeA_Destroy(void *self_raw, s16 delete_flag);

/* 0x00182CF0 */
void *EnbGhostModelNodeB_Destroy(void *self_raw, s16 delete_flag);

/* 0x00182D50 */
void *EnbDrawNodeSubA_Destroy(void *self_raw, s16 delete_flag);

/* 0x00182DB0 */
void *EnbDrawNodeSubB_Destroy(void *self_raw, s16 delete_flag);

/* 0x00182E10 */
void *EnbDrawNodeSubC_Destroy(void *self_raw, s16 delete_flag);

/* 0x00182E70 */
void *EnbDrawNodeSubD_Destroy(void *self_raw, s16 delete_flag);

/* 0x00182ED0 */
void EnbGhostRayQuery_BaseCleanupNoop(void);

/* 0x00182EE0 */
void EnbGhostRayQuery_PrepareNoop(void);

/* 0x00182EF0 */
void EnbGhostRayQuery_ExecuteNoop(void);

/* 0x00182F00 */
void EnbCallbackRelay_Invoke(void *relay_raw);

#ifdef __cplusplus
}
#endif

#endif /* ENB_FIELD_SCENE_VTABLE_DTORS_H */
