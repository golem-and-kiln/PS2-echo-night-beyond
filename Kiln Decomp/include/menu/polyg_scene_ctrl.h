#ifndef ENB_MENU_POLYG_SCENE_CTRL_H
#define ENB_MENU_POLYG_SCENE_CTRL_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbPolygActorWrapVtable {
    u32 reserved_00[6];
    void (*set_visible)(void *wrap_obj, u32 active); /* +0x18 */
    u32 reserved_1c[0x0E];
    void *(*get_wrap_obj)(void *actor_obj); /* +0x54 */
} EnbPolygActorWrapVtable;

typedef struct EnbPolygActorObj {
    const EnbPolygActorWrapVtable *vtable; /* +0x00 */
} EnbPolygActorObj;

typedef struct EnbPolygEntityListHead {
    void *list_head; /* +0x00 */
    s32 selected_idx; /* +0x04 */
    u32 reserved_08[8];
    s32 count; /* +0x28 */
} EnbPolygEntityListHead;

typedef struct EnbPolygPadTarget {
    u8 reserved_00[0x50];
    EnbVec4f pos_50; /* +0x50 */
} EnbPolygPadTarget;

typedef struct EnbPolygSceneWork {
    void *env_scene_00; /* +0x00 */
    void *work_owner_04; /* +0x04 */
    EnbPolygEntityListHead *entity_list_08; /* +0x08 */
    EnbPolygPadTarget *cur_pad_0c; /* +0x0C */
    const void *sound_eval_vtable; /* +0x10 */
    void *sound_slot_14; /* +0x14 */
    s32 sound_mode_18; /* +0x18 */
    f32 time_cur_1c; /* +0x1C */
    u8 loop_mode_20; /* +0x20 */
    u8 stop_on_end_21; /* +0x21 */
    u8 pad_22[2];
    u8 reserved_24[0x10];
    s32 stream_handle_34; /* +0x34 */
} EnbPolygSceneWork;

typedef struct EnbPolygSoundEvalStack {
    const void *vtable; /* +0x00 */
    void *sound_slot_04; /* +0x04 */
    s32 sound_mode_08; /* +0x08 */
    f32 time_cur_0c; /* +0x0C */
    u8 loop_mode_10; /* +0x10 */
    u8 stop_on_end_11; /* +0x11 */
    u8 pad_12[2];
} EnbPolygSoundEvalStack;

typedef struct EnbPolygFadeArg {
    f32 duration; /* +0x00 */
    u8 r; /* +0x04 */
    u8 g; /* +0x05 */
    u8 b; /* +0x06 */
    u8 pad_07;
} EnbPolygFadeArg;

typedef struct EnbPolygSelectIdxArg {
    s32 index; /* +0x00 */
} EnbPolygSelectIdxArg;

typedef struct EnbPolygToggleEntityArg {
    u32 active; /* +0x00 */
    const char *entity_name; /* +0x04 */
} EnbPolygToggleEntityArg;

typedef struct EnbPolygStreamCmdArg {
    u32 active; /* +0x00 */
    u32 trigger; /* +0x04 */
    s32 slot_idx; /* +0x08 */
} EnbPolygStreamCmdArg;

typedef struct EnbPolygFogDensityArg {
    s32 flag; /* +0x00 */
    f32 duration; /* +0x04 */
} EnbPolygFogDensityArg;

typedef struct EnbPolygObjectFlagArg {
    s32 flag_val; /* +0x00 */
    s32 suffix_id; /* +0x04 */
} EnbPolygObjectFlagArg;

typedef struct EnbPolygSceneCmdPacket {
    u8 reserved_00[0x0C];
    u16 cmd_id; /* +0x0C */
    u8 pad_0e[2];
    u8 payload[4]; /* +0x10 */
} EnbPolygSceneCmdPacket;

typedef struct EnbPolygVoiceCmdArg {
    u8 cmd_id; /* +0x00 */
    u8 pad_01[3];
    s32 sound_id; /* +0x04 */
    s32 se_mode; /* +0x08 */
    u16 spatial_flag; /* +0x0C */
    u8 pad_0e[2];
} EnbPolygVoiceCmdArg;

typedef struct EnbPolygSoundBankEntry {
    u8 reserved_00[6];
    u8 stream_flag_06; /* +0x06 */
    u8 pad_07;
} EnbPolygSoundBankEntry;

typedef struct EnbPolygVoicePadArg {
    u8 reserved_00[0x0C];
    u32 pad_flag; /* +0x0C */
} EnbPolygVoicePadArg;

typedef struct EnbPolygMapEnvFadeView {
    u8 reserved_00[0x344];
    u8 fade_params[0x14]; /* +0x344 */
} EnbPolygMapEnvFadeView;

typedef struct EnbPolygSubLayout104 {
    u8 reserved_00[0x10];
    s16 pos_x_off; /* +0x10 */
    s16 pos_y_off; /* +0x12 */
    u8 align_mode_off; /* +0x14 */
    u8 pad_15;
    s16 font_size_off; /* +0x16 */
    s16 pos_x_on; /* +0x18 */
    s16 pos_y_on; /* +0x1A */
    u8 align_mode_on; /* +0x1C */
    u8 pad_1d;
    s16 font_size_on; /* +0x1E */
} EnbPolygSubLayout104;

typedef struct EnbPolygCoreEnvSubView {
    u8 reserved_00[0x104];
    const EnbPolygSubLayout104 *sub_layout_104; /* +0x104 */
} EnbPolygCoreEnvSubView;

typedef struct EnbPolygCoreEnvRootView {
    u32 header_word; /* +0x00 */
    const EnbPolygCoreEnvSubView *env_sub_04; /* +0x04 */
} EnbPolygCoreEnvRootView;

typedef struct EnbPolygViewportOverlayView {
    u8 reserved_00[0x200];
    const EnbScreenTexDesc *tex_stack_top; /* +0x200 */
} EnbPolygViewportOverlayView;

typedef struct EnbPolygFsVtable {
    u32 reserved_00[6];
    s32 (*file_exists)(void *self, const char *path); /* +0x18 */
} EnbPolygFsVtable;

typedef struct EnbPolygFsObj {
    const EnbPolygFsVtable *vtable; /* +0x00 */
} EnbPolygFsObj;

typedef struct EnbPolygMovieTexBank {
    const void *vtable; /* +0x00 */
    s32 tex_index; /* +0x04 */
    EnbSceneResourceDatabase res_db; /* +0x08 */
} EnbPolygMovieTexBank;

typedef struct EnbPolygVoiceBank {
    const void *vtable; /* +0x00 */
    s32 state_04; /* +0x04 */
    EnbTextureBank tex_bank; /* +0x08 */
} EnbPolygVoiceBank;

typedef struct EnbPolygPtrList {
    const void *vtable; /* +0x00 */
    u32 reserved_04;
    void **items; /* +0x08 */
    s32 count; /* +0x0C */
} EnbPolygPtrList;

typedef struct EnbPolygTitleDocument {
    const void *vtable; /* +0x0000 */
    const void *sub_vtable_04; /* +0x0004 */
    u8 camera_label[0x810]; /* +0x0008 */
    f32 font_scale_818; /* +0x0818 */
    u8 reserved_81c[0x08];
    s32 label_pos_824; /* +0x0824 */
    u8 reserved_828[0x428];
    u8 sound_core[0x54]; /* +0x0C50 */
    EnbPolygPtrList emitter_holder; /* +0x0CA4 */
    s32 voice_seq; /* +0x0CC0 */
    s32 voice_state_cc4; /* +0x0CC4 */
    const void *fmg_vtable; /* +0x0CC8 */
    EnbResourceDirectory *voice_dir; /* +0x0CCC */
    s32 voice_dir_count; /* +0x0CD0 */
    u8 fmg_owned; /* +0x0CD4 */
    u8 pad_cd5[3];
    u8 fmg_tail[0x20]; /* +0x0CD8 */
    char scene_label[0x20]; /* +0x0CF8 */
    s32 cutscene_idx; /* +0x0D18 */
} EnbPolygTitleDocument;

typedef struct EnbPolygVoiceStepCtx {
    u32 reserved_00; /* +0x00 */
    EnbPolygTitleDocument *doc; /* +0x04 */
} EnbPolygVoiceStepCtx;

typedef struct EnbPolygEntityPtrSlot {
    u32 reserved_00[2];
    void *entity_ptr; /* +0x08 */
} EnbPolygEntityPtrSlot;

typedef struct EnbPolygCamFlagWork {
    u32 vtable_00; /* +0x00 */
    u8 active_flag; /* +0x04 */
    u8 pad_05[3];
} EnbPolygCamFlagWork;

void EnbTitleDocument_OnVoiceStep(void *cb_ctx_raw);
void EnbPolygSceneWork_PostGhostMsg(void *work_raw, void *unused_cmd, void *msg_param);
void EnbPolygSceneWork_StartFogFade(void *work_raw, void *unused_cmd, const void *arg_raw);
void EnbPolygSceneWork_StartWhiteFade(void *work_raw, void *unused_cmd, const void *arg_raw);
void EnbPolygSceneWork_SelectEntityByIdx(void *work_raw, void *unused_cmd, const void *arg_raw);
void EnbPolygSceneWork_ToggleEntity(void *work_raw, void *unused_cmd, const void *arg_raw);
void EnbPolygSceneWork_TriggerStream(void *work_raw, void *unused_cmd, const void *arg_raw);
void EnbPolygSceneWork_SetFogDensity(void *work_raw, void *unused_cmd, const void *arg_raw);
void EnbPolygSceneWork_SetObjectFlags(void *work_raw, void *unused_cmd, const void *arg_raw);
void EnbPolygSceneWork_StopEmitter(void *work_raw);
void EnbPolygSceneWork_DispatchCommand(void *work_raw, const void *cmd_raw);
void EnbPolygSceneWork_Noop(void);
void EnbPolygSceneWork_PlaySound(void *work_raw, const void *arg_raw);
void EnbPolygSceneWork_DispatchVoiceCmd(void *work_raw, const void *cmd_raw);
void EnbPolygSceneWork_VoiceNoop(void);
void EnbTitleSceneWork_StepA(void *obj);
void EnbTitleSceneWork_StepB(void *obj, void *pad_input, void *draw_ctx);
void EnbPolygSceneWork_FlushKeyframesByFlag(void *work_raw, s32 pad_flag);
void EnbPolygSceneWork_StepKeyframes(void *work_raw, f32 dt);
void EnbMovieTex_RenderOverlay(void *tex_bank_raw, void *viewport_raw);
void EnbTitleVoiceBank_Cleanup(void *bank_raw);
s32 EnbTitleVoiceBank_LoadFlashTextures(void *bank_raw, const char *scene_name, s32 count);
void EnbTitleDoc_DrawSubtitle(void *doc_raw, void *viewport_raw);
void EnbTitleDocument_Cleanup(void *doc_raw);
void *EnbTitleDocument_Construct(void *doc_raw);
const void *EnbTitleDocument_GetVersionText(void);
void EnbCamera_ResetFlag(void *cam);
s32 EnbTitleDocList_PushPtr(void *list_raw, void *item_ptr);

#endif
