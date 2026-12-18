#ifndef ENB_FIELD_SCENE_DISPATCH_MGR_H
#define ENB_FIELD_SCENE_DISPATCH_MGR_H

#include "common.h"
#include "types/all_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 0x001843C0 */
void *EnbEcho3SceneManager_Destroy(void *self_raw, s16 delete_flag);

/* 0x00184570 */
void *EnbStartCheckScene_Destroy(void *self_raw, s16 delete_flag);

/* 0x00184710 */
void *EnbStaySceneSlotList_Destroy(void *self_raw, s16 delete_flag);

/* 0x00184780 */
void *EnbSceneVmdGroup_Destroy(void *self_raw, s16 delete_flag);

/* 0x00184840 */
void *EnbFromLogoScene_Destroy(void *self_raw, s16 delete_flag);

/* 0x00184970 */
void EnbFromLogoBindSlot_Cleanup(void *slot_raw);

/* 0x001849B0 */
void *EnbMovieScene_Destroy(void *self_raw, s16 delete_flag);

/* 0x00184AB0 */
void *EnbTitleSceneManager_Destroy(void *self_raw, s16 delete_flag);

/* 0x00184BB0 */
void *EnbMainGameSceneManager_Destroy(void *self_raw, s16 delete_flag);

/* 0x00184D80 */
void EnbEcho3SceneManager_GotoTitleA(void *mgr_raw);

/* 0x00184DA0 */
void EnbEcho3SceneManager_GotoFromLogoA(void *mgr_raw);

/* 0x00184DC0 */
void EnbEcho3SceneManager_GotoTitleB(void *mgr_raw);

/* 0x00184DE0 */
void EnbEcho3SceneManager_GotoFromLogoB(void *mgr_raw);

/* 0x00184E00 */
void EnbEcho3SceneManager_GotoMainGame(void *mgr_raw);

/* 0x00184E20 */
void EnbEcho3SceneManager_GotoTitleC(void *mgr_raw);

/* 0x00184E40 */
void EnbEcho3SceneManager_GotoMovie(void *mgr_raw);

/* 0x00184E60 */
void EnbEcho3SceneManager_GotoTitleD(void *mgr_raw);

/* 0x00184E80 */
void EnbEcho3SceneManager_GotoFromLogoCheckFlag(void *mgr_raw);

/* 0x00184EB0 */
void EnbEcho3SceneManager_UpdateDispatch(void *mgr_raw);

/* 0x00184EC0 */
void EnbEcho3SceneManager_RebuildAllScenes(void *mgr_raw);

/* 0x00185230 */
EnbSceneController *EnbSceneController_Construct(EnbSceneController *ctrl, EnbDocument *doc);

/* 0x001852D0 */
void *EnbSceneStateBase_Destroy(void *self_raw, s16 delete_flag);

/* 0x001853B0 */
const void *EnbEcho3SceneManager_GetTypeInfo(void);

/* 0x001853C0 */
void *EnbStayDataFullSub_Destroy(void *self_raw, s16 delete_flag);

/* 0x00185510 */
void *EnbEcho3SceneApp_Destroy(void *self_raw, s16 delete_flag);

/* 0x001855C0 */
void EnbEcho3SceneManager_InitSubThunk(void *sub_raw);

/* 0x001855D0 */
void *EnbEcho3SceneManager_DestroySubThunk(void *sub_raw, s16 delete_flag);

#ifdef __cplusplus
}
#endif

#endif /* ENB_FIELD_SCENE_DISPATCH_MGR_H */
