#include "field/map_obj_script_ops.h"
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

extern void EnbMapObjActor_ApplyTransform(void *actor_raw, const EnbMat44 *mat);
extern void EnbMapObj_GetEntranceTransform(EnbMat44 *out_mat, void *world_sub);
extern void EnbMapObjAnimGroup_SetPartVisible(void *group_raw, s32 part_id, s32 visible_flag);

static s32 enb_script_read_s32(EnbMapObjScriptStream *stream) {
    void *cur_raw = stream->cursor;
    const s32 *word_ptr = cur_raw;
    s32 val = *word_ptr;

    stream->cursor += 4;
    return val;
}

static u16 enb_script_read_u16_step4(EnbMapObjScriptStream *stream) {
    void *cur_raw = stream->cursor;
    const u16 *half_ptr = cur_raw;
    u16 val = *half_ptr;

    stream->cursor += 4;
    return val;
}

static void enb_script_mul_mat_vec4(EnbVec4f *out_v, const EnbMat44 *mat, const EnbVec4f *in_v) {
    out_v->x = mat->m[0][0] * in_v->x + mat->m[1][0] * in_v->y + mat->m[2][0] * in_v->z + mat->m[3][0] * in_v->w;
    out_v->y = mat->m[0][1] * in_v->x + mat->m[1][1] * in_v->y + mat->m[2][1] * in_v->z + mat->m[3][1] * in_v->w;
    out_v->z = mat->m[0][2] * in_v->x + mat->m[1][2] * in_v->y + mat->m[2][2] * in_v->z + mat->m[3][2] * in_v->w;
    out_v->w = mat->m[0][3] * in_v->x + mat->m[1][3] * in_v->y + mat->m[2][3] * in_v->z + mat->m[3][3] * in_v->w;
}

static void enb_script_mul_mat44(EnbMat44 *out_m, const EnbMat44 *lhs, const EnbMat44 *rhs) {
    u32 col;
    u32 row;

    for (col = 0U; col < 4U; col++) {
        for (row = 0U; row < 4U; row++) {
            out_m->m[col][row] = lhs->m[0][row] * rhs->m[col][0]
                               + lhs->m[1][row] * rhs->m[col][1]
                               + lhs->m[2][row] * rhs->m[col][2]
                               + lhs->m[3][row] * rhs->m[col][3];
        }
    }
}

static void enb_script_lerp_mat_pos(EnbMat44 *mat, const EnbVec4f *target) {
    mat->m[3][0] += (target->x - mat->m[3][0]) * 0.1f;
    mat->m[3][1] += (target->y - mat->m[3][1]) * 0.1f;
    mat->m[3][2] += (target->z - mat->m[3][2]) * 0.1f;
}

static void *enb_script_world_sub(void) {
    u8 *world_bytes = gEnbWorld_ActiveInstance;
    return world_bytes + 0x10;
}

static void *enb_script_doc_core(void) {
    u8 *world_bytes = gEnbWorld_ActiveInstance;
    void *ptr_slot_raw = world_bytes + 0x22F0;
    void *const *ptr_slot = ptr_slot_raw;
    u8 *doc_bytes = *ptr_slot;

    return doc_bytes + 4;
}

/* 0x001E6E00 */
void *EnbMapObjAudioAdapter_Destroy(void *self_raw, s16 delete_flag) {
    const void **vt_ptr = self_raw;

    if (vt_ptr != NULL) {
        *vt_ptr = gEnbData_Table_389;
        *vt_ptr = kEnbAudioChannelAdapter_Vtable;
        *vt_ptr = gEnbData_Table_293;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(self_raw);
        }
    }
    return self_raw;
}

/* 0x001E6E70 */
s32 EnbMapObjScript_ReleaseSfxCmd(void *script_raw) {
    EnbMapObjScriptCtx *script = script_raw;

    EnbSfxEmitter_DetachAndRelease(script->owner->actor->sfx_slot_14);
    return 1;
}

/* 0x001E6EA0 */
s32 EnbMapObjScript_TriggerWorldEffect(void *script_raw) {
    EnbMapObjScriptCtx *script = script_raw;
    EnbMapObjActorCore *actor = script->owner->actor;
    EnbMapObjCtrlData *ctrl = actor->ctrl_18;
    EnbMapObjEffectPkt pkt;

    pkt.effect_id = actor->vtable->get_effect_id(actor);
    pkt.range_val = 2.0f * ctrl->scale_val;
    pkt.height_val = ctrl->height_val;
    EnbGhostActor_OnSpawnOrUpdateFlag(enb_script_world_sub(), 0x522, (s32)(uptr)&pkt);
    return 1;
}

/* 0x001E6F20 */
s32 EnbMapObjScript_SetPartVisible(void *script_raw, void *stream_raw) {
    EnbMapObjScriptCtx *script = script_raw;
    EnbMapObjScriptStream *stream = stream_raw;
    s32 part_id = enb_script_read_s32(stream);
    s32 visible_word = enb_script_read_s32(stream);
    s32 visible_flag = (visible_word != 0) ? 1 : 0;

    EnbMapObjAnimGroup_SetPartVisible(script->owner->actor->anim_group_70, part_id, visible_flag);
    return 1;
}

/* 0x001E6F70 */
s32 EnbMapObjScript_SaveFlagCmd(void *script_raw, void *stream_raw) {
    EnbMapObjScriptCtx *script = script_raw;
    EnbMapObjScriptStream *stream = stream_raw;
    s32 flag_val = enb_script_read_s32(stream);
    EnbMapObjActorCore *actor = script->owner->actor;
    s32 actor_id = actor->vtable->get_obj_id(actor);
    u32 packed_key = EnbMath_PackU16Pair((u32)actor_id, 2U);

    EnbDocCore_SetKeyValueFlag(enb_script_doc_core(), packed_key, flag_val);
    return 1;
}

/* 0x001E6FF0 */
s32 EnbMapObjScript_TriggerAnimCmd(void *script_raw, void *stream_raw) {
    EnbMapObjScriptCtx *script = script_raw;
    EnbMapObjScriptStream *stream = stream_raw;
    u16 key_hi = enb_script_read_u16_step4(stream);
    s32 raw_val = EnbDocCore_GetKeyValueFlagAlt(enb_script_doc_core(), ((u32)key_hi) << 16, 0);
    s32 mod_val = (raw_val + 8) % 30;
    f32 blend_ratio;
    s32 play_flag;
    void *cur_raw;
    const s32 *flag_ptr;

    if (mod_val < 16) {
        blend_ratio = (f32)mod_val * (1.0f / 15.0f);
    } else {
        blend_ratio = 0.5f;
    }

    cur_raw = stream->cursor;
    flag_ptr = cur_raw;
    play_flag = *flag_ptr;
    if (blend_ratio <= 1.0f) {
        stream->cursor += 4;
    } else {
        blend_ratio = 1.0f;
    }
    if (blend_ratio < 0.0f) {
        blend_ratio = 0.0f;
    }

    script->vtable->play_part_anim(script, 1, blend_ratio, (play_flag != 0) ? 1.0f : 0.0f);
    return 1;
}

/* 0x001E7130 */
s32 EnbMapObjScript_NotifyVmInit(void *script_raw) {
    EnbMapObjScriptCtx *script = script_raw;

    EnbGhostActor_OnSpawnOrUpdateFlag(&gEnbScene_TaskVm, 0x505, (s32)(uptr)script->owner->actor);
    return 1;
}

/* 0x001E7160 */
s32 EnbMapObjScript_ApplyCtrlPoseCmd(void *script_raw, void *stream_raw) {
    EnbMapObjScriptCtx *script = script_raw;
    EnbMapObjScriptStream *stream = stream_raw;
    EnbMapObjCtrlData *ctrl;
    EnbVec4f pos4;
    EnbMat44 work_mat;
    EnbMat44 final_mat;

    stream->cursor += 4;
    ctrl = script->owner->actor->ctrl_18;
    EnbVec4_CopyFromVec3(&pos4, &ctrl->pos_40);
    EnbGhostMat44_SetIdentity(&work_mat);
    EnbGhostMat44_RotateX(&work_mat, EnbGhostManip_ReadFloatPtr(&ctrl->rot_x));
    EnbGhostMat44_RotateZ(&work_mat, EnbGhostManip_ReadFloatPtr(&ctrl->rot_z));
    EnbGhostMat44_RotateY(&work_mat, EnbGhostManip_ReadFloatPtr(&ctrl->rot_y));
    EnbMat44_SetTranslation(&work_mat, (const void *)&pos4);
    EnbVu0_CopyMat44(&final_mat, &work_mat);
    EnbMapObjActor_ApplyTransform(script->owner->actor, &final_mat);
    return 1;
}

/* 0x001E7220 */
s32 EnbMapObjScript_StepFocusLerp(void *script_raw, void *stream_raw) {
    EnbMapObjScriptCtx *script = script_raw;
    EnbMapObjScriptStream *stream = stream_raw;
    EnbMapObjActorCore *actor = script->owner->actor;
    EnbVec4f local_pt;
    EnbVec4f world_pt;
    EnbMat44 ent_mat;
    EnbMat44 cur_mat;

    if (stream->step_stage == 0) {
        stream->cursor += 4;
        stream->step_stage++;
        stream->progress = 0.0f;
    }

    local_pt.x = 0.0f;
    local_pt.y = 1.0f;
    local_pt.z = 0.0f;
    local_pt.w = 1.0f;
    EnbMapObj_GetEntranceTransform(&ent_mat, enb_script_world_sub());
    enb_script_mul_mat_vec4(&world_pt, &ent_mat, &local_pt);

    sceVu0CopyMatrix(&cur_mat, &actor->mat_d0);
    enb_script_lerp_mat_pos(&cur_mat, &world_pt);
    EnbMapObjActor_ApplyTransform(actor, &cur_mat);

    if (stream->progress > 1.0f) {
        return 1;
    }
    return 0;
}

/* 0x001E73C0 */
s32 EnbMapObjScript_StepDockLerp(void *script_raw, void *stream_raw, f32 step_t) {
    EnbMapObjScriptCtx *script = script_raw;
    EnbMapObjScriptStream *stream = stream_raw;
    EnbMapObjActorCore *actor = script->owner->actor;
    s32 obj_id = actor->vtable->get_obj_id(actor);
    u8 lookup_key = 0U;
    const EnbPaletteSlotEntry *slot_entry;
    const void *slot_raw;
    const f32 *slot_floats;
    const void *loader_raw = gEnbScene_ActiveDataLoader;
    EnbVec4f local_vec;
    EnbVec4f target_pos;
    EnbMat44 ent_mat;
    EnbMat44 work_mat;

    if (obj_id >= 100 && obj_id < 200) {
        s32 rel = obj_id - 100;
        lookup_key = ((u32)rel < 100U) ? (u8)rel : 0U;
    } else if (obj_id >= 300 && obj_id < 400) {
        s32 rel = obj_id - 300;
        lookup_key = ((u32)rel < 100U) ? (u8)rel : 0U;
    } else if (obj_id >= 0x3E80 && obj_id < 0x3EA8) {
        lookup_key = 0x54U;
    } else if (obj_id >= 400 && obj_id < 500) {
        lookup_key = 0x4EU;
    }

    slot_entry = EnbPaletteLookupBank_GetByByteKey(loader_raw, &lookup_key);
    slot_raw = slot_entry;
    slot_floats = slot_raw;
    local_vec.x = 0.0f;
    local_vec.y = slot_floats[3];
    local_vec.z = slot_floats[1];
    local_vec.w = 1.0f;

    EnbMapObj_GetEntranceTransform(&ent_mat, enb_script_world_sub());
    enb_script_mul_mat_vec4(&target_pos, &ent_mat, &local_vec);

    sceVu0CopyMatrix(&work_mat, &actor->mat_d0);
    enb_script_lerp_mat_pos(&work_mat, &target_pos);

    if (stream->step_stage == 0) {
        stream->cursor += 4;
        stream->step_stage++;
        stream->progress = 0.0f;
    }
    if (stream->step_stage == 1) {
        if (stream->progress > 1.0f) {
            stream->step_stage++;
            stream->progress = 0.0f;
        }
    } else if (stream->step_stage == 2) {
        EnbMat44 ent_mat2;
        EnbMat44 inv_mat;
        EnbMat44 tmp_mat;
        EnbMat44 rot_mat;
        EnbMat44 mul_mat;
        EnbMat44 ent_mat3;
        const void *zero_mat_raw = kEnbStr_EmptySceneName;
        f32 rot_y_rad = 180.0f * step_t * kEnbMath_DegToRadF32;

        EnbMapObj_GetEntranceTransform(&ent_mat2, enb_script_world_sub());
        sceVu0InversMatrix(&inv_mat, &ent_mat2);
        sceVu0CopyMatrix(&tmp_mat, &inv_mat);
        enb_script_mul_mat44(&mul_mat, &work_mat, &tmp_mat);
        sceVu0CopyMatrix(&tmp_mat, &mul_mat);
        sceVu0RotMatrixY(&rot_mat, zero_mat_raw, rot_y_rad);
        enb_script_mul_mat44(&mul_mat, &rot_mat, &tmp_mat);
        sceVu0CopyMatrix(&work_mat, &mul_mat);
        EnbMapObj_GetEntranceTransform(&ent_mat3, enb_script_world_sub());
        enb_script_mul_mat44(&mul_mat, &work_mat, &ent_mat3);
        sceVu0CopyMatrix(&work_mat, &mul_mat);
        work_mat.m[3][0] = target_pos.x;
        work_mat.m[3][1] = target_pos.y;
        work_mat.m[3][2] = target_pos.z;
        work_mat.m[3][3] = 1.0f;
    }

    EnbMapObjActor_ApplyTransform(actor, &work_mat);
    return 0;
}

/* 0x001E78C0 */
s32 EnbMapObjScript_CheckCmdDone(void *script_raw, void *stream_raw) {
    EnbMapObjScriptCtx *script = script_raw;
    EnbMapObjScriptStream *stream = stream_raw;
    void *vm_raw = &gEnbScene_TaskVm;
    EnbMapObjTaskVmHost *vm_host = vm_raw;
    void *flag_raw = kEnbRoData_Table_665;
    u8 *flag_bytes = flag_raw;
    s32 done_res;

    stream->cursor += 4;
    done_res = vm_host->vtable->query_actor_done(vm_raw, 0, 0x05000000, script->owner->actor, 0);
    if (done_res != 0) {
        return 1;
    }
    if (flag_bytes[0] != 0U) {
        const void *msg_raw = kEnbRoData_Table_2275;
        const char *msg_str = msg_raw;
        s32 prompt_res = EnbDebug_AssertPrompt(kEnbStr_EN3_MapObject_cpp, 0x744, msg_str);
        flag_bytes[0] = ((prompt_res & 0xFF) == 1) ? 1U : 0U;
    }
    return 2;
}

/* 0x001E7960 */
s32 EnbMapObjScript_AddActorOffset(void *script_raw, void *stream_raw) {
    EnbMapObjScriptCtx *script = script_raw;
    EnbMapObjScriptStream *stream = stream_raw;
    void *cur_raw = stream->cursor;
    const s32 *args = cur_raw;
    EnbVec4f local_off;
    EnbVec4f world_off;
    u8 *world_bytes = gEnbWorld_ActiveInstance;
    void *pos_raw = world_bytes + 0x1680;
    f32 *world_pos = pos_raw;

    stream->cursor += 0x10;
    local_off.x = (f32)args[1] * 0.01f;
    local_off.y = (f32)args[2] * 0.01f;
    local_off.z = (f32)args[3] * 0.01f;
    local_off.w = 1.0f;

    enb_script_mul_mat_vec4(&world_off, &script->owner->actor->mat_d0, &local_off);
    world_pos[0] += world_off.x;
    world_pos[1] += world_off.y;
    world_pos[2] += world_off.z;
    return 1;
}
