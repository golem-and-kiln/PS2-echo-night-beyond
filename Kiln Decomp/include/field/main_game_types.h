#ifndef FIELD_MAIN_GAME_TYPES_H
#define FIELD_MAIN_GAME_TYPES_H

#include "common.h"
#include "types/all_types.h"

/* Cluster-local views for Super-Wave H Cluster C3 (MainGame & Sub-Scenes). */

typedef struct EnbMainGameDestructibleVtable {
    u32 reserved_00;
    u32 reserved_04;
    void *(*destroy)(void *self, s16 delete_flag);
} EnbMainGameDestructibleVtable;

typedef struct EnbMainGameDestructible {
    const EnbMainGameDestructibleVtable *vtable;
} EnbMainGameDestructible;

typedef struct EnbMainGameActorNameVtable {
    u32 reserved_00[17];
    const char *(*get_name)(void *self); /* +0x44 */
} EnbMainGameActorNameVtable;

typedef struct EnbMainGameActorNameObj {
    const EnbMainGameActorNameVtable *vtable;
} EnbMainGameActorNameObj;

typedef struct EnbMainGameSceneNodeVtable {
    u32 reserved_00[2];
    void *(*destroy)(void *self, s16 delete_flag); /* +0x08 */
    void (*on_draw_slot3)(void *self, void *vp);    /* +0x0C */
    s32 (*handle_msg)(void *self, s32 a1, s32 a2, s32 a3, s32 a4); /* +0x10 */
    u32 reserved_14;
    void (*on_draw_slot6)(void *self, void *vp);    /* +0x18 */
    u32 reserved_1c[3];
    void (*on_step)(void *self);                    /* +0x28 */
    void (*on_draw_slotb)(void *self, void *vp);    /* +0x2C */
    u32 reserved_30;
    void (*on_slot_34)(void *self);                 /* +0x34 */
    u32 reserved_38[3];
    const char *(*get_label)(void *self);           /* +0x44 */
    u32 reserved_48;
    s32 (*get_drama_state)(void *self);             /* +0x4C */
    u32 reserved_50[2];
    void *(*get_target_ptr)(void *self);            /* +0x58 */
} EnbMainGameSceneNodeVtable;

typedef struct EnbMainGameStepDtVtable {
    u32 reserved_00[10];
    void (*on_step)(void *self, f32 dt);            /* +0x28 */
} EnbMainGameStepDtVtable;

typedef struct EnbMainGameStepDtNode {
    const EnbMainGameStepDtVtable *vtable;
} EnbMainGameStepDtNode;

typedef struct EnbMainGameSceneNode {
    const EnbMainGameSceneNodeVtable *vtable;
} EnbMainGameSceneNode;

typedef struct EnbMainGameEnvCamCfg {
    u8 reserved_00[0x2C];
    f32 fov_rad; /* +0x2C */
} EnbMainGameEnvCamCfg;

typedef struct EnbMainGameEnvFadeCfg {
    u8 reserved_00[0x78];
    s32 fade_frames; /* +0x78 */
    f32 fade_alpha;  /* +0x7C */
} EnbMainGameEnvFadeCfg;

typedef struct EnbMainGameMapEnvView {
    u8 reserved_00[0x378];
    void *capture_img_378;
} EnbMainGameMapEnvView;

typedef struct EnbMainGameEnvView {
    u8 reserved_00[0x74];
    const EnbMainGameEnvFadeCfg *fade_cfg_74; /* +0x74 */
    u8 reserved_78[0x3C];
    const EnbMainGameEnvCamCfg *cam_cfg_b4;   /* +0xB4 */
} EnbMainGameEnvView;

typedef struct EnbMainGameSceneListEntry {
    EnbMainGameSceneNode *scene_ptr;
    u32 tag_word;
} EnbMainGameSceneListEntry;

typedef struct EnbMainGameSceneList {
    const void *vtable;
    EnbMainGameSceneListEntry *entries;
    u32 count;
    u32 capacity;
    EnbMainGameSceneListEntry inline_entries[8];
} EnbMainGameSceneList;

typedef struct EnbMainGameLinkList {
    const void *vtable;
    void *items;
    u32 count;
    u32 capacity;
    u8 inline_storage[0x80];
} EnbMainGameLinkList;

typedef struct EnbMainGameVoiceTail {
    const void *vtable;
    u32 emitter_state;
    const void *sub_vtable;
    u8 reserved_0c[0x24];
    const void *holder_vtable_30;
    const void *holder_sub_vtable_34;
    void *holder_tail_ptr_38;
    u32 holder_flags_3c;
    u32 holder_state_40;
} EnbMainGameVoiceTail;

typedef struct EnbMainGameVoiceItem {
    const void *vtable;
    u32 item_tag_04;
    u32 item_state_08;
    u8 owned_0c;
    u8 align_0d[3];
    u32 tail_val_10;
} EnbMainGameVoiceItem;

typedef struct EnbMainGameStaySub {
    const void *vtable;
    void *stream_slots;
    u32 stream_count;
    u8 stream_owned;
    u8 align_0d[3];
    u8 reserved_10[0x0C];
    u8 camera_1c[0xC4C];
    EnbMainGameVoiceTail tail_c68;
} EnbMainGameStaySub;

typedef struct EnbMainGameObjVisionScene {
    const EnbMainGameSceneNodeVtable *vtable;
    const void *sub_vtable_04;
    u32 reserved_08[2];
    EnbMainGameSceneNode base_node_10;
    EnbMainGameSceneNode *target_obj_14;
    void *world_18;
} EnbMainGameObjVisionScene;

typedef struct EnbMainGameDramaView {
    const EnbMainGameSceneNodeVtable *vtable;
    const void *sub_vtable_04;
    EnbMainGameSceneList list_10;
    EnbMainGameLinkList links_60;
    u8 reserved_f0[0xC0];
    s32 state_1b0;
    void *sub_1b4;
} EnbMainGameDramaView;

typedef struct EnbMainGameDramaScene {
    const EnbMainGameSceneNodeVtable *vtable;
    const void *sub_vtable_04;
    EnbMainGameSceneList list_10;
    EnbMainGameLinkList links_60;
    u8 reserved_f0[0xC0];
    void *world_1b0;
    void *doc_1b4;
    s32 drama_idx_1b8;
    EnbMainGameDramaView *view_1bc;
} EnbMainGameDramaScene;

typedef struct EnbMainGameFieldFilter {
    const EnbMainGameSceneNodeVtable *vtable;
    const void *sub_vtable_04;
} EnbMainGameFieldFilter;

typedef struct EnbMainGamePlayerCtrlScene {
    const EnbMainGameSceneNodeVtable *vtable;
    const void *sub_vtable_04;
    EnbMainGameSceneNode render_node_10;
    s32 mode_14;
    s32 sub_mode_18;
    s32 sub_word_1c;
    u8 time_stopped_20;
    u8 align_21[3];
    void *world_24;
    EnbScreenFadeParams fade_28;
    EnbMainGameFieldFilter *field_filter_3c;
    void *ui_ctrl_40;
    s32 wait_frames_44;
    s32 step_phase_48;
    EnbScreenImage screen_img_4c;
    EnbMainGameSceneNode *sub_70;
    EnbMainGameSceneNode *stop_caller_74;
} EnbMainGamePlayerCtrlScene;

typedef struct EnbMainGameSubScene {
    const EnbMainGameSceneNodeVtable *vtable;
    const void *sub_vtable_04;
    EnbMainGameSceneList list_10;
    EnbMainGameLinkList links_60;
    u8 reserved_f0[0xC0];
    void *world_1b0;
    void *doc_1b4;
    EnbMainGamePlayerCtrlScene *player_ctrl_1b8;
    u8 reserved_1bc[0x1B4];
    EnbMainGameSceneNode *active_menu_370;
    EnbMainGameSceneNode *main_menu_374;
    EnbMainGameSceneNode *shortcut_menu_378;
    EnbMainGameSceneNode *save_menu_37c;
    EnbMainGameSceneNode *pause_menu_380;
    u32 transition_mode_384;
    f32 fade_timer_388;
} EnbMainGameSubScene;

typedef struct EnbMainGameSceneMgr {
    const EnbMainGameSceneNodeVtable *vtable;
    const void *sub_vtable_04;
    u32 reserved_08[2];
    void *active_scene_10;
    void *next_scene_14;
    s32 delay_frames_18;
    f32 fade_in_dur_1c;
    f32 fade_out_dur_20;
    u8 fade_in_enable_24;
    u8 fade_out_enable_25;
    u8 align_26[2];
    s32 phase_28;
    void *doc_2c;
    void *world_30;
    EnbMainGameStaySub stay_sub_34;
    EnbMainGameDestructible *monitor_scene_ce8;
    EnbMainGameSubScene *sub_game_cec;
    EnbMainGameDramaScene *drama_cf0;
    EnbMainGameObjVisionScene *obj_vision_cf4;
    EnbMainGameDestructible *event_mgr_cf8;
    EnbMainGameDestructible *game_over_cfc;
    EnbMainGameDestructible *ending_d00;
    u8 pause_flags_d04;
    u8 step_ready_d05;
    u8 align_d06[2];
} EnbMainGameSceneMgr;

typedef struct EnbMainGameWorldView {
    u8 reserved_00[0x10];
    u8 reverb_ctrl_10[0x10];
    void *active_ghost_scene_20;
    u8 reserved_24[0xA6C];
    u8 render_unit_a90[0xC10];
    const EnbMainGameSceneNodeVtable *visor_vtable_16a0;
    u8 reserved_16a4[0xA9C];
    EnbMainGameSceneNode *event_target_2140;
    u8 reserved_2144[0xEC];
    u32 cam_word_2230;
    u8 reserved_2234[0x0C];
    EnbMat44 cam_mat_2240;
    u8 reserved_2280[0x70];
    void *doc_cache_22f0;
    u8 reserved_22f4[0x94];
    u32 cam_word_2388;
} EnbMainGameWorldView;

typedef struct EnbMainGameVisorUnitView {
    u8 reserved_00[0x15FC];
    u8 flags_15fc;
} EnbMainGameVisorUnitView;

typedef struct EnbMainGameMsgObjView {
    const EnbMainGameSceneNodeVtable *vtable;
    u32 msg_tag_04;
    u32 msg_state_08;
    u32 msg_flags_0c;
    void *scene_10;
    u8 reserved_14[0xEC];
    EnbVec3f pos_100;
} EnbMainGameMsgObjView;

typedef struct EnbMainGameMapChangeParam {
    s32 map_id;
    const char *entry_name;
} EnbMainGameMapChangeParam;

typedef struct EnbMainGameSpawnEntryView {
    u8 reserved_00[0x38];
    const char *map_name_38;
    u8 reserved_3c[0x0C];
    s32 spawn_idx_48;
} EnbMainGameSpawnEntryView;

typedef struct EnbMainGameUiFlagsView {
    u8 reserved_00[0x04];
    u32 ctrl_buttons_04;
    u8 reserved_08[0x08];
    s32 active_state_10;
} EnbMainGameUiFlagsView;

typedef struct EnbMainGamePtmfSlot {
    s16 delta;
    s16 index;
    void *fn;
} EnbMainGamePtmfSlot;

typedef struct EnbMainGameResNode {
    const void *vtable;
    u32 node_tag_04;
    u8 reserved_08[0x24];
    void *items_2c;
    u32 count_30;
    u8 owned_34;
    u8 align_35[3];
    const void *owned_buf_vtable_38;
} EnbMainGameResNode;

typedef struct EnbMainGameOwnedBufNode {
    const void *vtable;
    u8 reserved_04[0x0C];
    void *buf_10;
    u32 size_14;
    u8 owned_18;
    u8 align_19[3];
} EnbMainGameOwnedBufNode;

typedef struct EnbMainGameRect4 {
    s32 x0;
    s32 y0;
    s32 x1;
    s32 y1;
} EnbMainGameRect4;

typedef struct EnbMainGameTimerAnchor {
    u8 reserved_00[0x9C];
    u32 anchor_9c;
} EnbMainGameTimerAnchor;

typedef struct EnbMainGameStateFlags {
    u8 reserved_00[0xBC];
    u8 busy_bc;
    u8 closing_bd;
    u8 align_be[2];
} EnbMainGameStateFlags;

typedef struct EnbMainGameStateSub {
    u8 reserved_00[0x14];
    s32 active_slot_14;
} EnbMainGameStateSub;

typedef struct EnbMainGameStateWrap {
    const void *vtable;
    const EnbMainGameStateSub *sub_04;
} EnbMainGameStateWrap;

typedef struct EnbMainGameMsgNode {
    const EnbMainGameSceneNodeVtable *vtable;
    u8 reserved_04[0x14];
    s32 state_18;
} EnbMainGameMsgNode;

typedef struct EnbMainGameSpawnPose {
    u32 tag;
    u32 reserved[3];
    EnbMat44 mat;
} EnbMainGameSpawnPose;

#endif /* FIELD_MAIN_GAME_TYPES_H */
