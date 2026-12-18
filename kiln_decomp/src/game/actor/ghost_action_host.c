#include "actor/ghost_action_host.h"
#include "game_protos.h"
#include "globals.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

extern void *EnbGhostStrategyStates_CreateByKind(s32 kind, void *holder_raw);
extern s32 EnbGhostAimIk_DisableBone(void *ik_raw, s32 bone_idx, f32 blend_rate);
extern s32 EnbGhostAimIk_EnableBone(void *ik_raw, s32 bone_idx, f32 blend_rate);

static void enb_ghost_vmd_start_fade(void *vmd_ctrl_raw, f32 target_alpha, f32 duration) {
    /* Matches 0x001BBC40 fade-target setup inside EnbGhostVmdCtrl. */
    EnbGhostVmdCtrlFadeView *vmd = vmd_ctrl_raw;

    vmd->fade_end = target_alpha;
    vmd->fade_start = vmd->fade_current;
    vmd->fade_duration = duration;
    vmd->fade_elapsed = 0U;
    if (duration <= 0.0f) {
        vmd->fade_current = target_alpha;
    }
}

static f32 enb_ghost_get_env_blend_rate(void) {
    const EnbGhostHostEnvRootView *root =
        (const EnbGhostHostEnvRootView *)(const void *)gEnbScene_DefaultEnvRootPtr;

    return root->env_view->timer_74->blend_rate;
}

/* 0x002300A0 */
void *EnbGhostLookHost_Cleanup(void *host_raw) {
    EnbGhostLookHost *host = host_raw;

    if (host != NULL) {
        host->vtable = gEnbData_Table_524;
        host->vtable = kEnbBaseSceneObject_Vtable;
        host->vtable = kEnbBaseSceneObject_AltVtable;
    }
    return host;
}

/* 0x002300E0 */
void *EnbGhostLookHost_Construct(void *host_raw, void *actor_raw) {
    EnbGhostLookHost *host = host_raw;
    EnbOwnedMemBuf mem_buf;
    EnbGhostActionSubVtable **action_vt;
    EnbMi2TrackPlayer *default_track;

    host->vtable = kEnbBaseSceneObject_AltVtable;
    host->vtable = kEnbBaseSceneObject_Vtable;
    host->vtable = gEnbData_Table_504;

    host->event_vtable_04 = kEnbGhostSoundSubB_Vtable;
    host->event_vtable_08 = kEnbMapGridSlot_Vtable;
    host->listener_items = host->inline_listeners;
    host->listener_count = 0;
    host->listener_cap = 4;
    host->event_vtable_08 = kEnbGhostSoundSubA_Vtable;
    host->owner_actor = actor_raw;

    default_track = (void *)host->init_block;
    default_track->cur_frame = 0.0f;
    default_track->start_frame = 0.0f;
    default_track->end_frame = 0.0f;
    default_track->total_frames = 0;
    default_track->node_index = -1;
    default_track->motion_ptr = NULL;
    default_track->node_track_ptr = NULL;
    default_track->cur_keyframe = NULL;
    default_track->loop_flag = 0U;

    CRT__memset(host->init_block, 0, sizeof(host->init_block));

    mem_buf.vtable = (const void *)kEnbSceneLinkCursor_Vtable;
    mem_buf.data = host->action_storage;
    mem_buf.size = (u32)sizeof(host->action_storage);
    mem_buf.owned = 0U;

    host->active_action = EnbGhostStrategyStates_CreateByKind(0, &mem_buf);
    mem_buf.vtable = (const void *)kEnbSceneLinkCursor_Vtable;
    EnbOwnedMemBuf_Clear(&mem_buf);

    action_vt = host->active_action;
    (*action_vt)->init_req(host->active_action, host, host->init_block);

    host->cur_action_id = 0;
    host->next_action_id = 0;
    host->dirty_flag = 0U;
    return host;
}

/* 0x00230210 */
void *EnbGhostActionHostCtrl_GetSceneRef(const void *ctrl_raw) {
    const EnbGhostActionHostCtrl *ctrl = ctrl_raw;
    const EnbGhostActorOwnerView *actor = ctrl->actor_owner;

    return actor->scene_ref;
}

/* 0x00230220 */
s32 EnbGhostActionHostCtrl_IsClipFinished(const void *ctrl_raw, s32 clip_id) {
    const EnbGhostActionHostCtrl *ctrl = ctrl_raw;
    const EnbGhostHostVmdAnimView *vmd_view = (const EnbGhostHostVmdAnimView *)ctrl->vmd_ctrl;

    return EnbAnimCtrl_IsClipFinished(&vmd_view->anim_ctrl, clip_id);
}

/* 0x00230230 */
s32 EnbGhostActionHostCtrl_PlayClip(void *ctrl_raw, s32 clip_id, s32 notify_slot) {
    EnbGhostActionHostCtrl *ctrl = ctrl_raw;
    EnbGhostActorOwnerView *actor = ctrl->actor_owner;
    EnbGhostHostVmdAnimView *vmd_view = (EnbGhostHostVmdAnimView *)ctrl->vmd_ctrl;
    EnbAnimCtrl *anim_ctrl = &vmd_view->anim_ctrl;
    EnbMi2TrackPlayer track_copy;
    EnbMi3PlayDesc play_desc;
    f32 speed_scale = 0.0f;

    if (ctrl->cur_clip_id == clip_id) {
        return 0;
    }

    ctrl->cur_clip_id = clip_id;
    if (actor->scene_ref != NULL) {
        const EnbGhostHostSceneRefView *scene_view =
            (const EnbGhostHostSceneRefView *)actor->scene_ref;

        if (scene_view->fade_val > 0.0f) {
            speed_scale = 1.0f;
        }
    }

    EnbAnimCtrl_PlayClipScaled(anim_ctrl, clip_id, speed_scale);
    EnbGhostActionHostCtrl_BuildTrackPlayer(&track_copy, ctrl, clip_id);
    EnbMi2TrackPlayer_Copy(&ctrl->track_player, &track_copy);

    if (notify_slot >= 0) {
        play_desc.clip_index = (u32)-1;
        if (EnbAnimCtrl_BuildPlayDesc(anim_ctrl, &play_desc, clip_id) != 0) {
            EnbPlayerHud_DispatchSlotMsg(
                &actor->hud_msg_slot,
                1,
                play_desc.loop_flag,
                notify_slot);
        }
    }
    return 1;
}

/* 0x00230340 */
void EnbGhostActionHostCtrl_ForcePlayClip(void *ctrl_raw, s32 clip_id, s32 notify_slot) {
    EnbGhostActionHostCtrl *ctrl = ctrl_raw;
    EnbGhostActorOwnerView *actor = ctrl->actor_owner;
    EnbGhostHostVmdAnimView *vmd_view = (EnbGhostHostVmdAnimView *)ctrl->vmd_ctrl;
    EnbAnimCtrl *anim_ctrl = &vmd_view->anim_ctrl;
    EnbMi2TrackPlayer track_copy;
    EnbMi3PlayDesc play_desc;
    f32 speed_scale = 0.0f;

    ctrl->cur_clip_id = clip_id;
    if (actor->scene_ref != NULL) {
        const EnbGhostHostSceneRefView *scene_view =
            (const EnbGhostHostSceneRefView *)actor->scene_ref;

        if (scene_view->fade_val > 0.0f) {
            speed_scale = 1.0f;
        }
    }

    EnbAnimCtrl_PlayClipScaled(anim_ctrl, clip_id, speed_scale);
    EnbGhostActionHostCtrl_BuildTrackPlayer(&track_copy, ctrl, clip_id);
    EnbMi2TrackPlayer_Copy(&ctrl->track_player, &track_copy);

    if (notify_slot >= 0) {
        play_desc.clip_index = (u32)-1;
        if (EnbAnimCtrl_BuildPlayDesc(anim_ctrl, &play_desc, clip_id) != 0) {
            EnbPlayerHud_DispatchSlotMsg(
                &actor->hud_msg_slot,
                1,
                play_desc.loop_flag,
                notify_slot);
        }
    }
}

/* 0x00230430 */
void EnbGhostActionHostCtrl_RequestAttack(void *ctrl_raw, s32 clip_id, const void *pos_raw) {
    EnbGhostActionHostCtrl *ctrl = ctrl_raw;
    const EnbVec3f *pos = pos_raw;
    EnbGhostActionSubVtable **action_vt = ctrl->active_action;
    EnbGhostActionReq req;

    req.target.clip_id = clip_id;
    req.target.target_pos = *pos;
    req.target.reserved_10 = 0;

    if ((*action_vt)->can_attack(ctrl->active_action, &req) != 0) {
        ctrl->next_action_type = 6;
        ctrl->next_req = req;
    }
}

/* 0x002304C0 */
s32 EnbGhostActionHostCtrl_CanSelectNone(void *ctrl_raw) {
    (void)ctrl_raw;
    return 1;
}

/* 0x002304D0 */
void EnbGhostActionHostCtrl_RequestFly(void *ctrl_raw, s32 down_clip_id, s32 up_clip_id, const void *pos_raw) {
    EnbGhostActionHostCtrl *ctrl = ctrl_raw;
    const EnbVec3f *pos = pos_raw;
    EnbGhostActionSubVtable **action_vt = ctrl->active_action;
    EnbGhostActionReq req;

    req.fly.target_pos = *pos;
    req.fly.down_clip_id = down_clip_id;
    req.fly.up_clip_id = up_clip_id;

    if ((*action_vt)->can_fly(ctrl->active_action, &req) != 0) {
        ctrl->next_action_type = 5;
        ctrl->next_req = req;
    }
}

/* 0x00230560 */
s32 EnbGhostActionHostCtrl_CanSelectFly(void *ctrl_raw) {
    (void)ctrl_raw;
    return 1;
}

/* 0x00230570 */
void EnbGhostActionHostCtrl_RequestAnimMove(void *ctrl_raw, s32 clip_id) {
    EnbGhostActionHostCtrl *ctrl = ctrl_raw;
    EnbGhostActionReq req;

    CRT__memset(&req, 0, sizeof(req));
    req.target.clip_id = clip_id;

    ctrl->next_action_type = 4;
    ctrl->next_req = req;
}

/* 0x002305C0 */
void EnbGhostActionHostCtrl_RequestWalk(void *ctrl_raw, s32 clip_id, const void *pos_raw) {
    EnbGhostActionHostCtrl *ctrl = ctrl_raw;
    const EnbVec3f *pos = pos_raw;
    EnbGhostActionSubVtable **action_vt = ctrl->active_action;
    EnbGhostActionReq req;

    req.target.clip_id = clip_id;
    req.target.target_pos = *pos;
    req.target.reserved_10 = 0;

    if ((*action_vt)->can_walk(ctrl->active_action, &req) != 0) {
        ctrl->next_action_type = 3;
        ctrl->next_req = req;
    }
}

/* 0x00230650 */
s32 EnbGhostActionHostCtrl_CanSelectWalk(void *ctrl_raw) {
    (void)ctrl_raw;
    return 1;
}

/* 0x00230660 */
void EnbGhostAimDriver_Disable(void *driver_raw) {
    EnbGhostActionHostCtrl *ctrl = driver_raw;

    if (ctrl->aim_driver.ik_active != 0U) {
        EnbGhostAimIk_DisableBone(ctrl->aim_driver.aim_ik, 0, enb_ghost_get_env_blend_rate());
        ctrl->aim_driver.ik_active = 0U;
    }
}

/* 0x002306B0 */
void *EnbGhostLookSub_Construct(void *sub_raw) {
    EnbGhostLookSub *sub = sub_raw;

    if (sub != NULL) {
        sub->vtable = (const void *)gEnbData_Table_505;
    }
    return sub;
}

/* 0x002306D0 */
s32 EnbGhostAimDriver_Enable(void *driver_raw) {
    EnbGhostActionHostCtrl *ctrl = driver_raw;
    const EnbGhostActorOwnerView *actor = ctrl->actor_owner;
    void *scene_ref = actor->scene_ref;
    EnbGhostHostWorldView *world = (EnbGhostHostWorldView *)gEnbWorld_ActiveInstance;
    const EnbGhostHostEnvRootView *env_root;
    f32 yaw_neg;
    EnbGhostLookSub *look_sub;

    if (scene_ref == NULL) {
        return 0;
    }

    if (world->player_scene != scene_ref) {
        return 0;
    }

    env_root = (const EnbGhostHostEnvRootView *)(const void *)gEnbScene_DefaultEnvRootPtr;
    yaw_neg = -(env_root->env_view->cam_24->yaw_offset);

    if (ctrl->aim_driver.ik_active == 0U) {
        ctrl->aim_driver.ik_active = 1U;
        EnbGhostAimIk_EnableBone(ctrl->aim_driver.aim_ik, 0, enb_ghost_get_env_blend_rate());
    }

    look_sub = &ctrl->aim_driver.look_sub;
    look_sub->vtable = (const void *)gEnbData_Table_506;
    ctrl->aim_driver.look_sub_ptr = look_sub;
    look_sub->target_obj = &world->player_pos;
    look_sub->blend_rate = yaw_neg;
    look_sub->vtable->apply_aim(look_sub, &ctrl->aim_driver);
    return 1;
}

/* 0x002307D0 */
void EnbGhostActionHostCtrl_SetVmdFade(void *ctrl_raw, s32 enable_flag, f32 duration) {
    EnbGhostActionHostCtrl *ctrl = ctrl_raw;
    f32 target_alpha = (enable_flag != 0) ? 1.0f : 0.0f;

    enb_ghost_vmd_start_fade(ctrl->vmd_ctrl, target_alpha, duration);
}

/* 0x00230800 */
void EnbGhostActionHostCtrl_RequestWait(void *ctrl_raw, s32 clip_id) {
    EnbGhostActionHostCtrl *ctrl = ctrl_raw;
    EnbGhostActionReq req;

    CRT__memset(&req, 0, sizeof(req));
    req.target.clip_id = clip_id;

    ctrl->next_action_type = 1;
    ctrl->next_req = req;
}

/* 0x00230850 */
void EnbGhostActionHostCtrl_RequestBlank(void *ctrl_raw) {
    EnbGhostActionHostCtrl *ctrl = ctrl_raw;
    EnbGhostActionReq req;

    CRT__memset(&req, 0, sizeof(req));

    ctrl->next_action_type = 0;
    ctrl->next_req = req;
}

/* 0x00230890 */
s32 EnbGhostActionHostCtrl_BuildTrackPlayer(void *player_out_raw, const void *ctrl_raw, s32 clip_id) {
    EnbMi2TrackPlayer *player_out = player_out_raw;
    const EnbGhostActionHostCtrl *ctrl = ctrl_raw;
    const EnbGhostHostVmdAniPtrView *vmd_view = (const EnbGhostHostVmdAniPtrView *)ctrl->vmd_ctrl;
    const EnbMi2AniFile *ani_file = vmd_view->ani_file;
    const EnbMi2ClipEntry *clip_entry;
    EnbMi2MotionRef motion_ref;

    if (ani_file == NULL) {
        player_out->cur_frame = 0.0f;
        player_out->start_frame = 0.0f;
        player_out->end_frame = 0.0f;
        player_out->total_frames = 0;
        player_out->node_index = -1;
        player_out->motion_ptr = NULL;
        player_out->node_track_ptr = NULL;
        player_out->cur_keyframe = NULL;
        player_out->loop_flag = 0U;
        return 0;
    }

    clip_entry = EnbMi2AniFile_FindClipEntry(ani_file, clip_id);
    if (clip_entry == NULL) {
        player_out->cur_frame = 0.0f;
        player_out->start_frame = 0.0f;
        player_out->end_frame = 0.0f;
        player_out->total_frames = 0;
        player_out->node_index = -1;
        player_out->motion_ptr = NULL;
        player_out->node_track_ptr = NULL;
        player_out->cur_keyframe = NULL;
        player_out->loop_flag = 0U;
        return 0;
    }

    EnbMi2MotionSlot_GetMotion(&motion_ref, &ani_file->motion_slot, (u32)(s32)clip_entry->motion_index);
    EnbGhostActionHostCtrl_StartTrackClip(player_out, &motion_ref, 0, (clip_entry->loop_flag > 0) ? 1U : 0U);
    return 0;
}

/* 0x00230970 */
void EnbGhostActionHostCtrl_StartTrackClip(void *player_raw, const void *motion_ref_raw, s32 node_index, u8 loop_flag) {
    EnbMi2TrackPlayer_StartClipFromZero(player_raw, motion_ref_raw, node_index, loop_flag);
}

/* 0x00230980 */
s32 EnbGhostActionHostCtrl_BuildTrackPlayerWithLoop(
    void *player_out_raw,
    const void *ctrl_raw,
    s32 clip_id,
    u8 loop_flag) {
    EnbMi2TrackPlayer *player_out = player_out_raw;
    const EnbGhostActionHostCtrl *ctrl = ctrl_raw;
    const EnbGhostHostVmdAniPtrView *vmd_view = (const EnbGhostHostVmdAniPtrView *)ctrl->vmd_ctrl;
    const EnbMi2AniFile *ani_file = vmd_view->ani_file;
    const EnbMi2ClipEntry *clip_entry;
    EnbMi2MotionRef motion_ref;

    if (ani_file == NULL) {
        player_out->cur_frame = 0.0f;
        player_out->start_frame = 0.0f;
        player_out->end_frame = 0.0f;
        player_out->total_frames = 0;
        player_out->node_index = -1;
        player_out->motion_ptr = NULL;
        player_out->node_track_ptr = NULL;
        player_out->cur_keyframe = NULL;
        player_out->loop_flag = 0U;
        return 0;
    }

    clip_entry = EnbMi2AniFile_FindClipEntry(ani_file, clip_id);
    if (clip_entry == NULL) {
        player_out->cur_frame = 0.0f;
        player_out->start_frame = 0.0f;
        player_out->end_frame = 0.0f;
        player_out->total_frames = 0;
        player_out->node_index = -1;
        player_out->motion_ptr = NULL;
        player_out->node_track_ptr = NULL;
        player_out->cur_keyframe = NULL;
        player_out->loop_flag = 0U;
        return 0;
    }

    EnbMi2MotionSlot_GetMotion(&motion_ref, &ani_file->motion_slot, (u32)(s32)clip_entry->motion_index);
    EnbGhostActionHostCtrl_StartTrackClip(player_out, &motion_ref, 0, loop_flag);
    return 0;
}
