#include "field/world_voice_init.h"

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

#include <string.h>

extern void EnbHelmetRenderUnit_StepHeadBob(void *unit_raw, f32 dt);
extern void EnbHelmetRenderUnit_LoadAssets(void *unit_raw, void *player_raw);
extern void EnbGhostModelNode_InitAnimState(void *node_raw);
extern void EnbPlayerCoord_ApplyStress(void *coord_raw, s32 force_flag, f32 delta);
extern void EnbPlayerCoord_InitTransform(void *coord_raw, const void *pos_raw, const void *rot_raw);
extern void EnbPlayerCoord_Step(void *coord_raw, void *extra_raw, f32 dt);
extern s32 EnbPlayerCoord_Construct(void *coord_raw);
extern void *EnbGhostEffectHolder_Construct(void *holder_raw, void *owner_raw, void *hud_raw);
extern void EnbGhostModelBind_Reset(void *bind_raw);
extern void EnbGhostModelBind_Step(void *model_bind, f32 dt);
extern void EnbGhostModelBind_AttachToUnit(void *bind_raw, void *unit_raw);
extern void EnbPlayerStressState_ClearFlags(void *state_raw);
extern void EnbGhostBlurSub_Reset(void *sub_raw);
extern void EnbMapObjAnimGroup_SetAllVisible(void *group_raw, s32 visible_flag);
extern s32 EnbMapObjAnimGroup_BuildFromModel(void *group_raw, void *model_res_raw);
extern void *EnbMapObjScalarFadeSlot_Init(void *slot_raw);
extern void EnbWorldGraphB_ReleaseNodes(void *graph_b);
extern void *EnbGhostActorProxy_Construct(void *proxy_raw, void *node_raw);
extern void EnbMonitorCamInput_Clear(void *cam_input);
extern void EnbWorldCamCtrl_Construct(void *graph_a);
extern void EnbWorldCamCtrl_SetTarget(void *cam_ctrl, const EnbVec4f *target_pos, const EnbVec2f *pitch_yaw);
extern void EnbWorldCamCtrl_Update(void *cam_ctrl, f32 dt);
extern void EnbWorldCamCtrl_RestoreState(void *cam_ctrl, s32 state, f32 blend);
extern s32 EnbWorldCamCtrl_ToggleMode(void *cam_ctrl);
extern void EnbWorldGraphC_ReleaseNodes(void *graph_c);

static f32 enb_world_init_wrap_angle_pi(f32 angle) {
    f32 two_pi = kEnbMath_TwoPiF32;
    f32 pi = kEnbMath_PiF32;
    s32 turns = (s32)(angle / two_pi);
    f32 wrapped = angle - (two_pi * (f32)turns);

    if (wrapped > pi) {
        wrapped -= two_pi;
    }
    if (wrapped < -pi) {
        wrapped += two_pi;
    }
    return wrapped;
}

static f32 enb_world_init_s32_bits_to_f32(s32 raw_bits) {
    f32 val = 0.0f;

    memcpy(&val, &raw_bits, sizeof(val));
    return val;
}

static void enb_world_init_destroy_zone_block(EnbWorldVoiceZoneBlock *zone) {
    zone->vtable = gEnbData_Table_147;
    EnbGhostRegionTable7c_Destroy(zone->table_3c4, -1);
    EnbGhostRegionStream_Destroy(zone->stream_2ac, -1);
    EnbGhostRegionEntryAList_Destroy(zone->entry_list_70, -1);
    EnbGhostZoneNode_Destroy(zone, 0);
}

/* 0x0020C200 */
void EnbWorldVoiceSub_StepFrame(void *sub_raw, f32 dt) {
    EnbWorldVoiceCtrlObj *sub = (EnbWorldVoiceCtrlObj *)sub_raw;
    EnbWorldVoiceRelayHost *relay = (EnbWorldVoiceRelayHost *)sub->relay_obj;
    EnbWorldVoicePadSample pad_in;
    u32 scope_outer = 0U;
    u8 btn;
    s32 b0;
    s32 b4;
    s32 b3;
    s32 b2;
    s32 any_btn;
    s32 is_idle;
    EnbWorldVoiceModeHost *mode_host;
    u8 ptmf[12];
    s32 i;
    EnbWorldVoiceSoundCallbackCtx cb_ctx;
    f32 dt_frames;
    const EnbWorldVoiceModelPos *model_pos;
    const EnbWorldVoiceEnvView *env_view =
        (const EnbWorldVoiceEnvView *)gEnbScene_DefaultEnvRootPtr->env_view;

    EnbProfileScope_Enter(&scope_outer, 0xCU);
    relay->vtable->step_frame(relay, dt);

    EnbWorld_SamplePadInput(&pad_in, sub);
    btn = pad_in.button_bits;
    b0 = ((btn & 0x01U) != 0U);
    b4 = (((btn >> 4) & 1U) != 0U);
    b3 = (((btn >> 3) & 1U) != 0U);
    b2 = (((btn >> 2) & 1U) != 0U);
    any_btn = (b0 || b4 || b3 || b2) ? 1 : 0;
    is_idle = (pad_in.stick_lx == 0.0f
        && pad_in.stick_rx == 0.0f
        && pad_in.trigger_a == 0.0f
        && pad_in.trigger_b == 0.0f
        && !any_btn) ? 1 : 0;

    EnbMonitorCam_StepControl(sub->cam_input, sub->los_hit_obj, is_idle, any_btn, dt);

    mode_host = (EnbWorldVoiceModeHost *)sub->actor_core.mode_ctrl;
    if (mode_host->vtable->is_mode_blocked(mode_host) == 0
        && mode_host->vtable->get_mode_id(mode_host) != 0xA
        && b2 != 0) {
        void *type_handle = NULL;
        EnbGhostScene_BindTypeId(&type_handle, sub->relay_obj, 0x16);
        if (EnbTypeId_IsDefaultSentinel(type_handle) == 0) {
            EnbTypeId_Release(type_handle);
        } else {
            type_handle = EnbTypeId_GetDefault();
        }
        (void)type_handle;
        EnbWorldCamCtrl_ToggleMode(sub->cam_ctrl_obj);
    }

    if (sub->voice_state > 0) {
        sub->voice_state -= 1;
        if (sub->voice_state <= 0) {
            sub->voice_state = 0;
            EnbEchoSoundSys_SetStreamSlotVol(gEnbEcho3_AppInstancePtr, 6, 1.5f);
        }
    }

    memcpy(ptmf, kEnbRoData_Table_827, sizeof(ptmf));
    sub->cb_iter_active = 1U;
    for (i = 0; i < sub->cb_count; i++) {
        CRT____ptmf_scall(sub->cb_array[i], ptmf);
    }
    sub->cb_iter_active = 0U;

    cb_ctx.vtable = gEnbData_Table_272;
    cb_ctx.relay_obj = sub->relay_obj;
    dt_frames = 60.0f * dt;
    for (i = 0; i < sub->sound_slot_count; i++) {
        EnbGhostSoundSlot *slot = &sub->sound_slots[i];

        if (slot->active_flag != 0U && slot->timer >= 0.0f) {
            EnbGhostSoundEvalCursor cursor;

            EnbGhostSound_QueryKeyframes(&cursor, slot, slot->mode, dt_frames);
            while (cursor.cur_node != NULL && cursor.cur_node != cursor.end_node) {
                EnbGhostSoundKeyNode *next_node;
                u8 prev_val;
                u16 adv;

                EnbGhostSound_SyncRefTimer(&cb_ctx, (const u8 *)cursor.cur_node);
                if (slot->timer < 0.0f) {
                    break;
                }
                prev_val = cursor.cur_node->value;
                memcpy(&adv, (const u8 *)cursor.cur_node + 2, sizeof(adv));
                next_node = (EnbGhostSoundKeyNode *)((u8 *)cursor.cur_node + adv);
                cursor.cur_node = next_node;
                cursor.changed_flag = (prev_val != next_node->value) ? 1U : 0U;
            }
            if (slot->timer >= 0.0f && cursor.cur_node == cursor.end_node) {
                if (cursor.changed_flag != 0U) {
                    slot->timer = (slot->loop_flag != 0U) ? 0.0f : -1.0f;
                } else {
                    slot->timer += dt_frames;
                }
            }
        }
    }

    if (sub->voice_cue_timer > 0.0f && sub->voice_cue_weight > 0.0f) {
        EnbPlayerCoord_ApplyStress(&sub->actor_core, (u32)sub->voice_cue_id, dt * sub->voice_cue_weight);
    }
    EnbPlayerCoord_Step(&sub->actor_core, &pad_in, dt);
    EnbGhostModelBind_Step(&sub->model_bind, dt);
    EnbHelmetRenderUnit_StepHeadBob(&sub->extra_unit, dt);
    EnbMi3Player_UpdateAll(&sub->anim_ctrl.mi3_player, (60.0f * sub->anim_speed) * dt);
    if (sub->tex_ctrl != NULL) {
        EnbGhostSubObj_UpdateDt(sub->tex_ctrl, dt);
    }
    EnbWorldVoiceSub_UpdateWorldPose(sub);
    sub->los_hit_obj = NULL;

    if (sub->bound_scene != NULL) {
        u32 scope_los = 0U;
        EnbWorldVoiceRayQueryResult ray_query;
        EnbVec4f ray_seg[2];
        u8 hit_flag;

        EnbProfileScope_Enter(&scope_los, 0xEU);
        EnbGhostRayQuery_Construct(&ray_query, sub->bound_scene);
        EnbWorldVoiceSub_GetEntranceRay(ray_seg, sub, env_view->params_cam->ray_dist);
        hit_flag = EnbGhostRayQuery_EvalSegment(&ray_query, ray_seg);
        sub->los_hit_flag = hit_flag;
        if (hit_flag != 0U) {
            sub->los_hit_pos.x = ray_query.hit_pos.x;
            sub->los_hit_pos.y = ray_query.hit_pos.y;
            sub->los_hit_pos.z = ray_query.hit_pos.z;
            sub->los_hit_pos.w = 1.0f;
            sub->los_hit_obj = ray_query.hit_obj;
        } else {
            EnbVec4f fallback_ray[2];
            EnbWorldVoiceSub_GetEntranceRay(fallback_ray, sub, env_view->params_cam->forward_scale);
            sub->los_hit_pos.x = fallback_ray[0].x + fallback_ray[1].x;
            sub->los_hit_pos.y = fallback_ray[0].y + fallback_ray[1].y;
            sub->los_hit_pos.z = fallback_ray[0].z + fallback_ray[1].z;
            sub->los_hit_pos.w = 1.0f;
        }
        EnbProfileScope_Exit(&scope_los, -1);
    }

    model_pos = (const EnbWorldVoiceModelPos *)sub->anim_ctrl.matrix_array.matrices;
    if (gEnbGp_State_60[0x10] == 0U) {
        EnbVec4f cam_target;
        EnbVec2f pitch_yaw;
        f32 yaw;

        cam_target.x = model_pos->model_pos.x + enb_world_init_s32_bits_to_f32(gEnbBss_Buffer_504);
        cam_target.y = model_pos->model_pos.y + enb_world_init_s32_bits_to_f32(gEnbBss_Buffer_505);
        cam_target.z = model_pos->model_pos.z + enb_world_init_s32_bits_to_f32(gEnbBss_Buffer_506);
        cam_target.w = 1.0f;

        yaw = enb_world_init_wrap_angle_pi(
            Crt_InternalHelper_763(model_pos->forward_dir.x, model_pos->forward_dir.z));
        pitch_yaw.x = sub->extra_unit.cam_pitch;
        pitch_yaw.y = yaw;
        EnbWorldCamCtrl_SetTarget(sub->cam_ctrl_obj, &cam_target, &pitch_yaw);
    } else {
        EnbVec2f pitch_yaw;
        pitch_yaw.x = sub->extra_unit.cam_pitch;
        pitch_yaw.y = sub->extra_unit.cam_yaw;
        EnbWorldCamCtrl_SetTarget(sub->cam_ctrl_obj, &model_pos->cam_target_4f0, &pitch_yaw);
    }
    EnbWorldCamCtrl_Update(sub->cam_ctrl_obj, dt);
    sub->spawn_state->cam_state = (u32)sub->cam_ctrl_obj->cam_state_04;
    sub->spawn_state->cam_blend = sub->cam_ctrl_obj->cam_blend_0c;

    EnbProfileScope_Exit(&scope_outer, -1);
}

/* 0x0020CAF0 */
s32 EnbWorldVoiceTrack_GetZero(void *track_raw) {
    (void)track_raw;
    return 0;
}

/* 0x0020CB00 */
void EnbWorldVoiceSub_ApplyPosObj(void *sub_raw, void *arg_obj) {
    f32 angle = *(const f32 *)((const u8 *)arg_obj + 0x14);

    EnbWorldVoiceSub_ResetState(sub_raw, arg_obj, &angle);
}

/* 0x0020CB30 */
void EnbAudioReverbSub_Cleanup(void *sub) {
    EnbWorldVoiceCtrlObj *ctrl = (EnbWorldVoiceCtrlObj *)sub;
    EnbWorldVoiceUnitHost *archive_a;
    EnbWorldVoiceUnitHost *shader_u;
    EnbWorldVoiceUnitHost *item_u;
    EnbWorldVoiceUnitHost *archive_b;

    if (ctrl->bound_scene != NULL) {
        EnbScene_DetachGhostActor(ctrl->bound_scene, ctrl);
    }
    if (ctrl->relay_obj != NULL) {
        EnbWorldVoiceUnitHost *relay = (EnbWorldVoiceUnitHost *)ctrl->relay_obj;
        relay->vtable->destroy(relay, 1);
    }
    ctrl->relay_obj = NULL;
    EnbGhostModelBind_Cleanup(&ctrl->model_bind);
    EnbRefCountedHandle_Release(&ctrl->extra_unit.ref_handle);

    archive_a = (EnbWorldVoiceUnitHost *)&ctrl->extra_unit.archive_vtable;
    archive_a->vtable->reset(archive_a);

    shader_u = (EnbWorldVoiceUnitHost *)&ctrl->extra_unit.shader_vtable;
    shader_u->vtable->reset(shader_u);

    if (ctrl->extra_unit.sub_obj_b != NULL) {
        EnbWorldVoiceUnitHost *sub_b = (EnbWorldVoiceUnitHost *)ctrl->extra_unit.sub_obj_b;
        sub_b->vtable->destroy(sub_b, 1);
    }
    if (ctrl->extra_unit.sub_obj_a != NULL) {
        EnbWorldVoiceUnitHost *sub_a = (EnbWorldVoiceUnitHost *)ctrl->extra_unit.sub_obj_a;
        sub_a->vtable->destroy(sub_a, 1);
    }
    if (ctrl->extra_unit.emitter_handle >= 0) {
        EnbEchoSoundSys_StopEmitter(gEnbEcho3_AppInstancePtr, (u32)ctrl->extra_unit.emitter_handle);
        ctrl->extra_unit.emitter_handle = -1;
    }

    ctrl->extra_unit.emitter_flag = 0;
    ctrl->extra_unit.sub_obj_a = NULL;
    ctrl->extra_unit.sub_obj_b = NULL;

    if (ctrl->tex_ctrl != NULL) {
        EnbWorldVoiceUnitHost *tex = (EnbWorldVoiceUnitHost *)ctrl->tex_ctrl;
        tex->vtable->destroy(tex, 1);
    }
    EnbAnimCtrl_Release(&ctrl->anim_ctrl);

    item_u = (EnbWorldVoiceUnitHost *)&ctrl->render_body.item_vtable;
    item_u->vtable->reset(item_u);

    archive_b = (EnbWorldVoiceUnitHost *)&ctrl->render_body.archive_vtable;
    archive_b->vtable->reset(archive_b);

    ctrl->tex_ctrl = NULL;
    ctrl->anim_active = -1;
    ctrl->anim_speed = 1.0f;
    EnbGhostEffectHolder_Cleanup(&ctrl->actor_core);

    if (ctrl->cam_ctrl_obj != NULL) {
        EnbWorldVoiceUnitHost *cam = (EnbWorldVoiceUnitHost *)ctrl->cam_ctrl_obj;
        cam->vtable->destroy(cam, 1);
    }

    ctrl->los_hit_pos.x = 0.0f;
    ctrl->los_hit_pos.y = 0.0f;
    ctrl->los_hit_pos.z = 0.0f;
    ctrl->los_hit_obj = NULL;
    ctrl->los_hit_flag = 0U;
    ctrl->ctrl_lock = 1U;
    ctrl->voice_state = 0;
    ctrl->relay_obj = NULL;
    ctrl->cam_ctrl_obj = NULL;
    ctrl->voice_cue_id = 0U;
    ctrl->voice_cue_weight = 0.0f;
    EnbMonitorCamInput_Clear(ctrl->cam_input);
}

/* 0x0020CCE0 */
void *EnbWorldVoiceGraphA_Destroy(void *self_raw, s16 delete_flag) {
    EnbWorldVoiceGraphA *self = (EnbWorldVoiceGraphA *)self_raw;

    if (self != NULL) {
        self->vtable = gEnbData_Table_440;
        self->sound_slot.vtable = kEnbGhostSoundSubB_Vtable;
        self->sound_slot.slot_obj = NULL;
        self->sound_slot.sub_vtable = kEnbGhostSoundSubA_Vtable;
        self->sound_slot.sub_vtable = kEnbMapGridSlot_Vtable;
        EnbVisionFrustum_Destroy(&self->frustum_state, -1);
        self->vtable = kEnbBaseSceneObject_Vtable;
        self->vtable = kEnbBaseSceneObject_AltVtable;
    }
    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(self);
    }
    return self;
}

/* 0x0020CDB0 */
void *EnbWorldVoiceGraphB_Destroy(void *self_raw, s16 delete_flag) {
    EnbWorldVoiceGraphB *self = (EnbWorldVoiceGraphB *)self_raw;

    if (self != NULL) {
        self->vtable = gEnbData_Table_439;
        EnbWorldGraphB_ReleaseNodes(self);
        self->region_node_9ec.vtable = (const EnbWorldVoiceUnitVtable *)kEnbGhostRegionNode_Vtable;
        self->region_node_9ec.vtable = (const EnbWorldVoiceUnitVtable *)&kEnbMiBase_Vtable;
        EnbSceneResHeader_ResetBuf(&self->res_hdr_9d4);
        self->res_hdr_9d4.vtable = (const EnbWorldVoiceUnitVtable *)kEnbSceneLinkCursor_Vtable;
        EnbOwnedMemBuf_Clear((EnbOwnedMemBuf *)&self->res_hdr_9d4);
        self->sub_slot_590.vtable = (const EnbWorldVoiceUnitVtable *)gEnbData_Table_438;
        self->sub_slot_590.vtable = (const EnbWorldVoiceUnitVtable *)gEnbData_Table_437;
        enb_world_init_destroy_zone_block(&self->zone_a);
    }
    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(self);
    }
    return self;
}

/* 0x0020CED0 */
void *EnbWorldVoiceGraphC_Destroy(void *self_raw, s16 delete_flag) {
    EnbWorldVoiceGraphC *self = (EnbWorldVoiceGraphC *)self_raw;

    if (self != NULL) {
        self->vtable = gEnbData_Table_436;
        EnbWorldGraphC_ReleaseNodes(self);
        self->region_node_b7c.vtable = (const EnbWorldVoiceUnitVtable *)kEnbGhostRegionNode_Vtable;
        self->region_node_b7c.vtable = (const EnbWorldVoiceUnitVtable *)&kEnbMiBase_Vtable;
        self->region_node_b24.vtable = (const EnbWorldVoiceUnitVtable *)kEnbGhostRegionNode_Vtable;
        self->region_node_b24.vtable = (const EnbWorldVoiceUnitVtable *)&kEnbMiBase_Vtable;
        self->region_node_acc.vtable = (const EnbWorldVoiceUnitVtable *)kEnbGhostRegionNode_Vtable;
        self->region_node_acc.vtable = (const EnbWorldVoiceUnitVtable *)&kEnbMiBase_Vtable;
        enb_world_init_destroy_zone_block(&self->zone_b);
        enb_world_init_destroy_zone_block(&self->zone_a);
    }
    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(self);
    }
    return self;
}

/* 0x0020D030 */
s32 EnbWorldVoiceSub_Init(void *voice_sub) {
    EnbWorldVoiceCtrlObj *ctrl = (EnbWorldVoiceCtrlObj *)voice_sub;
    char model_path[256];
    char scb_path[256];
    const char *formatted_model;
    const char *formatted_scb;
    void *tex_raw;
    EnbVmdCtrlObject *vmd_slot;
    EnbWorldVoiceGraphA *graph;
    u32 tracker_tag = 0U;
    f32 start_angle;
    void *node_mem;
    EnbWorldVoiceFilterNode *node;
    void *proxy_mem;

    EnbAudioReverbSub_Cleanup(ctrl);
    formatted_model = EnbPathStatic_Format(model_path, 1, kEnbStr_char_cha_c_c001_c_c001_m);
    (void)formatted_model;

    if (ctrl->tex_ctrl != NULL) {
        EnbWorldVoiceUnitHost *old_tex = (EnbWorldVoiceUnitHost *)ctrl->tex_ctrl;
        old_tex->vtable->destroy(old_tex, 1);
    }
    EnbAnimCtrl_Release(&ctrl->anim_ctrl);

    {
        EnbWorldVoiceUnitHost *item_u = (EnbWorldVoiceUnitHost *)&ctrl->render_body.item_vtable;
        EnbWorldVoiceUnitHost *archive_u = (EnbWorldVoiceUnitHost *)&ctrl->render_body.archive_vtable;

        item_u->vtable->reset(item_u);
        archive_u->vtable->reset(archive_u);
        ctrl->tex_ctrl = NULL;
        ctrl->anim_active = -1;
        ctrl->anim_speed = 1.0f;

        archive_u->vtable->bind_arg(archive_u, model_path);
        item_u->vtable->bind_arg(item_u, archive_u);
    }

    if (gEnbMemoryArena_Initialized == 0) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, (void *)EnbMemoryArena_Destroy, gEnbBss_Buffer_510);
        gEnbMemoryArena_Initialized = 1U;
    }
    tex_raw = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0, 0x14, kEnbStr_TexCtrl);
    if (tex_raw != NULL) {
        tex_raw = EnbMapObjScalarFadeSlot_Init(tex_raw);
    }
    ctrl->tex_ctrl = tex_raw;
    EnbMapObjAnimGroup_BuildFromModel(ctrl->tex_ctrl, (u8 *)ctrl->render_body.model_res + 0xB8);
    EnbMapObjAnimGroup_SetAllVisible(ctrl->tex_ctrl, 1);

    EnbAnimCtrl_InitWithMatrices(
        &ctrl->anim_ctrl,
        (EnbMi2AniFile *)&ctrl->pose_state.pose_slot[0x28],
        ctrl->render_body.mat_buf,
        ctrl->render_body.mat_count);

    vmd_slot = EnbModelMatrixSlot_GetVmdSlot(
        (EnbModelMatrixRenderSlot *)&ctrl->render_body.item_vtable,
        3);
    ctrl->shadow_caster[0] = (u32)(uptr)vmd_slot;
    ctrl->shadow_caster[1] = (u32)(uptr)ctrl->render_body.mat_buf;
    ctrl->shadow_caster[2] = (u32)ctrl->render_body.mat_count;
    ctrl->anim_speed = 1.0f;

    if (ctrl->anim_active != 0) {
        EnbAnimCtrl_PlayClip(&ctrl->anim_ctrl, 0, -1.0f);
        ctrl->anim_active = 0;
    }

    graph = (EnbWorldVoiceGraphA *)EnbMemoryArena_OpNewArray(0x230, (const char *)kEnbRoData_Table_2393);
    if (graph != NULL) {
        graph->vtable = kEnbBaseSceneObject_AltVtable;
        graph->vtable = kEnbBaseSceneObject_Vtable;
        graph->vtable = gEnbData_Table_440;
        EnbVisionFrustum_Construct(&graph->frustum_state, 1.0f);
        graph->sound_slot.vtable = kEnbGhostSoundSubB_Vtable;
        graph->sound_slot.sub_vtable = kEnbMapGridSlot_Vtable;
        graph->sound_slot.data_ptr = (u8 *)&graph->sound_slot.sub_vtable + 0x10;
        graph->sound_slot.slot_obj = NULL;
        graph->sound_slot.slot_cap = 4;
        graph->sound_slot.sub_vtable = kEnbGhostSoundSubA_Vtable;
        EnbWorldCamCtrl_Construct(graph);
    }
    ctrl->cam_ctrl_obj = (EnbWorldVoiceCamCtrl *)graph;
    EnbGhostU32Buf_Append(&graph->sound_slot, &ctrl->render_body);
    EnbGhostSoundArray_BindFromConfig(&ctrl->sound_slots, 4, ctrl->render_body.sound_cfg);
    EnbPlayerCoord_Construct(&ctrl->actor_core);

    EnbMemTracker_TagPtr(&tracker_tag, (const char *)kEnbRoData_Table_2394);
    EnbHelmetRenderUnit_LoadAssets(&ctrl->extra_unit, ctrl);
    EnbGhostU32Buf_Append(ctrl->pose_state.pose_slot, &ctrl->extra_unit);
    EnbGhostU32Buf_Append(&((EnbWorldVoiceGraphA *)ctrl->cam_ctrl_obj)->sound_slot, &ctrl->extra_unit);
    EnbMemTracker_DetachScope(&tracker_tag, -1);

    memcpy(&start_angle, kEnbRoData_Table_1874, sizeof(start_angle));
    EnbPlayerCoord_InitTransform(&ctrl->actor_core, kEnbRoData_Table_1873, &start_angle);
    EnbGhostModelBind_AttachToUnit(&ctrl->model_bind, ctrl);

    node_mem = EnbMemoryArena_OpNewArray(0xF0, kEnbStr_PlayerCharaManipulator);
    if (node_mem != NULL) {
        node_mem = EnbWorldVoiceSub_ConstructNode(node_mem, ctrl);
    }
    ctrl->relay_obj = node_mem;
    node = (EnbWorldVoiceFilterNode *)node_mem;
    if (node->actor_proxy != NULL) {
        EnbWorldVoiceUnitHost *old_proxy = (EnbWorldVoiceUnitHost *)node->actor_proxy;
        old_proxy->vtable->destroy(old_proxy, 1);
    }
    node->actor_proxy = NULL;

    proxy_mem = EnbMemoryArena_OpNewArray(0x0C, (const char *)kEnbRoData_Table_2392);
    if (proxy_mem != NULL) {
        proxy_mem = EnbGhostActorProxy_Construct(proxy_mem, node);
    }
    node->actor_proxy = proxy_mem;
    formatted_scb = EnbPathStatic_Format(scb_path, 7, kEnbStr_ghost_player_scb);
    EnbSceneObj_LoadFilterTag(node, (void *)(uptr)formatted_scb, node->actor_proxy);
    EnbWorldCamCtrl_RestoreState(ctrl->cam_ctrl_obj, (s32)ctrl->spawn_state->cam_state, ctrl->spawn_state->cam_blend);
    return 1;
}

/* 0x0020D3E0 */
void *EnbWorldVoiceSub_Construct(void *voice_sub, void *spawn_state) {
    EnbWorldVoiceCtrlObj *ctrl = (EnbWorldVoiceCtrlObj *)voice_sub;
    EnbWorldVoiceRenderBody *body = &ctrl->render_body;
    EnbWorldVoiceModelBind *bind = &ctrl->model_bind;
    EnbWorldVoiceExtraUnit *extra = &ctrl->extra_unit;

    ctrl->vtable = kEnbBaseSceneObject_AltVtable;
    ctrl->vtable = kEnbBaseSceneObject_Vtable;
    ctrl->bound_scene = (EnbGhostSceneState *)kEnbGhostModelNodeBase_Vtable;
    ctrl->vtable = kEnbGhostModelNodeBase_Vtable;
    ctrl->type_desc = EnbTypeId_GetDefault();
    EnbRefCountedTarget_Init(ctrl->link_14);
    EnbGhostActorSub_Init(ctrl);

    ctrl->cb_vtable = kEnbWorldTrackGroup_Vtable;
    ctrl->cb_iter_active = 0U;
    ctrl->cb_vtable = kEnbGhostModelNodeA_Vtable;
    ctrl->cb_array = (void **)((u8 *)ctrl + 0x30);
    ctrl->cb_count = 0;
    ctrl->cb_cap = 0x10;
    ctrl->cb_vtable = kEnbGhostModelNodeB_Vtable;

    ctrl->vtable = kEnbGhostRenderUnit_BaseVtable;
    ctrl->bound_scene = (EnbGhostSceneState *)kEnbGhostRenderUnit_SubA_Vtable;
    ctrl->cb_vtable = kEnbGhostRenderUnit_SubB_Vtable;

    EnbBaseSceneObject_Init(body);
    EnbWorldVoiceNodeBase_Init(&body->draw_sub_vtable);
    body->vtable = kEnbGhostModelNode_Vtable;
    body->archive_vtable = (const EnbWorldVoiceUnitVtable *)kEnbGhostModelNode_SubVtable;
    EnbSceneArchive_Construct(&body->archive_body);
    EnbDebugShaderEntry_Construct(&body->item_vtable);
    EnbItemModelUnit_Construct(&ctrl->anim_ctrl);
    EnbWorldVoiceVec3_Zero(ctrl->shadow_caster);
    EnbWorldVoiceEffectSub_Construct(ctrl->render_unit);
    EnbGhostModelNode_InitAnimState(body);

    bind->vtable = kEnbGhostEffectSlot_Vtable;
    EnbCamAxisSmoother_Init((u8 *)bind + 0x28);
    EnbCamAxisSmoother_Init((u8 *)bind + 0x3C);
    EnbGhostBlurSub_Reset((u8 *)bind + 0x18);
    EnbPlayerStressState_ClearFlags((u8 *)bind + 0x50);
    bind->sub_vtable = kEnbGhostModelBind_SubVtable;
    bind->vtable = kEnbGhostModelBind_Vtable;
    bind->bind_scale = 0.5f;
    EnbGhostModelBind_InitSmoothers(bind);
    EnbGhostEffectHolder_Construct(&ctrl->actor_core, body, &ctrl->sound_slots);

    EnbBaseSceneObject_Init(extra);
    extra->vtable = kEnbGhostRenderUnit_Vtable;
    EnbSceneArchive_Construct(&extra->archive_body);
    EnbWorldVoiceSlot_Identity(&extra->sub_obj_a);
    EnbDebugShaderEntry_Construct(&extra->shader_vtable);
    EnbWorldVoiceFlag_SetMinusOne(&extra->emitter_handle);
    EnbGhostHandle4D6C_Construct(&extra->ref_handle);
    EnbDrawZOrderTable_Construct((u8 *)&extra->ref_handle + 0x0C);
    EnbWorldVoiceSub970_ResetPtrs(extra);

    ctrl->sound_slots = NULL;
    ctrl->sound_slot_count = 0;
    ctrl->sound_owned = 0U;
    ctrl->voice_cue_limit = 1.0f;
    ctrl->voice_cue_id = 0U;
    ctrl->voice_cue_weight = 0.0f;
    ctrl->pose_owner = &ctrl->pose_state;
    ctrl->los_hit_pos.w = 1.0f;
    EnbMonitorCamInput_Init(ctrl->cam_input, 0U);
    ctrl->spawn_state = (EnbWorldVoiceCamInputState *)spawn_state;
    ctrl->los_hit_pos.x = 0.0f;
    ctrl->los_hit_pos.y = 0.0f;
    ctrl->los_hit_pos.z = 0.0f;
    ctrl->los_hit_obj = NULL;
    ctrl->los_hit_flag = 0U;
    ctrl->ctrl_lock = 1U;
    ctrl->voice_state = 0;
    ctrl->relay_obj = NULL;
    ctrl->cam_ctrl_obj = NULL;
    EnbMonitorCamInput_Clear(ctrl->cam_input);
    return ctrl;
}

/* 0x0020D670 */
void *EnbWorldVoiceSubObj_Destroy(void *self_raw, s16 delete_flag) {
    EnbWorldVoiceSubObj *self = (EnbWorldVoiceSubObj *)self_raw;

    if (self != NULL) {
        self->vtable = kEnbGhostModelBind_SubVtable;
        self->vtable = kEnbDrawBase_Vtable;
    }
    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(self);
    }
    return self;
}

/* 0x0020D6D0 */
void *EnbWorldVoiceFlag_SetMinusOne(void *obj_raw) {
    *(s32 *)obj_raw = -1;
    return obj_raw;
}

/* 0x0020D6E0 */
void *EnbWorldVoiceSlot_Identity(void *obj_raw) {
    return obj_raw;
}

/* 0x0020D6F0 */
void *EnbWorldVoiceEffectSub_Construct(void *obj_raw) {
    EnbWorldVoiceEffectSub *self = (EnbWorldVoiceEffectSub *)obj_raw;

    self->vtable = kEnbDrawBase_Vtable;
    self->vtable = kEnbGhostEffectSub_Vtable;
    self->vtable = kEnbGhostEffectHolder_SubVtable;
    self->weight_val = 1.0f;
    return self;
}

/* 0x0020D730 */
void *EnbWorldVoiceVec3_Zero(void *obj_raw) {
    u32 *vec = (u32 *)obj_raw;

    vec[0] = 0U;
    vec[1] = 0U;
    vec[2] = 0U;
    return obj_raw;
}

/* 0x0020D750 */
void *EnbWorldVoiceNodeBase_Init(void *obj_raw) {
    EnbWorldVoiceSubObj *self = (EnbWorldVoiceSubObj *)obj_raw;

    self->vtable = kEnbDrawBase_Vtable;
    return self;
}

/* 0x0020D770 */
const char *EnbWorldVoiceGraph_GetTypeName(void) {
    return (const char *)kEnbRoData_Table_2384;
}

/* 0x0020D780 */
void EnbWorldVoiceSub970_ResetPtrs(void *obj_raw) {
    EnbWorldVoiceExtraUnit *extra = (EnbWorldVoiceExtraUnit *)obj_raw;

    extra->emitter_flag = 0;
    extra->sub_obj_a = NULL;
    extra->sub_obj_b = NULL;
}
