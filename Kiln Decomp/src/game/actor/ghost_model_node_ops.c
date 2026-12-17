#include "actor/ghost_model_node_ops.h"
#include "globals.h"
#include "game_protos.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

/* 0x0020ED30 */
void EnbGhostModelNode_InitAnimState(void *node_raw) {
    EnbGhostModelNodeState *node = node_raw;

    node->anim_group_98c = NULL;
    node->cur_anim_id_990 = -1;
    node->anim_speed_9c0 = 1.0f;
}

/* 0x0020ED50 */
void EnbGhostModelNode_PlayAnimGroupClip(void *node_raw, s32 delay_frames) {
    EnbGhostModelNodeState *node = node_raw;

    if (node->anim_group_98c != NULL) {
        EnbMapObjAnimGroup_PlayClipWithDelay(node->anim_group_98c, 1, delay_frames);
    }
}

/* 0x0020ED80 */
void EnbGhostModelNode_PlayClip(void *node_raw, s32 clip_id, s32 force_restart, f32 blend_speed) {
    EnbGhostModelNodeState *node = node_raw;

    node->anim_speed_9c0 = blend_speed;
    if (force_restart != 0) {
        EnbAnimCtrl_PlayClip(&node->anim_ctrl_994, clip_id, 0.0f);
        node->cur_anim_id_990 = clip_id;
        return;
    }

    if (clip_id != node->cur_anim_id_990) {
        EnbAnimCtrl_PlayClip(&node->anim_ctrl_994, clip_id, -1.0f);
        node->cur_anim_id_990 = clip_id;
    }
}

/* 0x0020EE00 */
void EnbGhostModelNode_DrawWithParentMatrix(void *node_raw, void *view_raw) {
    EnbGhostModelNodeState *node = node_raw;
    EnbGhostModelViewArg *view = view_raw;
    EnbMat44 saved_root_mat;
    EnbMat44 backup_mats[30];
    const EnbMat44 *parent_mat;
    EnbMat44 *bone_mats;
    s32 bone_count;
    s32 i;

    if (view->parent_node_480 == NULL) {
        return;
    }

    sceVu0CopyMatrix(saved_root_mat.m, view->work_mat_1a0.m);
    (void)saved_root_mat;
    sceVu0CopyMatrix(backup_mats[0].m, node->pose_owner_9a4.bone_mats_14->m);

    bone_mats = node->pose_owner_9a4.bone_mats_14;
    bone_count = node->pose_owner_9a4.bone_count_10;

    if ((u32)bone_count >= 0x1FU) {
        u8 *flag_bytes = (void *)kEnbRoData_Table_810;
        if (flag_bytes[0] != 0U) {
            const char *fmt = (const void *)kEnbRoData_Table_2397;
            s32 keep = EnbDebug_AssertPrompt(kEnbStr_EN3_Player_cpp, 0x87, fmt, 0x1E);
            flag_bytes[0] = ((keep & 0xFF) == 1) ? 1U : 0U;
        }
        return;
    }

    parent_mat = view->parent_node_480->parent_mat_30;
    for (i = 0; i < bone_count; i++) {
        sceVu0CopyMatrix(backup_mats[i].m, bone_mats[i].m);
        sceVu0MulMatrix(bone_mats[i].m, parent_mat->m, bone_mats[i].m);
    }

    node->vtable->submit_model(node, view);

    for (i = 0; i < bone_count; i++) {
        sceVu0CopyMatrix(bone_mats[i].m, backup_mats[i].m);
    }
}

/* 0x0020EF70 */
void EnbGhostModelNode_SubmitDraw(void *node_raw, void *view_raw) {
    EnbGhostModelNodeState *node = node_raw;
    EnbGhostModelViewArg *view = view_raw;
    EnbMat44 tmp_mat;
    EnbMat44 xf_mat;
    EnbMat44 rot_mat;
    EnbMat44 out_mat;
    s32 scope_token = 0;

    EnbProfileScope_Enter(&scope_token, 0x0FU);

    if (node->anim_group_98c != NULL) {
        EnbGhostModelSlotAccess *node_work = node_raw;
        node_work->matrix_slot_974.anim_group_1f0 = node->anim_group_98c;
    }

    EnbVu0_CopyMat44(&view->work_mat_120, node->world_mat_980);
    EnbVu0_MulMatrices(&tmp_mat, &view->work_mat_120, EnbDrawViewport_GetWorkMatrixPtr(view));
    EnbVu0_CopyMat44(&view->work_mat_160, &tmp_mat);
    EnbVu0_LoadWorkMatrix(EnbVu0_IdentityMatPtr(&view->work_mat_160));
    EnbVu0_ApplyTransformToMat(&xf_mat, node->world_mat_980);
    EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&xf_mat, 0));
    EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&xf_mat, 1));
    EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&xf_mat, 2));
    EnbVec4_Set(EnbVu0_GetMatRow(&xf_mat, 3), 0.0f, 0.0f, 0.0f, 1.0f);
    EnbVu0_CopyMat3x3Rows(&rot_mat, &view->base_rot_a0);
    EnbVu0_MulMatrices(&out_mat, &xf_mat, &rot_mat);
    EnbVu0_CopyMat44(&view->work_mat_1a0, &out_mat);

    EnbModelMatrixSlot_SubmitVmdSlot(
        (EnbModelMatrixRenderSlot *)(void *)&node->matrix_slot_vtable_974,
        0,
        view);
    EnbProfileScope_Exit(&scope_token, -1);
}

/* 0x0020F0C0 */
void EnbGhostModelNode_StepPose(void *node_raw, const void *parent_mtx_raw) {
    const EnbMat44 *parent_mtx = parent_mtx_raw;
    EnbGhostModelNodeState *node = node_raw;

    if (node->pose_owner_9a4.bone_count_10 > 0) {
        EnbGhostPoseOwner_UpdateWorldPose(&node->pose_owner_9a4, parent_mtx);
    } else {
        EnbGhostModelSubTarget *sub = (EnbGhostModelSubTarget *)(void *)&node->matrix_slot_vtable_974;
        sub->vtable->apply_sub_mat(sub, parent_mtx);
    }
}

/* 0x0020F110 */
const void *EnbGhostModelNode_GetTypeName(void) {
    return kEnbStr_Text_28;
}

/* 0x0020F350 */
void EnbGhostModelNode_SubmitDrawThunk(void *sub_raw, void *view_raw) {
    u8 *base_ptr = (u8 *)sub_raw - 0x04;

    EnbGhostModelNode_SubmitDraw(base_ptr, view_raw);
}

/* 0x0020F360 */
void *EnbGhostModelNode_DestroyThunk(void *sub_raw, s16 delete_flag) {
    u8 *base_ptr = (u8 *)sub_raw - 0x04;

    return EnbGhostModelNode_Destroy(base_ptr, delete_flag);
}
