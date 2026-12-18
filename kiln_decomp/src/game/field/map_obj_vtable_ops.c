#include "field/map_obj_vtable_ops.h"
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

extern s32 EnbMapObjAnimGroup_IsFinished(void *group_raw, s32 part_id);
extern void EnbMapObjAnimGroup_PlayClip(void *group_raw, s32 part_id, f32 blend_ratio, f32 speed_scale);
extern void EnbMapObjAnimGroup_PlayClipWithDelay(void *group_raw, s32 part_id, s32 delay_frames);

static EnbAnimCtrl *enb_map_obj_get_anim_ctrl(u8 *actor_bytes) {
    void *ctrl_raw = actor_bytes + 0x44;
    return ctrl_raw;
}

static void *enb_map_obj_get_anim_group(void *owner_raw) {
    EnbMapObjAnimOwner *owner = owner_raw;
    void *group_slot_raw = owner->actor_bytes + 0x70;
    void *const *group_slot = group_slot_raw;

    return *group_slot;
}

static s32 enb_map_obj_play_default_clip(u8 *actor_bytes, s32 clip_id) {
    void *ctrl_slot_raw = actor_bytes + 0x10;
    u8 *const *ctrl_slot = ctrl_slot_raw;
    u8 *sub_ctrl = *ctrl_slot;
    EnbAnimCtrl *anim_ctrl = enb_map_obj_get_anim_ctrl(actor_bytes);

    if (sub_ctrl != NULL) {
        void *blend_raw = sub_ctrl + 0x4D74;
        const f32 *blend_ptr = blend_raw;
        if (*blend_ptr > 0.0f) {
            return EnbAnimCtrl_PlayClip(anim_ctrl, clip_id, 0.0f);
        }
    }
    return EnbAnimCtrl_PlayClipScaled(anim_ctrl, clip_id, 0.0f);
}

/* 0x001E7A70 */
s32 EnbMapObjScript_IsClipFinished(void *script_raw, s32 clip_id) {
    EnbMapObjScriptHost *script = script_raw;

    return EnbAnimCtrl_IsClipFinished(enb_map_obj_get_anim_ctrl(script->owner->actor_bytes), clip_id);
}

/* 0x001E7A80 */
void EnbMapObjScript_UpdateDoorVis(void *script_raw, void *view_obj, s32 hide_flag) {
    EnbMapObjScriptHost *script = script_raw;
    void *scene_slot_raw = script->owner->actor_bytes + 0x10;
    void *const *scene_slot = scene_slot_raw;
    void *scene_ptr = *scene_slot;

    if (scene_ptr != NULL) {
        EnbGhostScene_UpdateDoorVisibility(scene_ptr, view_obj, hide_flag);
    }
}

/* 0x001E7AC0 */
s32 EnbMapObjScript_PlayClipBlend(void *script_raw, s32 clip_id, f32 blend_ratio, f32 speed_scale) {
    EnbMapObjScriptHost *script = script_raw;

    return EnbAnimCtrl_PlayClipBlend(
        enb_map_obj_get_anim_ctrl(script->owner->actor_bytes), clip_id, blend_ratio, speed_scale);
}

/* 0x001E7AD0 */
s32 EnbMapObjScript_PlayDefaultClip(void *script_raw, s32 clip_id) {
    EnbMapObjScriptHost *script = script_raw;

    return enb_map_obj_play_default_clip(script->owner->actor_bytes, clip_id);
}

/* 0x001E7B40 */
void EnbMapObjCtrl_DispatchMsg(void *ctrl_raw, const u32 *cmd_word_ptr) {
    u32 word = *cmd_word_ptr;
    u16 tag_hi = (u16)((word >> 16) & 0xFFFFU);
    u16 idx = (u16)(word & 0xFFFFU);

    if (tag_hi == 3U && idx < 0xBU) {
        u8 *ptmf_entry = gEnbBss_Buffer_421 + ((size_t)idx * 12U);
        CRT____ptmf_scall(ctrl_raw, cmd_word_ptr, idx, ptmf_entry);
        return;
    }
    EnbSceneObjCtrl_InvokeCmdTable(ctrl_raw, cmd_word_ptr);
}

/* 0x001E7BB0 */
void EnbMapObjOwner_CopyMatrices(void *owner_raw, const EnbMat44 *src_matrices, s32 max_count) {
    EnbMapObjAnimOwner *owner = owner_raw;

    EnbAnimCtrl_CopyMatrices(enb_map_obj_get_anim_ctrl(owner->actor_bytes), src_matrices, max_count);
}

/* 0x001E7BC0 */
s32 EnbMapObjOwner_IsClipFinished(void *owner_raw, s32 clip_id) {
    EnbMapObjAnimOwner *owner = owner_raw;

    return EnbAnimCtrl_IsClipFinished(enb_map_obj_get_anim_ctrl(owner->actor_bytes), clip_id);
}

/* 0x001E7BD0 */
s32 EnbMapObjOwner_PlayDefaultClip(void *owner_raw, s32 clip_id) {
    EnbMapObjAnimOwner *owner = owner_raw;

    return enb_map_obj_play_default_clip(owner->actor_bytes, clip_id);
}

/* 0x001E7C30 */
s32 EnbMapObjOwner_IsAnimGroupFinished(void *owner_raw, s32 part_id) {
    void *anim_group = enb_map_obj_get_anim_group(owner_raw);

    if (anim_group == NULL) {
        return 0;
    }
    return EnbMapObjAnimGroup_IsFinished(anim_group, part_id);
}

/* 0x001E7C60 */
void EnbMapObjOwner_PlayAnimGroupClip(void *owner_raw, s32 part_id, f32 blend_ratio, f32 speed_scale) {
    void *anim_group = enb_map_obj_get_anim_group(owner_raw);

    if (anim_group != NULL) {
        EnbMapObjAnimGroup_PlayClip(anim_group, part_id, blend_ratio, speed_scale);
    }
}

/* 0x001E7C90 */
void EnbMapObjOwner_PlayAnimGroupDelayed(void *owner_raw, s32 part_id, s32 delay_frames) {
    void *anim_group = enb_map_obj_get_anim_group(owner_raw);

    if (anim_group != NULL) {
        EnbMapObjAnimGroup_PlayClipWithDelay(anim_group, part_id, delay_frames);
    }
}

/* 0x001E7CC0 */
void *EnbMapObjOwner_GetAnimData(void *owner_raw) {
    EnbMapObjAnimOwner *owner = owner_raw;

    return owner->actor_bytes + 0x74;
}

/* 0x001E7CD0 */
void EnbMapObjOwner_AttachMatrixParent(void *owner_raw, void *parent_raw) {
    EnbMapObjAnimOwner *owner = owner_raw;
    void *node_raw = owner->actor_bytes + 0x90;
    EnbGhostMatrixNode *node = node_raw;
    EnbGhostMatrixNode *parent = parent_raw;

    EnbGhostMatrixNode_AttachParent(node, parent);
}

/* 0x001E7CE0 */
void *EnbMapObjOwner_FindAttachedTarget(void *owner_raw, s32 bit_index) {
    EnbMapObjAnimOwner *owner = owner_raw;

    return EnbAnimCtrl_FindAttachedTarget(enb_map_obj_get_anim_ctrl(owner->actor_bytes), bit_index);
}

/* 0x001E7CF0 */
void *EnbMapObjOwner_GetPartMatrix(void *owner_raw, u32 part_index) {
    EnbMapObjAnimOwner *owner = owner_raw;
    u8 *actor_bytes = owner->actor_bytes;
    void *count_raw = actor_bytes + 0x34;
    const u32 *count_ptr = count_raw;
    void *arr_slot_raw = actor_bytes + 0x38;
    u8 *const *arr_slot = arr_slot_raw;

    if (part_index >= *count_ptr) {
        return NULL;
    }
    return *arr_slot + (part_index << 6);
}

/* 0x001E7D20 */
void *EnbMapObjOwner_GetWorldMatrix(void *owner_raw) {
    EnbMapObjAnimOwner *owner = owner_raw;

    return owner->actor_bytes + 0xD0;
}

/* 0x001E7D30 */
void EnbMapObjSceneObj_UpdateFilter(void *obj_raw, f32 dt) {
    EnbSceneObj_UpdateFilterSub(obj_raw, dt);
}

/* 0x001E7D40 */
void EnbMapObjCtrl_AttachEntranceScript(void *ctrl_raw) {
    EnbMapObjCtrlNode *ctrl = ctrl_raw;
    void *adapter_raw;
    s32 obj_id;
    void *store_raw = gEnbDraw_DebugListStorage;
    u8 *entrance_ptr;
    char path_buf[0x110];

    adapter_raw = EnbMemoryArena_OpNewArray(0xC, kEnbStr_MapObjScrCmdList);
    if (adapter_raw != NULL) {
        EnbAudioChannelAdapter *adapter = adapter_raw;
        const void **adapter_vt = adapter_raw;
        void *owner_slot_raw = (u8 *)adapter_raw + 0x08;
        void **owner_slot = owner_slot_raw;

        EnbAudioChannelAdapter_Init(adapter, (u32)(uptr)ctrl);
        *adapter_vt = gEnbData_Table_389;
        *owner_slot = ctrl;
    }
    ctrl->audio_adapter_e8 = adapter_raw;

    obj_id = ctrl->actor_04->vtable->get_obj_id(ctrl->actor_04);
    entrance_ptr = EnbStayData_FindEntrance(store_raw, obj_id);
    if (entrance_ptr != NULL) {
        void *tag_name_raw = path_buf;
        EnbPathStatic_Format(path_buf, 7, kEnbStr_s_scb, (const char *)(entrance_ptr + 8));
        EnbSceneObj_LoadFilterTag(ctrl, tag_name_raw, ctrl->audio_adapter_e8);
    }
}

/* 0x001E7E00 */
void *EnbMapObjSceneObj_Construct(void *obj_raw, void *actor_raw) {
    EnbMapObjSceneObj *obj = obj_raw;

    EnbBaseSceneObject_Init(obj);
    obj->vtable = (const void *)kEnbGhostSceneObjBase_Vtable;
    obj->actor_04 = actor_raw;
    EnbGhostFilterObj_Construct(obj->filter_obj_08);
    EnbSceneLinkCursor_Init(obj->link_cursor_d8);
    obj->vtable = (const void *)gEnbData_Table_390;
    return obj;
}

/* 0x001E7E60 */
void EnbMapObjSceneObj_DrawDebugText(void *obj_raw, s32 col_x, s32 row_y) {
    EnbMapObjSceneObj *obj = obj_raw;
    u8 writer_buf[0x40];
    const char *obj_name;

    EnbDebugTextWriter_Construct(writer_buf);
    obj_name = obj->vtable->get_debug_name(obj);
    EnbDebugTextWriter_DrawFormatted(writer_buf, kEnbStr_s_3, (f32)col_x, (f32)row_y, obj_name);
    EnbDebugTextWriter_DrawFormatted(
        writer_buf,
        kEnbStr_f_f_f_3,
        (f32)col_x,
        (f32)(row_y + 0x14),
        (f64)obj->debug_pos_100.x,
        (f64)obj->debug_pos_100.y,
        (f64)obj->debug_pos_100.z);
    EnbDebugTextWriter_Destroy(writer_buf, -1);
}

/* 0x001E7FB0 */
void EnbMapObjCtrl_UpdateWorldPose(void *ctrl_raw) {
    EnbMapObjCtrlHost *ctrl = ctrl_raw;

    if (ctrl->pose_child_6c != NULL) {
        EnbGhostPoseOwner_UpdateWorldPose(ctrl->pose_owner_54, &ctrl->mat_d0);
        return;
    }
    ctrl->node_vt_2c->update_world(&ctrl->node_vt_2c, &ctrl->mat_d0);
}
