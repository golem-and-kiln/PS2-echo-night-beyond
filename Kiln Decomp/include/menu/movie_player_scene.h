#ifndef MENU_MOVIE_PLAYER_SCENE_H
#define MENU_MOVIE_PLAYER_SCENE_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbTitleSubSceneMgrVtable {
    u32 rtti_slots[2];
    void *slot_02;
    void *slot_03;
    void *slot_04;
    void *slot_05;
    void *slot_06;
    void *slot_07;
    void *slot_08;
    void *slot_09;
    void *slot_0a;
    void *slot_0b;
    void *slot_0c;
    void (*on_exit_scene)(void *mgr_raw);
} EnbTitleSubSceneMgrVtable;

typedef struct EnbTitleSubSceneCursorVtable {
    u32 rtti_slots[2];
    void *slot_02;
    void *slot_03;
    void *slot_04;
    void *slot_05;
    void *slot_06;
    void (*set_selected)(void *cursor_raw, s32 index);
} EnbTitleSubSceneCursorVtable;

typedef struct EnbTitleSubSceneCursorHost {
    const EnbTitleSubSceneCursorVtable *vtable;
} EnbTitleSubSceneCursorHost;

typedef struct EnbTitleSubSceneMgrObj {
    const EnbTitleSubSceneMgrVtable *vtable;
    const void *sub_vtable;
    u8 base_storage[0x108];
    u8 viewport_storage[0x550];
    u8 cursor_storage[0x170];
    s32 confirm_result;
    s32 chapter_id;
    s32 prompt_kind;
    s32 prompt_msg_id;
    s32 prompt_btn_mode;
    u8 active_prompt_flag;
    u8 transitioning_flag;
    u8 state_bytes[2];
    u32 ptmf_state[3];
    s32 sound_id;
    u8 footer_flag;
    u8 tail_bytes[3];
} EnbTitleSubSceneMgrObj;

typedef struct EnbMoviePlayerObj {
    const void *vtable;
    u8 player_storage[0x1204];
    s32 movie_id;
} EnbMoviePlayerObj;

typedef struct EnbVisionPolygSceneObj {
    const void *vtable;
    u8 header_storage[0x1C];
    void *env_sub;
    u8 body_storage[0x25D0];
    f32 scene_elapsed_sec;
    u8 mid_storage[0x3C];
    void *fade_params;
} EnbVisionPolygSceneObj;

/* 0x002265F0 */ s32 EnbMoviePlayer_LoadTrack(void *player_raw, const void *track_desc_raw);
/* 0x00226740 */ s32 EnbMoviePlayer_OpenTrack(void *player_raw, const void *track_desc_raw, void *emitter_host_raw);
/* 0x002267C0 */ void *EnbTitleSubEntry_Destroy(void *self_raw, s16 delete_flag);
/* 0x00226880 */ void *EnbMoviePlayer_InitVtable(void *player_raw);
/* 0x002268B0 */ void *EnbTitleRenderSlot_Destroy(void *self_raw, s16 delete_flag);
/* 0x00226900 */ void *EnbTitleRenderSlot_Construct(void *slot_raw);
/* 0x00226920 */ void EnbTitleSceneMgr_SubmitSubOverlayThunk(void *sub_raw);
/* 0x00226940 */ void *EnbTitleSceneMgr_DestroyMain(void *mgr_raw, s16 delete_flag);
/* 0x00226AE0 */ void EnbTitleSceneMgr_OpenChapterSelect(void *mgr_raw, s32 chapter_idx, s32 mode);
/* 0x00226EA0 */ void EnbTitleSceneMgr_OpenPrompt(void *mgr_raw, s32 prompt_idx, s32 msg_id, s32 btn_mode);
/* 0x00227150 */ void EnbTitleSceneMgr_OpenConfirmPrompt(void *mgr_raw, s32 prompt_idx);
/* 0x002272E0 */ void EnbTitleSceneMgr_StartSceneTransition(void *mgr_raw);
/* 0x00227320 */ void EnbTitleSceneMgr_ResetFadeState(void *mgr_raw);
/* 0x00227360 */ void EnbTitleSceneMgr_DrawMain(void *mgr_raw, void *viewport_raw);
/* 0x00227410 */ void EnbTitleSceneMgr_StepViewportThunk(void *mgr_raw, void *pad_input, f32 dt);
/* 0x00227420 */ void EnbTitleSceneMgr_BeginFadeOut(void *mgr_raw, void *pad_input, f32 dt);
/* 0x002274B0 */ void EnbTitleSceneMgr_HandleConfirm(void *mgr_raw, void *pad_input, f32 dt);
/* 0x00227600 */ void EnbTitleSceneMgr_StepState(void *mgr_raw, f32 dt);
/* 0x00227720 */ void EnbTitleSub_Cleanup(void *mgr_raw);
/* 0x00227780 */ void EnbTitleSceneMgr_CleanupSlot05(void *mgr_raw);
/* 0x002277E0 */ void EnbTitleSceneMgr_EnterScene(void *mgr_raw);
/* 0x00227870 */ void *EnbMenu_MoviePlayer_Construct(void *player_raw, s32 a1, s32 a2, s32 a3);
/* 0x00227A20 */ void *EnbTitleSceneMgr_ConstructDefault(void *mgr_raw);
/* 0x00227BA0 */ void EnbTitleSceneMgr_OnChoiceTimeout(void *mgr_raw, s32 expected_id);
/* 0x00227BF0 */ void EnbTitleSceneMgr_SetChoiceZeroSlotA(void *mgr_raw);
/* 0x00227C20 */ void EnbTitleSceneMgr_SetChoiceOneSlotA(void *mgr_raw);
/* 0x00227C50 */ void EnbTitleSceneMgr_SetChoiceZeroSlotB(void *mgr_raw);
/* 0x00227C80 */ void EnbTitleSceneMgr_SetChoiceOneSlotB(void *mgr_raw);
/* 0x00227CB0 */ void EnbTitleSceneMgr_SetChoiceZeroSlotC(void *mgr_raw);
/* 0x00227CE0 */ void EnbTitleSceneMgr_SetChoiceOneSlotC(void *mgr_raw);
/* 0x00227D10 */ void EnbTitleSceneMgr_SetChoiceZeroSlotD(void *mgr_raw);
/* 0x00227D40 */ void EnbTitleSceneMgr_SetChoiceOneSlotD(void *mgr_raw);
/* 0x00227D70 */ const char *EnbTitleSceneMgr_GetTypeTag(void *mgr_raw);
/* 0x00227D80 */ void EnbTitleSceneMgr_DrawSubThunk(void *sub_raw, void *viewport_raw);
/* 0x00227D90 */ void *EnbTitleSceneMgr_DestroySubThunk(void *sub_raw, s16 delete_flag);

/* 0x00227DA0 */ s32 EnbVisionPolygScene_CanActivate(void *scene_raw);
/* 0x00227DB0 */ s32 EnbVisionPolygScene_CheckTrigger(void *scene_raw);
/* 0x00227DC0 */ s32 EnbVisionPolygScene_IsReady(void *scene_raw);
/* 0x00227DD0 */ s32 EnbVisionPolygScene_GetModeFlag(void *scene_raw);
/* 0x00227DE0 */ s32 EnbVisionPolygScene_HasPendingEvent(void *scene_raw);
/* 0x00227DF0 */ void EnbVisionPolygScene_StartFade(void *scene_raw, const void *duration_ptr);
/* 0x00227E60 */ void EnbVisionPolygScene_SetWorldMatrix(void *scene_raw, const void *cam_mat_raw);
/* 0x00227EA0 */ void EnbVisionPolygScene_UpdateFrustum(void *scene_raw, const void *cam_mat_raw);
/* 0x00227EE0 */ void EnbVisionPolygScene_StopAudioAndReset(void *scene_raw);
/* 0x00227F40 */ void EnbVisionPolygScene_ApplyAspectScale(void *scene_raw, const void *cam_cfg_raw);
/* 0x00227FE0 */ void EnbVisionPolygScene_StepOverlay(void *scene_raw, void *pad_input, void *draw_ctx);


#endif /* MENU_MOVIE_PLAYER_SCENE_H */
