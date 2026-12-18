#include <math.h>
#include <stdio.h>
#include <string.h>
#include "sdk/ee_sdk.h"
#include "field/scene_obj_vm_cmds.h"

static inline f32 enb_u32_to_f32_bits(u32 bits) {
    union {
        u32 u;
        f32 f;
    } cvt;
    cvt.u = bits;
    return cvt.f;
}

static inline s32 enb_vm_read_s32(EnbSceneObjVmStream *stream) {
    s32 val;
    memcpy(&val, stream->cursor, sizeof(val));
    stream->cursor += 4;
    return val;
}

static inline u8 enb_vm_read_u8_word(EnbSceneObjVmStream *stream) {
    u8 val = stream->cursor[0];
    stream->cursor += 4;
    return val;
}

static inline s32 enb_vm_find_id_index(s32 raw_id) {
    s32 target = raw_id - 0x4E84;
    s32 i;
    for (i = 0; i < 27; i++) {
        if (target == (s32)kEnbRoData_Table_382[i]) {
            return i;
        }
    }
    return -1;
}

f32 EnbSceneObj_EvalTargetPower(const EnbSceneObjPowerParams *params, const EnbSceneObjTargetBox *target) {
    f32 dx;
    f32 dz;
    f32 dist;
    f32 min_v;
    f32 max_v;
    f32 norm;
    f32 pow_rate;
    EnbDebugTextWriterStorage writer;

    if ((params->center.y - params->half_height) > target->pos.y) {
        return 0.0f;
    }
    if ((params->center.y + params->half_height) < (target->pos.y - target->min_y_margin)) {
        return 0.0f;
    }

    dx = params->center.x - target->pos.x;
    dz = params->center.z - target->pos.z;
    dist = sqrtf(dx * dx + dz * dz);
    if ((params->radius + target->radius) < dist) {
        return 0.0f;
    }

    min_v = enb_u32_to_f32_bits(kEnbRoData_Table_385[0]);
    max_v = enb_u32_to_f32_bits(kEnbRoData_Table_386[0]);
    norm = ((dist - target->radius) - params->half_height) / (params->radius - params->half_height);
    pow_rate = 1.0f - *EnbMath_ClampF32Ptr(&min_v, &norm, &max_v);

    EnbDebugTextWriter_Construct(&writer);
    EnbDebugTextWriter_DrawFormatted(&writer, kEnbStr_Dist_1_3f, 320.0f, 200.0f, (f64)dist);
    EnbDebugTextWriter_DrawFormatted(&writer, kEnbStr_PowRate_1_3f, 320.0f, 220.0f, (f64)pow_rate);
    EnbDebugTextWriter_Destroy(&writer, -1);
    return params->base_power * pow_rate;
}

s32 EnbSceneObjCmd_CheckEntityActive(void *disp_raw, void *stream_raw) {
    EnbSceneObjDispatcher *disp = disp_raw;
    EnbSceneObjVmStream *stream = stream_raw;
    s32 jump_off = enb_vm_read_s32(stream);
    void *entity = disp->scene_obj->vtable->get_entity(disp->scene_obj);
    if (entity != NULL && EnbFieldEntity_IsActiveReady(entity) != 0) {
        stream->cursor = stream->base_ptr + jump_off;
    }
    return 1;
}

s32 EnbSceneObjCmd_CheckProgressFlag(void *disp_raw, void *stream_raw) {
    EnbSceneObjVmStream *stream = stream_raw;
    EnbWorldCore *world = gEnbWorld_ActiveInstance;
    s32 bit_idx = enb_vm_read_s32(stream);
    s32 jump_off;
    s32 flags;
    (void)disp_raw;

    (void)enb_vm_read_s32(stream);
    jump_off = enb_vm_read_s32(stream);
    flags = EnbDocCore_GetKeyValueFlagAlt(&world->doc_ptr->core, 0x70000001U, 0);
    if ((flags & (1 << bit_idx)) != 0) {
        stream->cursor = stream->base_ptr + jump_off;
    }
    return 1;
}

s32 EnbSceneObjCmd_SetProgressFlag(void *disp_raw, void *stream_raw) {
    EnbSceneObjVmStream *stream = stream_raw;
    EnbWorldCore *world = gEnbWorld_ActiveInstance;
    s32 bit_idx = enb_vm_read_s32(stream);
    s32 enable = enb_vm_read_s32(stream);
    s32 flags = EnbDocCore_GetKeyValueFlagAlt(&world->doc_ptr->core, 0x70000001U, 0);
    (void)disp_raw;

    if (enable != 0) {
        flags |= (1 << bit_idx);
    } else {
        flags &= ~(1 << bit_idx);
    }
    EnbDocCore_SetKeyValueFlag(&world->doc_ptr->core, EnbMath_PackU16Pair(0x7000U, 1U), flags);
    return 1;
}

s32 EnbSceneObjCmd_SpawnWorldEcho(void *disp_raw, void *stream_raw) {
    EnbSceneObjDispatcher *disp = disp_raw;
    EnbSceneObjVmStream *stream = stream_raw;
    EnbWorldCore *world = gEnbWorld_ActiveInstance;
    void *guard_raw = kEnbRoData_Table_384;
    u8 *warn_once = guard_raw;
    EnbVec4f sum_pos;
    s32 ids[3];
    s32 hit_count = 0;
    s32 i;

    sum_pos.x = enb_u32_to_f32_bits(kEnbRoData_Table_1874[0]);
    sum_pos.y = enb_u32_to_f32_bits(kEnbRoData_Table_1875[0]);
    sum_pos.z = enb_u32_to_f32_bits(kEnbRoData_Table_1876[0]);
    sum_pos.w = 1.0f;

    ids[0] = disp->scene_obj->owner->vtable->get_id(disp->scene_obj->owner);
    ids[1] = enb_vm_read_s32(stream);
    ids[2] = enb_vm_read_s32(stream);

    for (i = 0; i < 3; i++) {
        EnbSceneObjEntity *ent = EnbWorld_FindEntityById(world, ids[i]);
        s32 eid;
        if (ent == NULL) {
            continue;
        }
        eid = ent->vtable->get_id(ent);
        if (eid >= 0xC8 && eid < 0x12C) {
            EnbSceneObjModel *mdl = ent->vtable->get_model(ent);
            const EnbSceneNodePos *node = mdl->vtable->find_node(mdl, 5);
            if (node != NULL) {
                sum_pos.x += node->pos.x;
                sum_pos.y += node->pos.y;
                sum_pos.z += node->pos.z;
            } else {
                if (*warn_once != 0U) {
                    const void *fmt_raw = kEnbRoData_Table_1950;
                    const char *fmt_str = fmt_raw;
                    s32 keep = EnbDebug_AssertPrompt(kEnbStr_EN3_SceneObject_cpp, 0x9AC, fmt_str, ent->vtable->get_name(ent));
                    *warn_once = ((u8)keep & 1U);
                }
                sum_pos.x += ent->fallback_pos.x;
                sum_pos.y += ent->fallback_pos.y - 1.6f;
                sum_pos.z += ent->fallback_pos.z;
            }
            hit_count += 1;
        }
    }

    if (hit_count > 0) {
        f32 inv = 1.0f / (f32)hit_count;
        sum_pos.x *= inv;
        sum_pos.y *= inv;
        sum_pos.z *= inv;
        EnbWorldVoiceSub_PushEchoPos(&world->voice_sub, &sum_pos);
    }
    return 1;
}

s32 EnbSceneObjCmd_Slot16Noop(void *disp_raw, void *stream_raw) {
    (void)disp_raw;
    (void)stream_raw;
    return 0;
}

s32 EnbSceneObjCmd_CheckPlayerHasItem(void *disp_raw, void *stream_raw) {
    EnbSceneObjVmStream *stream = stream_raw;
    const void *bag_raw = gEnbGp_State_59;
    s32 item_id = enb_vm_read_s32(stream);
    s32 jump_off = enb_vm_read_s32(stream);
    u8 key = ((u32)item_id < 0x64U) ? (u8)item_id : 0U;
    (void)disp_raw;

    if (EnbDocItemBag_Contains(bag_raw, &key) != 0) {
        stream->cursor = stream->base_ptr + jump_off;
    }
    return 1;
}

s32 EnbSceneObjCmd_SetDualProgressFlag(void *disp_raw, void *stream_raw) {
    EnbSceneObjVmStream *stream = stream_raw;
    EnbWorldCore *world = gEnbWorld_ActiveInstance;
    s32 raw_id = enb_vm_read_s32(stream);
    s32 val_a = enb_vm_read_s32(stream);
    s32 val_b = enb_vm_read_s32(stream);
    (void)disp_raw;

    EnbDocCore_SetKeyValueFlag(&world->doc_ptr->core, EnbMath_PackU16Pair((u32)raw_id, 2U), val_a);
    EnbDocCore_SetKeyValueFlag(&world->doc_ptr->core, EnbMath_PackU16Pair((u32)raw_id, 3U), val_b);
    return 1;
}

s32 EnbSceneObjCmd_DispatchOpPair(void *disp_raw, s32 raw_id, s32 slot_val, s32 add_mode) {
    EnbWorldCore *world = gEnbWorld_ActiveInstance;
    void *guard_raw = kEnbRoData_Table_383;
    u8 *warn_once = guard_raw;
    s32 idx = enb_vm_find_id_index(raw_id);
    (void)disp_raw;

    if (idx < 0) {
        return 0;
    }
    if (add_mode == 1) {
        u32 key = 0x74000000U | ((u32)idx & 0xFFFFU);
        slot_val += EnbDocCore_GetKeyValueFlagAlt(&world->doc_ptr->core, key, 0);
    }
    if (slot_val >= 0 && slot_val < 4) {
        EnbDocCore_SetKeyValueFlag(&world->doc_ptr->core, EnbMath_PackU16Pair(0x7400U, (u32)idx), slot_val);
    } else if (*warn_once != 0U) {
        const void *fmt_raw = kEnbRoData_Table_1951;
        const char *fmt_str = fmt_raw;
        s32 keep = EnbDebug_AssertPrompt(kEnbStr_EN3_SceneObject_cpp, 0x95D, fmt_str, idx, slot_val);
        *warn_once = ((u8)keep & 1U);
    }
    return 1;
}

s32 EnbSceneObjCmd_ExecOpPairStream(void *disp_raw, void *stream_raw) {
    EnbSceneObjVmStream *stream = stream_raw;
    s32 raw_id = enb_vm_read_s32(stream);
    s32 slot_val = enb_vm_read_s32(stream);
    s32 add_mode = enb_vm_read_s32(stream);
    EnbSceneObjCmd_DispatchOpPair(disp_raw, raw_id, slot_val, add_mode);
    return 1;
}

s32 EnbSceneObjCmd_EvalFlagCompare(void *disp_raw, void *stream_raw) {
    EnbSceneObjDispatcher *disp = disp_raw;
    EnbSceneObjVmStream *stream = stream_raw;
    EnbWorldCore *world = gEnbWorld_ActiveInstance;
    s32 jump_off = enb_vm_read_s32(stream);
    s32 base_id = disp->scene_obj->owner->vtable->get_id(disp->scene_obj->owner);
    u32 key = (((u32)(base_id - 0x5140)) & 0xFFFFU) << 16;

    if (EnbDocCore_GetKeyValueFlagAlt(&world->doc_ptr->core, key, 0) == 0x14) {
        stream->cursor = stream->base_ptr + jump_off;
    }
    return 1;
}

s32 EnbSceneObjCmd_ClearStreamArgs(void *disp_raw, void *stream_raw) {
    EnbSceneObjDispatcher *disp = disp_raw;
    EnbSceneObjVmStream *stream = stream_raw;
    s32 cond_arg = enb_vm_read_s32(stream);
    if (disp->scene_obj->vtable->check_cond(disp->scene_obj, cond_arg) != 0) {
        stream->cursor -= 4;
        return 0;
    }
    return 1;
}

s32 EnbSceneObjCmd_Slot12Noop(void *disp_raw, void *stream_raw) {
    (void)disp_raw;
    (void)stream_raw;
    return 0;
}

s32 EnbSceneObjCmd_CopyNodeFlagPair(void *disp_raw, void *stream_raw) {
    EnbSceneObjDispatcher *disp = disp_raw;
    EnbSceneObjVmStream *stream = stream_raw;
    s32 slot = enb_vm_read_s32(stream);
    s32 a_int = enb_vm_read_s32(stream);
    s32 b_int = enb_vm_read_s32(stream);
    f32 a_val = (f32)a_int / 100.0f;
    f32 b_val = (f32)(s32)((f32)b_int / 100.0f);
    disp->scene_obj->vtable->set_pair_f32(disp->scene_obj, slot, a_val, b_val);
    return 1;
}

void EnbSceneObjCmd_Slot11Noop(void *disp_raw) {
    (void)disp_raw;
}

s32 EnbSceneObjCmd_RunFlagTableEntry(void *disp_raw, void *stream_raw) {
    EnbSceneObjDispatcher *disp = disp_raw;
    EnbWorldCore *world = gEnbWorld_ActiveInstance;
    s32 raw_id = disp->scene_obj->owner->vtable->get_id(disp->scene_obj->owner);
    s32 idx = enb_vm_find_id_index(raw_id);
    (void)stream_raw;

    if (idx >= 0) {
        u32 key = 0x74000000U | ((u32)idx & 0xFFFFU);
        s32 cur = EnbDocCore_GetKeyValueFlagAlt(&world->doc_ptr->core, key, 0);
        s32 next_seq;
        EnbDocCore_SetKeyValueFlag(&world->doc_ptr->core, EnbMath_PackU16Pair(0x7400U, (u32)idx), cur + 1);
        next_seq = EnbDocCore_GetKeyValueFlagAlt(&world->doc_ptr->core, 0x75000000U, 0) + 1;
        EnbDocCore_SetKeyValueFlag(&world->doc_ptr->core, EnbMath_PackU16Pair(0x7500U, (u32)next_seq), idx);
        EnbDocCore_SetKeyValueFlag(&world->doc_ptr->core, EnbMath_PackU16Pair(0x7500U, 0U), next_seq);
    }
    return 1;
}

s32 EnbSceneObjCmd_CondOpPairOnFlag(void *disp_raw, void *stream_raw) {
    EnbSceneObjVmStream *stream = stream_raw;
    EnbWorldCore *world = gEnbWorld_ActiveInstance;
    s32 target_id = enb_vm_read_s32(stream);
    s32 count = enb_vm_read_s32(stream);
    s32 matched = 0;
    s32 i;

    for (i = 0; i < count; i++) {
        u16 sub_id;
        memcpy(&sub_id, stream->cursor + (i * 4), sizeof(sub_id));
        if (EnbDocCore_GetKeyValueFlagAlt(&world->doc_ptr->core, (u32)sub_id << 16, 0) != 0x14) {
            break;
        }
        matched += 1;
    }
    if (matched == count) {
        EnbSceneObjCmd_DispatchOpPair(disp_raw, target_id, 2, 1);
    }
    stream->cursor += count * 4;
    return 1;
}

s32 EnbSceneObjCmd_CheckAllKeyItems(void *disp_raw, void *stream_raw) {
    EnbSceneObjVmStream *stream = stream_raw;
    EnbWorldCore *world = gEnbWorld_ActiveInstance;
    s32 jump_off = enb_vm_read_s32(stream);
    (void)disp_raw;

    if (EnbDocCore_CheckAllKeyItemsFlag20(&world->doc_ptr->core) != 0) {
        stream->cursor = stream->base_ptr + jump_off;
    }
    return 1;
}

s32 EnbSceneObjCmd_CheckAllMemosRead(void *disp_raw, void *stream_raw) {
    EnbSceneObjVmStream *stream = stream_raw;
    EnbWorldCore *world = gEnbWorld_ActiveInstance;
    s32 jump_off = enb_vm_read_s32(stream);
    (void)disp_raw;

    if (EnbDocCore_CheckAllMemosRead(&world->doc_ptr->core) != 0) {
        stream->cursor = stream->base_ptr + jump_off;
    }
    return 1;
}

s32 EnbSceneObjCmd_TestProgressRange(void *disp_raw) {
    EnbSceneObjDispatcher *disp = disp_raw;
    EnbWorldCore *world = gEnbWorld_ActiveInstance;
    s32 id = disp->scene_obj->owner->vtable->get_id(disp->scene_obj->owner);
    u32 key = (((u32)id & 0xFFFFU) << 16) | 1U;
    u32 threshold = (u32)EnbDocCore_GetKeyValueFlagAlt(&world->doc_ptr->core, key, 0);
    u32 play_ticks = (u32)world->doc_ptr->play_time;
    return threshold < play_ticks;
}

s32 EnbSceneObjCmd_WriteMaskedProgressFlag(void *disp_raw, void *stream_raw) {
    EnbSceneObjDispatcher *disp = disp_raw;
    EnbSceneObjVmStream *stream = stream_raw;
    EnbWorldCore *world = gEnbWorld_ActiveInstance;
    s32 obj_id = enb_vm_read_s32(stream);
    s32 delta = enb_vm_read_s32(stream);
    u32 play_ticks;

    if (obj_id < 0) {
        obj_id = disp->scene_obj->owner->vtable->get_id(disp->scene_obj->owner);
    }
    play_ticks = (u32)world->doc_ptr->play_time;
    EnbDocCore_SetKeyValueFlag(&world->doc_ptr->core, EnbMath_PackU16Pair((u32)obj_id, 1U), (s32)(play_ticks + (u32)delta));
    return 1;
}

s32 EnbSceneObjCmd_CheckThresholdExpr(void *disp_raw, void *stream_raw) {
    EnbSceneObjDispatcher *disp = disp_raw;
    EnbSceneObjVmStream *stream = stream_raw;
    EnbWorldCore *world = gEnbWorld_ActiveInstance;
    s32 val_a = enb_vm_read_s32(stream);
    s32 val_b = enb_vm_read_s32(stream);
    s32 check_flag = enb_vm_read_s32(stream);

    if (val_a < 0) {
        s32 hi = 0;
        s32 lo = 0;
        if (sscanf(disp->scene_obj->owner->scene_inst->id_str, kEnbStr_m_03d_02d, &hi, &lo) == 2) {
            val_a = (hi * 100) + (lo % 100);
        } else {
            val_a = 0;
        }
    }
    EnbDocCore_CheckProgressThreshold(&world->doc_ptr->core, val_a, val_b, check_flag != 0);
    return 1;
}

s32 EnbSceneObjCmd_CondDualProgressFlag(void *disp_raw, void *stream_raw) {
    EnbSceneObjDispatcher *disp = disp_raw;
    EnbSceneObjVmStream *stream = stream_raw;
    EnbWorldCore *world = gEnbWorld_ActiveInstance;
    s32 obj_id = enb_vm_read_s32(stream);
    s32 target_val = enb_vm_read_s32(stream);
    s32 force_write = enb_vm_read_s32(stream);

    if (obj_id < 0) {
        obj_id = disp->scene_obj->owner->vtable->get_id(disp->scene_obj->owner);
    }
    if (obj_id >= 0xC8 && obj_id < 0x12C) {
        u32 key = (((u32)obj_id & 0xFFFFU) << 16) | 5U;
        s32 cur = EnbDocCore_GetKeyValueFlagAlt(&world->doc_ptr->core, key, 0);
        if (force_write != 0 || cur < target_val) {
            EnbDocCore_SetKeyValueFlag(&world->doc_ptr->core, EnbMath_PackU16Pair((u32)obj_id, 5U), target_val);
        }
        if (cur == 0) {
            s32 next_seq = EnbDocCore_GetKeyValueFlagAlt(&world->doc_ptr->core, 0x72000000U, 0) + 1;
            EnbDocCore_SetKeyValueFlag(&world->doc_ptr->core, EnbMath_PackU16Pair(0x7200U, (u32)next_seq), obj_id);
            EnbDocCore_SetKeyValueFlag(&world->doc_ptr->core, EnbMath_PackU16Pair(0x7200U, 0U), next_seq);
        }
    }
    return 1;
}

s32 EnbSceneObjCmd_PostTaskVmEvent(void *disp_raw, void *stream_raw) {
    EnbSceneObjDispatcher *disp = disp_raw;
    EnbSceneObjVmStream *stream = stream_raw;
    s32 obj_id = enb_vm_read_s32(stream);
    s32 ev_arg = enb_vm_read_s32(stream);

    if (obj_id == 0) {
        ev_arg = disp->scene_obj->owner->vtable->get_id(disp->scene_obj->owner) - 0x4E84;
    }
    EnbGhostActor_OnSpawnOrUpdateFlag(&gEnbScene_TaskVm, 0x523, ev_arg);
    return 1;
}

s32 EnbSceneObjCmd_TriggerVoiceCue(void *disp_raw, void *stream_raw) {
    EnbSceneObjVmStream *stream = stream_raw;
    EnbWorldCore *world = gEnbWorld_ActiveInstance;
    u8 cue_id = enb_vm_read_u8_word(stream);
    s32 param_int = enb_vm_read_s32(stream);
    (void)disp_raw;

    EnbWorldVoiceSub_TriggerCue(&world->voice_sub, (s32)cue_id, (f32)param_int);
    return 1;
}

void EnbSceneObj_UpdateProgressFlag(void *disp_raw, s32 obj_id, u8 add_flag, s32 val) {
    EnbWorldCore *world = gEnbWorld_ActiveInstance;
    void *guard_raw = kEnbRoData_Table_381;
    u8 *warn_once = guard_raw;
    (void)disp_raw;

    if (add_flag == 1U) {
        u32 key = ((u32)obj_id & 0xFFFFU) << 16;
        val += EnbDocCore_GetKeyValueFlagAlt(&world->doc_ptr->core, key, 0);
    }
    if (EnbDocCore_SetKeyValueFlag(&world->doc_ptr->core, EnbMath_PackU16Pair((u32)obj_id, 0U), val) == 0) {
        if (*warn_once != 0U) {
            const void *fmt_raw = kEnbRoData_Table_1952;
            const char *fmt_str = fmt_raw;
            s32 keep = EnbDebug_AssertPrompt(kEnbStr_EN3_SceneObject_cpp, 0x7CF, fmt_str, obj_id, val);
            *warn_once = ((u8)keep & 1U);
        }
    }
}

s32 EnbSceneObjCmd_SetEntityProgressFlag(void *disp_raw, void *stream_raw) {
    EnbSceneObjDispatcher *disp = disp_raw;
    EnbSceneObjVmStream *stream = stream_raw;
    s32 obj_id = enb_vm_read_s32(stream);
    u8 add_flag = enb_vm_read_u8_word(stream);
    s32 val = enb_vm_read_s32(stream);
    u8 notify_flag = enb_vm_read_u8_word(stream);

    if (obj_id < 0) {
        obj_id = disp->scene_obj->owner->vtable->get_id(disp->scene_obj->owner);
    }
    EnbSceneObj_UpdateProgressFlag(disp, obj_id, add_flag, val);
    if (notify_flag != 0U) {
        EnbSceneObjEntity *ent = EnbWorld_FindEntityById(gEnbWorld_ActiveInstance, obj_id);
        if (ent != NULL) {
            ent->vtable->dispatch_msg(ent, 1, 0x4E0001, 0, 0);
        }
    }
    return 1;
}
