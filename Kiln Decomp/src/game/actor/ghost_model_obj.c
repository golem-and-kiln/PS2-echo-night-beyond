#include "actor/ghost_model_obj.h"
#include "actor/ghost_action_ctrl.h"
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
#include <math.h>

extern void EnbSolarPanelMi2_TriggerAnim02(void *obj_raw, const void *unused_a1, const void *pos_raw, const void *entry_raw);
extern void EnbSolarPanelMi2_TriggerAnim01(void *obj_raw, u32 word_a, u32 word_b, u32 word_c);
extern void EnbSolarPanelMi2_TriggerAnim00(void *obj_raw);
extern void EnbSolarPanelMi2_StepSync(void *obj_raw, f32 dt);

static f32 enb_ghost_model_wrap_pi(f32 angle) {
    f32 two_pi = kEnbMath_TwoPiF32;
    f32 pi = kEnbMath_PiF32;
    f32 wrapped = angle - (two_pi * (f32)(s32)(angle / two_pi));

    if (wrapped > pi) {
        wrapped -= two_pi;
    } else if (wrapped < -pi) {
        wrapped += two_pi;
    }
    return wrapped;
}

static const EnbGhostWorldPlayerView *enb_ghost_model_get_matching_player(const EnbGhostModelObj *model) {
    const EnbGhostWorldInstanceView *world = (const EnbGhostWorldInstanceView *)gEnbWorld_ActiveInstance;
    const EnbGhostWorldPlayerView *player = (const EnbGhostWorldPlayerView *)(const void *)&world->player_marker_10;
    u32 slot_group = model->slot_04->group_id;

    if (slot_group != 0U && player->group_id == slot_group) {
        return player;
    }
    return NULL;
}

/* 0x00233250 */
void *EnbGhostModelObj_Destroy(void *model_obj, s16 delete_flag) {
    EnbGhostModelObj *model = (EnbGhostModelObj *)model_obj;

    if (model != NULL) {
        model->vtable = (const EnbGhostModelObjVtable *)(const void *)gEnbData_Table_528;
        model->vtable = (const EnbGhostModelObjVtable *)(const void *)kEnbAudioChannelAdapter_Vtable;
        model->vtable = (const EnbGhostModelObjVtable *)(const void *)gEnbData_Table_293;

        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(model);
        }
    }
    return model_obj;
}

/* 0x00233350 */
void EnbGhostModelObj_HandleActionMsg(void *model_obj, const void *msg_raw) {
    EnbGhostModelObj *model = (EnbGhostModelObj *)model_obj;
    const EnbGhostModelActionMsg *msg = (const EnbGhostModelActionMsg *)msg_raw;

    if (msg->action_id > 0) {
        EnbGhostModelObj_TriggerActionPair(model_obj, msg->action_id, msg->action_param);
    } else if (msg->action_id < 0) {
        EnbGhostModelActorObj *actor = model->actor_owner;
        s32 slot_id = actor->vtable->get_slot_id_4c(actor);

        EnbSceneObjNode_Destroy(model_obj, slot_id, 0x004E0064, 0, 0);
    }
}

/* 0x002333D0 */
s32 EnbGhostModelObj_PlaySceneMotion(void *model_obj) {
    EnbGhostModelObj *model = (EnbGhostModelObj *)model_obj;
    const EnbGhostWorldInstanceView *world = (const EnbGhostWorldInstanceView *)gEnbWorld_ActiveInstance;
    EnbDocCore *doc_core = &world->doc_holder->doc_core;
    EnbGhostModelActorObj *actor = model->actor_owner;
    s32 slot_id = actor->vtable->get_slot_id_4c(actor);
    s32 flag_pair[2];
    const EnbMi2AniFile *ani_file;
    EnbMi3PlayDesc play_desc;
    EnbGhostModelAnimCtrlObj *anim_ctrl_obj;

    EnbDocCore_GetFlagPair(flag_pair, doc_core, (u32)slot_id);

    anim_ctrl_obj = model->actor_owner->anim_ctrl_obj;
    ani_file = anim_ctrl_obj->ani_file;

    play_desc.clip_index = (u32)-1;
    if (EnbAnimCtrl_BuildPlayDesc(&anim_ctrl_obj->ctrl, &play_desc, flag_pair[1]) != 0) {
        EnbMi2MotionRef motion_ref;
        EnbMi2TrackPlayer track;
        EnbVec4f pos_vec;
        EnbVec3f rot_vec;
        EnbVec4f trans_vec;
        EnbMat44 rot_mat;
        EnbMat44 out_mat;

        EnbMi2MotionSlot_GetMotion(&motion_ref, &ani_file->motion_slot, play_desc.clip_index);
        EnbGhostModelObj_StartTrackClipWithNode(
            &track,
            &motion_ref,
            0,
            play_desc.start_frame,
            play_desc.end_frame,
            0U);

        pos_vec.w = 1.0f;
        EnbMi2TrackPlayer_EvalPose(&track, (EnbVec3f *)&pos_vec, &rot_vec, NULL);
        EnbVec4_CopyFromVec3(&trans_vec, (const EnbVec3f *)&pos_vec);

        EnbGhostMat44_SetIdentity(&rot_mat);
        EnbGhostMat44_RotateX(&rot_mat, EnbGhostManip_ReadFloatPtr(&rot_vec.x));
        EnbGhostMat44_RotateZ(&rot_mat, EnbGhostManip_ReadFloatPtr(&rot_vec.z));
        EnbGhostMat44_RotateY(&rot_mat, EnbGhostManip_ReadFloatPtr(&rot_vec.y));
        EnbMat44_SetTranslation(&rot_mat, (const EnbVec3f *)&trans_vec);
        EnbVu0_CopyMat44(&out_mat, &rot_mat);

        if (model->action_host != NULL) {
            EnbGhostActionHostCtrl_SetRootMatrix(model->action_host, &out_mat);
        }
        EnbGhostActionHostCtrl_RequestBlank(model->action_host);
        EnbSolarPanelMi2_TriggerAnim00(model->anim_sync);
        EnbSceneObjCtrl_RunJudgeStream(model->judge_disp, flag_pair[0]);
    } else {
        u8 *assert_flag = (u8 *)(void *)kEnbRoData_Table_1046;

        if (assert_flag[0] != 0U) {
            s32 ret = EnbDebug_AssertPrompt(
                kEnbStr_EN3_GhostManipulator_cpp,
                0x20D,
                (const char *)(const void *)kEnbRoData_Table_2552,
                flag_pair[1]);

            assert_flag[0] = (ret != 0) ? 1U : 0U;
        }
    }
    return 1;
}

/* 0x002335B0 */
void *EnbGhostModelObj_StartTrackClipWithNode(
    void *player_raw,
    const void *motion_ref_raw,
    s32 node_index,
    f32 start_frame,
    f32 end_frame,
    u8 loop_flag) {
    return EnbMi2TrackPlayer_StartClipWithNode(
        (EnbMi2TrackPlayer *)player_raw,
        (const EnbMi2MotionRef *)motion_ref_raw,
        node_index,
        start_frame,
        end_frame,
        loop_flag);
}

/* 0x002335C0 */
void EnbGhostModelObj_TriggerActionPair(void *model_obj, s32 action_a, s32 action_b) {
    EnbGhostModelObj *model = (EnbGhostModelObj *)model_obj;
    const EnbGhostWorldInstanceView *world = (const EnbGhostWorldInstanceView *)gEnbWorld_ActiveInstance;
    EnbDocCore *doc_core = &world->doc_holder->doc_core;
    EnbGhostModelActorObj *actor = model->actor_owner;
    s32 slot_id = actor->vtable->get_slot_id_4c(actor);
    s32 flag_pair[2];
    u32 key_a;
    u32 key_b;
    s32 msg_slot_id;
    s32 msg_param;

    EnbDocCore_GetFlagPair(flag_pair, doc_core, (u32)slot_id);

    key_a = EnbMath_PackU16Pair((u32)actor->vtable->get_slot_id_4c(actor), 2U);
    EnbDocCore_SetKeyValueFlag(doc_core, key_a, action_a);

    key_b = EnbMath_PackU16Pair((u32)actor->vtable->get_slot_id_4c(actor), 3U);
    EnbDocCore_SetKeyValueFlag(doc_core, key_b, action_b);

    msg_slot_id = actor->vtable->get_slot_id_4c(actor);
    msg_param = actor->vtable->get_slot_id_4c(actor);
    EnbPlayerSubsysGroup_Broadcast(
        model->actor_owner->subsys_group_1a8,
        (u32)msg_slot_id,
        4U,
        (void *)(sptr)msg_param);
}

/* 0x002336D0 */
void EnbGhostModelObj_TriggerAction(void *model_obj) {
    EnbGhostModelObj *model = (EnbGhostModelObj *)model_obj;

    EnbGhostAimDriver_Disable(model->action_host);
}

/* 0x002336E0 */
void EnbGhostModelObj_OnEvent99(void *model_obj) {
    EnbGhostModelObj *model = (EnbGhostModelObj *)model_obj;

    EnbGhostAimDriver_Enable(model->action_host);
}

/* 0x002336F0 */
void EnbGhostModelObj_SetLookTarget(void *model_obj, const void *target_raw) {
    EnbGhostModelObj *model = (EnbGhostModelObj *)model_obj;
    EnbGhostActionHostCtrl *ctrl = (EnbGhostActionHostCtrl *)model->action_host;

    EnbGhostAimDriver_SetLookTarget(&ctrl->aim_driver, target_raw);
}

/* 0x00233700 */
void EnbGhostModelObj_HandleActionTable(void *model_obj, const void *table_raw, const void *pos_raw) {
    EnbGhostModelObj *model = (EnbGhostModelObj *)model_obj;
    const EnbGhostWorldInstanceView *world = (const EnbGhostWorldInstanceView *)gEnbWorld_ActiveInstance;
    EnbDocCore *doc_core = &world->doc_holder->doc_core;
    EnbGhostModelActorObj *actor = model->actor_owner;
    s32 slot_id = actor->vtable->get_slot_id_4c(actor);
    s32 flag_pair[2];
    const EnbGhostModelTableRange *range = (const EnbGhostModelTableRange *)table_raw;
    const EnbGhostModelTableEntry *entry;

    EnbDocCore_GetFlagPair(flag_pair, doc_core, (u32)slot_id);

    entry = range->begin;
    while (entry != range->end) {
        if ((entry->key_00 == flag_pair[0] && entry->clip_id_04 == flag_pair[1]) || entry->key_00 == 0) {
            break;
        }
        entry++;
    }

    if (entry == range->end) {
        u8 *assert_flag = (u8 *)(void *)kEnbRoData_Table_1044;

        if (assert_flag[0] != 0U) {
            s32 id_val = actor->vtable->get_slot_id_4c(actor);
            const char *actor_name = actor->vtable->get_name_44(actor);
            s32 ret = EnbDebug_AssertPrompt(
                kEnbStr_EN3_GhostManipulator_cpp,
                0x1B5,
                (const char *)(const void *)kEnbRoData_Table_2553,
                actor_name,
                actor_name,
                flag_pair[0],
                flag_pair[1]);

            (void)id_val;
            assert_flag[0] = (ret != 0) ? 1U : 0U;
        }
        return;
    }

    {
        EnbGhostModelAnimCtrlObj *anim_ctrl_obj = model->actor_owner->anim_ctrl_obj;
        const EnbMi2AniFile *ani_file = anim_ctrl_obj->ani_file;
        EnbMi3PlayDesc play_desc;

        play_desc.clip_index = (u32)-1;
        if (EnbAnimCtrl_BuildPlayDesc(&anim_ctrl_obj->ctrl, &play_desc, entry->clip_id_04) != 0) {
            EnbMi2MotionRef motion_ref;
            EnbMi2TrackPlayer track;
            u8 loop_flag = 0U;

            EnbMi2MotionSlot_GetMotion(&motion_ref, &ani_file->motion_slot, play_desc.clip_index);
            if (entry->key_00 == entry->cmp_0c && entry->clip_id_04 == entry->cmp_10) {
                loop_flag = 1U;
            }
            EnbGhostModelObj_StartTrackClipWithNode(
                &track,
                &motion_ref,
                0,
                play_desc.start_frame,
                play_desc.end_frame,
                loop_flag);
            EnbSolarPanelMi2_TriggerAnim02(model->anim_sync, &track, pos_raw, entry);
        } else {
            u8 *assert_flag = (u8 *)(void *)kEnbRoData_Table_1045;

            if (assert_flag[0] != 0U) {
                s32 ret = EnbDebug_AssertPrompt(
                    kEnbStr_EN3_GhostManipulator_cpp,
                    0x1C8,
                    (const char *)(const void *)kEnbRoData_Table_2554,
                    entry->clip_id_04);

                assert_flag[0] = (ret != 0) ? 1U : 0U;
            }
        }
    }
}

/* 0x00233940 */
void EnbGhostModelObj_StartWalk(void *model_obj, u32 word_a, u32 word_b, u32 word_c) {
    EnbGhostModelObj *model = (EnbGhostModelObj *)model_obj;

    EnbSolarPanelMi2_TriggerAnim01(model->anim_sync, word_a, word_b, word_c);
}

/* 0x00233950 */
void EnbGhostModelObj_RequestAnimMove(void *model_obj, s32 clip_id) {
    EnbGhostModelObj *model = (EnbGhostModelObj *)model_obj;

    EnbSolarPanelMi2_TriggerAnim00(model->anim_sync);
    EnbGhostActionHostCtrl_RequestAnimMove(model->action_host, clip_id);
}

/* 0x00233990 */
void EnbGhostModelObj_RequestWait(void *model_obj, s32 clip_id) {
    EnbGhostModelObj *model = (EnbGhostModelObj *)model_obj;

    EnbSolarPanelMi2_TriggerAnim00(model->anim_sync);
    EnbGhostActionHostCtrl_RequestWait(model->action_host, clip_id);
}

/* 0x002339D0 */
void EnbGhostModelObj_SyncHostMatrixFromOwner(void *model_obj) {
    EnbGhostModelObj *model = (EnbGhostModelObj *)model_obj;
    const EnbMat44 *local_mtx = &model->actor_owner->node_50.local_mat;

    if (model->action_host != NULL) {
        EnbGhostActionHostCtrl_SetRootMatrix(model->action_host, local_mtx);
    }
}

/* 0x00233A00 */
void EnbGhostModel_SubmitTransform(void *model_obj, const EnbGhostRenderMatrixPair *mat_pair) {
    EnbGhostModelObj *model = (EnbGhostModelObj *)model_obj;

    if (model->action_host != NULL) {
        EnbGhostActionHostCtrl_SetRootMatrix(model->action_host, &mat_pair->world_mtx);
    }
}

/* 0x00233A30 */
void *EnbGhostModelObj_GetAnimCtrlObj(const void *model_obj) {
    const EnbGhostModelObj *model = (const EnbGhostModelObj *)model_obj;

    return model->actor_owner->anim_ctrl_obj;
}

/* 0x00233A40 */
void EnbGhostModelObj_AttachOwnerMatrixParent(void *model_obj, EnbGhostMatrixNode *parent) {
    EnbGhostModelObj *model = (EnbGhostModelObj *)model_obj;

    EnbGhostMatrixNode_AttachParent(&model->actor_owner->matrix_node_100, parent);
}

/* 0x00233A50 */
void *EnbGhostModelObj_FindAttachedTarget(const void *model_obj, s32 bit_index) {
    const EnbGhostModelObj *model = (const EnbGhostModelObj *)model_obj;

    return EnbAnimCtrl_FindAttachedTarget(&model->actor_owner->anim_ctrl_obj->ctrl, bit_index);
}

/* 0x00233A60 */
void *EnbGhostModelObj_GetSkinMatrixAt(const void *model_obj, u32 index) {
    const EnbGhostModelObj *model = (const EnbGhostModelObj *)model_obj;
    const EnbGhostModelAnimCtrlMatView *mat_view =
        (const EnbGhostModelAnimCtrlMatView *)(const void *)model->actor_owner->anim_ctrl_obj;

    if (index >= mat_view->matrix_count) {
        return NULL;
    }
    return &mat_view->matrices[index];
}

/* 0x00233A90 */
void *EnbGhostModelObj_GetSkinWorkAt140(void *model_obj) {
    EnbGhostModelObj *model = (EnbGhostModelObj *)model_obj;

    return &model->actor_owner->matrix_node_100.local_mat;
}

/* 0x00233AA0 */
s32 EnbGhostModelObj_IsPlayerInSightCone(void *model_obj) {
    EnbGhostModelObj *model = (EnbGhostModelObj *)model_obj;
    const EnbGhostWorldPlayerView *player = enb_ghost_model_get_matching_player(model);
    EnbGhostModelActorObj *actor;
    const EnbGhostModelActorPosView *actor_pos;
    const EnbGhostModelRadiusCfg *sight_cfg;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 max_range;

    if (player == NULL) {
        return 0;
    }

    actor = model->actor_owner;
    actor_pos = (const EnbGhostModelActorPosView *)(const void *)actor;
    sight_cfg = actor->sight_cfg;

    dx = player->player_pos.x - actor_pos->pos_170.x;
    dy = player->player_pos.y - actor_pos->pos_170.y;
    dz = player->player_pos.z - actor_pos->pos_170.z;
    max_range = sight_cfg->max_range;

    if (dx > max_range || dz > max_range || dx < -max_range || dz < -max_range) {
        return 0;
    }
    if (((dx * dx) + (dz * dz)) > (max_range * max_range)) {
        return 0;
    }

    if (sight_cfg->fov_rad < (360.0f * kEnbMath_DegToRadF32)) {
        const EnbMat44 *actor_mat = actor->vtable->get_matrix_40(actor);
        EnbMat44 inv_rot;
        EnbVec4f world_delta;
        EnbVec4f local_delta;
        f32 angle;

        sceVu0TransposeMatrix(inv_rot.m, actor_mat->m);
        world_delta.x = dx;
        world_delta.y = dy;
        world_delta.z = dz;
        world_delta.w = 0.0f;
        sceVu0ApplyMatrix(&local_delta.x, inv_rot.m, &world_delta.x);

        angle = fabsf(enb_ghost_model_wrap_pi(Crt_InternalHelper_763(local_delta.x, local_delta.z)));
        if (angle > sight_cfg->fov_rad) {
            return 0;
        }
    }

    return 1;
}

/* 0x00233D40 */
void *EnbGhostModelObj_GetHudSlot(const void *model_obj) {
    const EnbGhostModelObj *model = (const EnbGhostModelObj *)model_obj;

    return model->actor_owner->hud_msg_slot;
}

/* 0x00233D50 */
s32 EnbGhostModelObj_IsActionClipFinished(const void *model_obj, s32 clip_id) {
    const EnbGhostModelObj *model = (const EnbGhostModelObj *)model_obj;

    return EnbGhostActionHostCtrl_IsClipFinished(model->action_host, clip_id);
}

/* 0x00233D60 */
void EnbGhostModelObj_ForcePlayActionClip(void *model_obj, s32 clip_id) {
    EnbGhostModelObj *model = (EnbGhostModelObj *)model_obj;

    EnbGhostActionHostCtrl_ForcePlayClip(model->action_host, clip_id, -1);
}

/* 0x00233D70 */
void EnbGhostModelObj_NotifyRenderBounds(void *model_obj) {
    EnbGhostModelObj *model = (EnbGhostModelObj *)model_obj;
    EnbGhostModelActorObj *actor = model->actor_owner;
    void *scene_ref = actor->scene_ref;

    if (scene_ref != NULL) {
        const EnbGhostModelActorPosView *actor_pos = (const EnbGhostModelActorPosView *)(const void *)actor;
        EnbGhostRenderBoundsPacket packet;
        f32 half_h = actor->radius_44->half_height;
        f32 half_offset = 0.5f * half_h;
        EnbVec4f center_sum;
        u8 sync_flag = 0U;
        u32 timer_base = 0U;

        packet.vtable = gEnbData_Table_517;
        packet.scene_ref = scene_ref;

        packet.vec_10.x = actor_pos->pos_170.x + 0.0f;
        packet.vec_10.y = actor_pos->pos_170.y - half_offset;
        packet.vec_10.z = actor_pos->pos_170.z + 0.0f;
        packet.vec_10.w = 1.0f;

        packet.vec_20.x = 0.0f;
        packet.vec_20.y = 0.5f + half_offset;
        packet.vec_20.z = 0.0f;
        packet.vec_20.w = 1.0f;

        EnbGhostScene_NotifyRenderPass(scene_ref, &packet);

        center_sum.x = packet.vec_10.x + packet.vec_20.x;
        center_sum.y = packet.vec_10.y + packet.vec_20.y;
        center_sum.z = packet.vec_10.z + packet.vec_20.z;
        center_sum.w = 1.0f;
        (void)center_sum;

        if (sync_flag != 0U) {
            EnbSceneObj_SyncKeyframeTimers(model_obj, (u8)(timer_base + 0x1EU));
        }
    }
}

/* 0x00233F00 */
void EnbGhostModelObj_CopySkinMatrices(void *model_obj, const EnbMat44 *src_matrices, s32 max_count) {
    EnbGhostModelObj *model = (EnbGhostModelObj *)model_obj;
    EnbGhostModelAnimCtrlObj *anim_ctrl_obj = model->actor_owner->anim_ctrl_obj;

    if (anim_ctrl_obj != NULL) {
        EnbAnimCtrl_CopyMatrices(&anim_ctrl_obj->ctrl, src_matrices, max_count);
    }
}

/* 0x00233F30 */
s32 EnbGhostModelObj_DispatchNodeDestroyOrMsg(void *model_obj, s32 a1, s32 a2, s32 a3, s32 a4) {
    EnbGhostModelObj *model = (EnbGhostModelObj *)model_obj;
    EnbGhostAnimSyncDispatchObj *target;

    if (EnbSceneObjNode_Destroy(model_obj, a1, a2, a3, a4) != 0) {
        return 1;
    }

    target = (EnbGhostAnimSyncDispatchObj *)model->anim_sync->dispatch_target;
    return target->vtable->dispatch_msg(target, a1, a2, a3, a4);
}

/* 0x00233FC0 */
void EnbGhostModelObj_Step(void *model_obj, f32 dt) {
    EnbGhostModelObj *model = (EnbGhostModelObj *)model_obj;
    EnbGhostModelActorObj *actor;
    s32 slot_id;
    s32 state_flag;
    const EnbGhostWorldPlayerView *player;

    EnbSceneObj_UpdateFilterSub(model_obj, dt);
    EnbSolarPanelMi2_StepSync(model->anim_sync, dt);
    EnbGhostActionHostCtrl_Step(model->action_host, dt);
    model->vtable->on_post_step(model_obj);

    actor = model->actor_owner;
    slot_id = actor->vtable->get_slot_id_4c(actor);
    state_flag = (slot_id != 0) ? 1 : 2;
    EnbSceneObjNode_Destroy(model_obj, slot_id, (s32)(0x004E0000U | (u32)(state_flag & 0xFFFF)), 0, 0);

    player = enb_ghost_model_get_matching_player(model);
    if (player != NULL) {
        const EnbGhostModelActorPosView *actor_pos = (const EnbGhostModelActorPosView *)(const void *)actor;
        const EnbGhostModelEnvRootView *env_root =
            (const EnbGhostModelEnvRootView *)(const void *)gEnbScene_DefaultEnvRootPtr;
        f32 dx = player->player_pos.x - actor_pos->pos_170.x;
        f32 dy = player->player_pos.y - actor_pos->pos_170.y;
        f32 dz = player->player_pos.z - actor_pos->pos_170.z;
        f32 dist = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
        f32 radius_sum = env_root->env_view->cam_slot->cam_radius + actor->radius_44->body_radius + 0.2f;
        s32 proximity_flag = (dist <= radius_sum) ? 3 : 5;
        s32 next_slot_id = actor->vtable->get_slot_id_4c(actor);

        EnbSceneObjNode_Destroy(model_obj, next_slot_id, (s32)(0x004E0000U | (u32)(proximity_flag & 0xFFFF)), 0, 0);
    }
}
