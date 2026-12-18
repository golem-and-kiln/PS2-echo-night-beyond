/* Ghost VMD controller lifecycle, hierarchy matrix propagation, and fade filter operations. */

#include <string.h>

#include "common.h"
#include "types/all_types.h"
#include "globals.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

#include "game_protos.h"
#include "render/ghost_vmd_ctrl_ops.h"

void EnbGhostVmdDebug_BuildTweakerMenu(void *unused_arg, s32 unused_flag);

static void enb_ghost_vmd_step_filter_and_fade(EnbGhostVmdCtrl *ctrl, f32 dt) {
    const void *cam_flag_raw = kEnbRoData_Table_413;
    const u8 *cam_flag = cam_flag_raw;

    if (*cam_flag != 0U) {
        EnbGhostCamShake_Step(&ctrl->tint_overlay);
    }

    EnbGhostVmdFilter_UpdateInterp(&ctrl->filter, dt);
    CRT__memcpy(&ctrl->tint_overlay.reserved_60[0x08], &ctrl->filter.keys[0], sizeof(ctrl->filter.keys[0]));
    CRT__memcpy(&ctrl->tint_overlay.reserved_60[0x18], &ctrl->filter.keys[3], sizeof(ctrl->filter.keys[3]));
    EnbGhostVmdFilter_StepEnvelope(&ctrl->envelope, dt);

    if (ctrl->fade_duration > 0.0f) {
        f32 ratio;
        ctrl->fade_elapsed += dt;
        if (ctrl->fade_elapsed >= ctrl->fade_duration) {
            ratio = 1.0f;
            ctrl->fade_duration = 0.0f;
        } else {
            ratio = ctrl->fade_elapsed / ctrl->fade_duration;
        }
        ctrl->fade_current = ctrl->fade_start + ((ctrl->fade_end - ctrl->fade_start) * ratio);
    }
}

/* 0x001BBA50 */
void EnbVmdCtrl_SetAlphaBlendMode(void *vmd_ctrl, u8 mode, f32 duration) {
    EnbGhostVmdCtrl *ctrl = vmd_ctrl;
    const void *env_raw = gEnbScene_DefaultEnvRootPtr->env_view;
    const EnbGhostEnvView *ghost_env = env_raw;
    const EnbGhostEnvMetrics134 *metrics = ghost_env->metrics_134;
    u32 timer_color = 0U;
    s32 is_mode5;

    EnbGhostVmdFilter_SetPreset(&ctrl->filter, (s32)mode, duration);
    is_mode5 = (ctrl->filter.mode_00 == 5U) ? 1 : 0;

    ctrl->envelope.preset_id = (is_mode5 != 0) ? 0 : -1;
    ctrl->envelope.time_78 = 0.0f;
    ctrl->envelope.time_70 = 0.0f;
    ctrl->envelope.init_val_74 = metrics->init_val_0c;
    ctrl->envelope.state_7c = (is_mode5 != 0) ? 1U : 0U;

    EnbGhostVmdFilter_StepEnvelope(&ctrl->envelope, 0.0f);
    EnbColorLerp_SetImmediate(gEnbWorld_StepTimerState, &timer_color);
}

/* 0x001BBB30 */
void EnbGhostVmdCtrl_UpdateFadeBounds(void *vmd_ctrl, const f32 *fade_bounds) {
    EnbGhostVmdCtrl *ctrl = vmd_ctrl;
    void *warn_a_raw = kEnbRoData_Table_436;
    u8 *warn_a = warn_a_raw;
    void *warn_b_raw = kEnbRoData_Table_437;
    u8 *warn_b = warn_b_raw;

    if (fade_bounds[0] == 0.0f && fade_bounds[1] == 0.0f && *warn_a != 0U) {
        const void *msg_raw = kEnbRoData_Table_1966;
        const char *msg = msg_raw;
        if (EnbDebug_AssertPrompt(kEnbStr_EN3_GhostModel_cpp, 0x6FD, msg) == 0) {
            *warn_a = 0U;
        }
    }

    if (fade_bounds[2] == 0.0f && fade_bounds[3] == 0.0f && *warn_b != 0U) {
        const void *msg_raw = kEnbRoData_Table_1967;
        const char *msg = msg_raw;
        if (EnbDebug_AssertPrompt(kEnbStr_EN3_GhostModel_cpp, 0x6FF, msg) == 0) {
            *warn_b = 0U;
        }
    }

    ctrl->filter_sub.fade_bounds[0] = fade_bounds[0];
    ctrl->filter_sub.fade_bounds[1] = fade_bounds[1];
    ctrl->filter_sub.fade_bounds[2] = fade_bounds[2];
    ctrl->filter_sub.fade_bounds[3] = fade_bounds[3];
}

/* 0x001BBC70 */
void EnbGhostVmdCtrl_UpdateWorldPose(void *vmd_ctrl, const EnbMat44 *probe_mtx) {
    EnbGhostVmdCtrl *ctrl = vmd_ctrl;
    EnbGhostPoseOwner_UpdateWorldPose(&ctrl->anim_ctrl.mi3_player, probe_mtx);
}

/* 0x001BBC80 */
void EnbGhostPoseOwner_UpdateWorldPose(void *owner_raw, const EnbMat44 *parent_mtx) {
    EnbMi3Player *player = owner_raw;
    EnbMi3Obj *root = player->objs;

    if (root == NULL) {
        return;
    }

    if ((root->flags & 0x8U) == 0U) {
        EnbGhostPoseNode_UpdateWorldMatrix(root, parent_mtx);
    }

    if (root->first_child != NULL) {
        EnbGhostPoseNode_PropagateBranch(root->first_child, root->bind_target, 1, 1);
    }
    if (root->next_sibling != NULL) {
        EnbGhostPoseNode_PropagateBranch(root->next_sibling, parent_mtx, 1, 1);
    }
}

/* 0x001BBD10 */
void EnbGhostPoseNode_PropagateBranch(void *node_raw, const EnbMat44 *parent_mtx, s32 do_child, s32 do_sibling) {
    EnbMi3Obj *node = node_raw;

    if ((node->flags & 0x8U) == 0U) {
        EnbMat44 world_mat;
        EnbVu0_MulMatrices(&world_mat, &node->local_matrix, parent_mtx);
        EnbVu0_CopyMat44(node->bind_target, &world_mat);
    }

    if (do_child != 0 && node->first_child != NULL) {
        EnbGhostPoseNode_PropagateBranch(node->first_child, node->bind_target, 1, 1);
    }
    if (do_sibling != 0 && node->next_sibling != NULL) {
        EnbGhostPoseNode_PropagateBranch(node->next_sibling, parent_mtx, 1, 1);
    }
}

/* 0x001BC010 */
EnbMat44 *EnbGhostPoseNode_UpdateWorldMatrix(void *node_raw, const EnbMat44 *parent_mtx) {
    EnbMi3Obj *node = node_raw;
    EnbMat44 world_mat;

    EnbVu0_MulMatrices(&world_mat, &node->local_matrix, parent_mtx);
    EnbVu0_CopyMat44(node->bind_target, &world_mat);
    return node->bind_target;
}

/* 0x001BC0D0 */
void EnbGhostVmdCtrl_StepFilterAndScale(void *vmd_ctrl, f32 dt) {
    EnbGhostVmdCtrl *ctrl = vmd_ctrl;
    enb_ghost_vmd_step_filter_and_fade(ctrl, dt);
}

void EnbGhostVmdCtrl_ClearRuntime(void *vmd_ctrl) {
    EnbGhostVmdCtrl_StepFilterAndScale(vmd_ctrl, 0.0f);
}

/* 0x001BC1F0 */
void EnbGhostVmdCtrl_StepModel(void *vmd_ctrl, f32 dt) {
    EnbGhostVmdCtrl *ctrl = vmd_ctrl;

    EnbMi3Player_UpdateAll(&ctrl->anim_ctrl.mi3_player, 60.0f * dt);
    enb_ghost_vmd_step_filter_and_fade(ctrl, dt);
}

/* 0x001BC320 */
void EnbGhostVmdModel_Cleanup(void *model_raw) {
    EnbGhostVmdCtrl *ctrl = model_raw;

    if (ctrl->bone_mats != NULL) {
        void *mats_raw = ctrl->bone_mats;
        char *mats_bytes = mats_raw;
        EnbMemoryArena_Delete(mats_bytes - 0x10);
    }

    EnbGhostVmdEffect_Init(model_raw);
}

/* 0x001BC360 */
s32 EnbGhostVmdCtrl_InitWithConfig(void *vmd_ctrl, const void *config) {
    EnbGhostVmdCtrl *ctrl = vmd_ctrl;
    const EnbSceneModelUnit *unit = config;
    const EnbModelResData *res = unit->model_main.res;
    const void *tag_raw = kEnbRoData_Table_1968;
    const char *tag = tag_raw;
    s16 bone_count16 = 0;
    void *raw_mem;
    char path_buf[256];
    EnbName32 stem_name;
    const char *file_name;
    const s32 max_prefix = 3;
    const void *ro_len_raw = kEnbRoData_Table_435;
    const s32 *ro_len_ptr = ro_len_raw;
    const s32 *clamped_len;
    char *term;

    EnbGhostVmdModel_Cleanup(ctrl);
    ctrl->model_unit = unit;

    CRT__memcpy(&bone_count16, &res->reserved_08[0x08], sizeof(s16));
    ctrl->bone_count = (s32)bone_count16;

    raw_mem = EnbMemoryArena_OpNew((u32)((ctrl->bone_count << 6) + 0x10), tag);
    ctrl->bone_mats = CRT____construct_new_array(
        raw_mem,
        EnbMat44_ConstructSelf,
        NULL,
        (s32)sizeof(EnbMat44),
        ctrl->bone_count
    );

    {
        EnbModelRefSlotV2 slot_copy = unit->model_main;
        EnbGhostCtrlRoPtr empty_param;
        empty_param.ro = kEnbStr_EmptySceneName;
        EnbModelRef_UpdateBindMatrices(&slot_copy, ctrl->bone_mats, ctrl->bone_count, empty_param.rw);
    }

    if (unit->ani_file.chunk_container != NULL) {
        EnbMi2AniFile ani_copy = unit->ani_file;
        if (EnbAnimCtrl_InitWithMatrices(&ctrl->anim_ctrl, &ani_copy, ctrl->bone_mats, ctrl->bone_count) == 0) {
            return 0;
        }
    }

    if (*res->type_tag_ptr != 5U) {
        EnbModelRefSlotV2 slot_copy = unit->model_main;
        EnbTextureBank tex_copy = unit->tex_bank;
        EnbVmd_DryRunWithOptions(&ctrl->vmd_ctrl, &slot_copy, &tex_copy, 0);
    }

    EnbGhostTintOverlay_Init(&ctrl->tint_overlay);

    EnbPathStatic_Format(path_buf, 0, res->name);
    file_name = EnbPath_GetFileName(path_buf);
    EnbName32_FormatArg(&stem_name, file_name);
    if (strcmp(stem_name.text, kEnbStr_c_e056_ini_ap2) == 0) {
        ctrl->tint_overlay.env_mode = 1U;
    }

    clamped_len = EnbMath_MinS32Ptr(ro_len_ptr, &max_prefix);
    term = Crt_InternalHelper_091(stem_name.text, *clamped_len);
    *term = '\0';

    if (strcmp(stem_name.text, kEnbStr_c_c) == 0 && gEnbWorld_ActiveInstance != NULL) {
        const u8 *world_bytes = gEnbWorld_ActiveInstance;
        s32 cam_val = 0;
        CRT__memcpy(&cam_val, &world_bytes[0xA1C], sizeof(s32));
        ctrl->camera_param = cam_val;
    }

    EnbGhostVmdDebug_BuildTweakerMenu(&gEnbGhost_OverlayOriginX, 0);
    ctrl->runtime_state_a = 0;
    ctrl->runtime_state_b = 0;
    return 1;
}

/* 0x001BC530 */
void EnbGhostVmdCtrl_Construct(void *vmd_ctrl) {
    EnbGhostVmdCtrl *ctrl = vmd_ctrl;
    const void *anim_vt = kEnbGhostSoundSlot_Vtable;
    const void *vmd_vt = kEnbVmdTempObject_Vtable;
    const void *buf_vt = kEnbPrintOwnedBufSub_Vtable;
    const void *env_vt = kEnbGhostVmdTrackSub_Vtable;
    const f32 one_val = 1.0f;

    ctrl->vtable = kEnbGhostVmdModel_Vtable;
    ctrl->anim_ctrl.vtable = anim_vt;
    ctrl->anim_ctrl.matrix_array.matrices = NULL;
    ctrl->anim_ctrl.matrix_array.count = 0;
    ctrl->anim_ctrl.matrix_array.owned = 0U;
    ctrl->anim_ctrl.mi3_player.vtable = &kEnbGhostSoundSlotBase_Vtable;
    EnbMi3Player_Construct(&ctrl->anim_ctrl.mi3_player);
    ctrl->anim_ctrl.ani_file = NULL;

    ctrl->filter.mode_00 = 2U;
    ctrl->filter.cur_val_08 = 1.0f;
    ctrl->filter.cur_val_14 = 1.0f;
    ctrl->filter.b_start_18 = 1.0f;
    ctrl->filter.b_end_1c = 1.0f;
    ctrl->filter.interp_t_20 = 0.0f;
    ctrl->filter.interp_dur_24 = 1.0f;
    ctrl->reserved_b8 = NULL;

    EnbGhostPacketSub_Construct(&ctrl->tint_overlay);

    ctrl->vmd_ctrl.vtable = vmd_vt;
    ctrl->vmd_ctrl.packet_cursor.base_ptr = NULL;
    ctrl->vmd_ctrl.packet_cursor.write_ptr = NULL;
    ctrl->vmd_ctrl.packet_cursor.limit_ptr = NULL;
    ctrl->vmd_ctrl.packet_cursor.owned = 0U;
    ctrl->vmd_ctrl.bone_matrices = NULL;
    ctrl->vmd_ctrl.bone_count = 0;
    ctrl->vmd_ctrl.owned_bones = 0U;
    ctrl->vmd_ctrl.scratch_buf_38.vtable = buf_vt;
    ctrl->vmd_ctrl.scratch_buf_38.data = NULL;
    ctrl->vmd_ctrl.scratch_buf_38.size = 0U;
    ctrl->vmd_ctrl.scratch_buf_38.owned = 0U;
    ctrl->vmd_ctrl.mesh_packets = NULL;
    ctrl->vmd_ctrl.mesh_packet_count = 0;
    ctrl->vmd_ctrl.owned_mesh_packets = 0U;
    EnbVmd_InitDefaultRenderOpts(&ctrl->vmd_ctrl.vu1);
    ctrl->vmd_ctrl.dry_run_flag = 1U;
    if (ctrl->vmd_ctrl.vtable != NULL && ctrl->vmd_ctrl.vtable->reset_state != NULL) {
        ctrl->vmd_ctrl.vtable->reset_state(&ctrl->vmd_ctrl);
    }

    ctrl->slot_sub.vtable = kEnbGhostVmdSlotSub_Vtable;
    ctrl->slot_sub.owner = ctrl;

    CRT__memcpy(&ctrl->envelope.reserved_00[0], &env_vt, sizeof(env_vt) <= sizeof(ctrl->envelope.reserved_00) ? sizeof(env_vt) : sizeof(ctrl->envelope.reserved_00));
    CRT__memcpy(&ctrl->envelope.reserved_0c[0x10], &one_val, sizeof(f32));
    CRT__memcpy(&ctrl->envelope.reserved_0c[0x30], &one_val, sizeof(f32));
    ctrl->envelope.out_key.tag_word = 0x3F800000;
    EnbGhostVmdFilter_ResetEnvelope(&ctrl->envelope);

    ctrl->filter_sub.vtable = kEnbGhostVmdFilter_Vtable;
    ctrl->filter_sub.reserved_04 = 0U;
    ctrl->filter_sub.reserved_08 = 0U;
    ctrl->filter_sub.owner = ctrl;

    ctrl->rig_sub.vtable = kEnbGhostVmdRigSubA_Vtable;
    ctrl->rig_sub.rig_scale = 1.0f;

    ctrl->camera_param = 0;
    ctrl->fade_start = 1.0f;
    ctrl->fade_end = 1.0f;
    ctrl->fade_duration = 0.0f;
    ctrl->fade_elapsed = 0.0f;
    EnbGhostVmdEffect_Init(vmd_ctrl);
}

/* 0x001BC760 */
void *EnbGhostVmdSlotSub_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostVmdSlotSub *slot = self_raw;

    if (slot != NULL) {
        slot->vtable = kEnbDrawBase_Vtable;
        if ((s32)delete_flag > 0) {
            EnbMemoryArena_DeleteArray(slot);
        }
    }
    return slot;
}
