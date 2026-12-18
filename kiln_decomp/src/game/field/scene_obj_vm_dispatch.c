#include <stdlib.h>
#include <string.h>
#include "sdk/ee_sdk.h"
#include "field/scene_obj_vm_dispatch.h"

static inline s32 enb_disp_read_s32(EnbSceneObjVmStream *stream) {
    s32 val;
    memcpy(&val, stream->cursor, sizeof(val));
    stream->cursor += 4;
    return val;
}

static inline u16 enb_disp_read_u16(EnbSceneObjVmStream *stream) {
    u16 val;
    memcpy(&val, stream->cursor, sizeof(val));
    stream->cursor += 4;
    return val;
}

s32 EnbSceneObj_SetNodeStateAndDispatch(void *disp_raw, void *stream_raw) {
    EnbSceneObjDispatcher *disp = disp_raw;
    EnbSceneObjVmStream *stream = stream_raw;
    s32 speed_x100 = enb_disp_read_s32(stream);
    s32 p1 = enb_disp_read_s32(stream);
    s32 p2 = enb_disp_read_s32(stream);
    s32 count = enb_disp_read_s32(stream);
    u8 *list_cursor = stream->cursor;
    s32 aborted = 0;
    s32 i;

    if (count == 0) {
        return 1;
    }
    stream->cursor += count * 4;
    for (i = 0; i < count; i++) {
        s32 target_id;
        memcpy(&target_id, list_cursor + (i * 4), sizeof(target_id));
        if (disp->scene_obj->vtable->step_target(disp->scene_obj, target_id,
                                                 (f32)speed_x100 / 100.0f, (f32)p1, (f32)p2) == 0) {
            aborted = 1;
            break;
        }
    }
    EnbGhostActor_OnSpawnOrUpdateFlag(disp->scene_obj, aborted ? 0x525 : 0x524, 0);
    return 1;
}

s32 EnbSceneObjCmd_PushTwoOps(void *disp_raw, void *stream_raw) {
    EnbSceneObjDispatcher *disp = disp_raw;
    EnbSceneObjVmStream *stream = stream_raw;
    EnbSceneObjSubStream sub_stream;
    s32 jump_off;
    u32 *slot;

    if (stream->phase == 0) {
        u32 op0 = (u32)enb_disp_read_s32(stream);
        slot = EnbGhostStride_AddWordIndex(stream->cmd_queue, 0);
        *slot = op0;
        stream->phase += 1;
        stream->sub_step = 0;
    }

    sub_stream.base_ptr = stream->base_ptr;
    sub_stream.cursor = stream->cursor;
    memcpy(&jump_off, sub_stream.cursor, sizeof(jump_off));
    sub_stream.cursor = sub_stream.base_ptr + jump_off;
    disp->vtable->exec_sub(disp, &sub_stream);

    slot = EnbGhostStride_AddWordIndex(stream->cmd_queue, 0);
    if (disp->vtable->slot_34(disp, *slot) == 0) {
        stream->cursor += 4;
        return 1;
    }
    return 0;
}

s32 EnbSceneObjState_Slot11Noop(void *disp_raw) {
    (void)disp_raw;
    return 0;
}

s32 EnbSceneObjCmd_SetNodeProgressFlag(void *disp_raw, void *stream_raw) {
    EnbSceneObjDispatcher *disp = disp_raw;
    EnbSceneObjVmStream *stream = stream_raw;
    EnbWorldCore *world = gEnbWorld_ActiveInstance;
    s32 obj_id = enb_disp_read_s32(stream);
    s32 val = enb_disp_read_s32(stream);

    if (obj_id < 0) {
        obj_id = disp->scene_obj->owner->vtable->get_id(disp->scene_obj->owner);
    }
    EnbDocCore_SetKeyValueFlag(&world->doc_ptr->core, EnbMath_PackU16Pair((u32)obj_id, 1U), val);
    return 1;
}

s32 EnbSceneObjCmd_ExecRandomTargetStep(void *disp_raw, void *stream_raw) {
    EnbSceneObjDispatcher *disp = disp_raw;
    EnbSceneObjVmStream *stream = stream_raw;
    EnbWorldCore *world = gEnbWorld_ActiveInstance;
    s32 target_id = enb_disp_read_s32(stream);
    s32 base_op = enb_disp_read_s32(stream);
    s32 count = enb_disp_read_s32(stream);
    s32 rand_mode = enb_disp_read_s32(stream);
    EnbSceneObjEntity *ent;
    void *mdl_raw;
    EnbSceneObjModelHandle *mdl;

    if (target_id < 0) {
        target_id = disp->scene_obj->owner->vtable->get_id(disp->scene_obj->owner);
    }
    ent = EnbWorld_FindEntityById(world, target_id);
    if (ent == NULL) {
        void *g = kEnbRoData_Table_379;
        u8 *warn_once = g;
        if (*warn_once != 0U) {
            const void *fmt_raw = kEnbRoData_Table_1953;
            const char *fmt_str = fmt_raw;
            s32 keep = EnbDebug_AssertPrompt(kEnbStr_EN3_SceneObject_cpp, 0x6D9, fmt_str, target_id);
            *warn_once = ((u8)keep & 1U);
        }
        return 1;
    }

    mdl_raw = ent->vtable->get_model(ent);
    mdl = mdl_raw;
    if (mdl == NULL) {
        void *g = kEnbRoData_Table_380;
        u8 *warn_once = g;
        if (*warn_once != 0U) {
            const void *fmt_raw = kEnbRoData_Table_1954;
            const char *fmt_str = fmt_raw;
            s32 keep = EnbDebug_AssertPrompt(kEnbStr_EN3_SceneObject_cpp, 0x6DF, fmt_str);
            *warn_once = ((u8)keep & 1U);
        }
        return 1;
    }

    if (stream->phase == 0) {
        s32 owner_id = disp->scene_obj->owner->vtable->get_id(disp->scene_obj->owner);
        u32 key = (((u32)owner_id & 0xFFFFU) << 16) | 1U;
        s32 choice = EnbDocCore_GetKeyValueFlagAlt(&world->doc_ptr->core, key, 0);
        u32 *slot;
        if (rand_mode != 0) {
            s32 next = choice;
            if (rand_mode == 1) {
                next = rand() % (count - 1);
            } else {
                next += 1;
                if (next > (count - 1)) {
                    next = count - (rand_mode - 1);
                }
            }
            EnbDocCore_SetKeyValueFlag(&world->doc_ptr->core, EnbMath_PackU16Pair((u32)owner_id, 1U), next);
        } else {
            choice = 0;
        }
        slot = EnbGhostStride_AddWordIndex(stream->cmd_queue, 0);
        *slot = (u32)(base_op + (choice * 10));
        stream->phase = 1;
        stream->sub_step = 0;
    }

    if (stream->phase == 1) {
        u32 *slot = EnbGhostStride_AddWordIndex(stream->cmd_queue, 0);
        EnbSceneObjFilterPair msg;
        msg.base_val = (s32)*slot;
        msg.target_val = (s32)(size_t)mdl->flags_ptr;
        if (EnbGhostActor_OnSpawnOrUpdateFlag(&gEnbScene_TaskVm, 0x508, (s32)(size_t)&msg) != 0) {
            mdl->flags_ptr[8] = (u8)((mdl->flags_ptr[8] & 0xF7U) | 0x08U);
            stream->phase += 1;
            stream->sub_step = 0;
        } else {
            EnbGhostActor_OnSpawnOrUpdateFlag(ent, 0x529, 0);
            return 1;
        }
    }

    if (stream->phase == 2) {
        if ((mdl->flags_ptr[8] & 0x08U) == 0U) {
            u32 *slot = EnbGhostStride_AddWordIndex(stream->cmd_queue, 0);
            *slot += 1U;
            stream->phase = 1;
            stream->sub_step = 0;
        }
    }
    stream->cursor -= 0x10;
    return 0;
}

s32 EnbSceneObjCmd_PostSceneTaskEvent(void *disp_raw, void *stream_raw) {
    EnbSceneObjDispatcher *disp = disp_raw;
    s32 arg = disp->scene_obj->owner->vtable->slot_48(disp->scene_obj->owner, 0);
    (void)stream_raw;
    EnbGhostActor_OnSpawnOrUpdateFlag(&gEnbScene_TaskVm, 0x52C, arg);
    return 1;
}

s32 EnbSceneObjCmd_CheckStreamArgPair(void *disp_raw, void *stream_raw) {
    EnbSceneObjDispatcher *disp = disp_raw;
    EnbSceneObjVmStream *stream = stream_raw;
    s32 a0 = enb_disp_read_s32(stream);
    s32 a1 = enb_disp_read_s32(stream);
    disp->scene_obj->owner->vtable->slot_60(disp->scene_obj->owner, a0, a1);
    return 1;
}

s32 EnbSceneObjCmd_PushOneOp(void *disp_raw, void *stream_raw) {
    EnbSceneObjDispatcher *disp = disp_raw;
    EnbSceneObjVmStream *stream = stream_raw;
    u32 *slot;

    if (stream->phase == 0) {
        u32 op0 = (u32)enb_disp_read_s32(stream);
        slot = EnbGhostStride_AddWordIndex(stream->cmd_queue, 0);
        *slot = op0;
        stream->phase += 1;
        stream->sub_step = 0;
    }
    slot = EnbGhostStride_AddWordIndex(stream->cmd_queue, 0);
    return disp->vtable->slot_34(disp, *slot) == 0;
}

s32 EnbSceneObjCmd_WriteSlotWord(void *disp_raw, void *stream_raw) {
    EnbSceneObjDispatcher *disp = disp_raw;
    EnbSceneObjVmStream *stream = stream_raw;
    s32 a0 = enb_disp_read_s32(stream);
    s32 a1 = enb_disp_read_s32(stream);
    disp->vtable->slot_30(disp, a0, a1 != 0);
    return 1;
}

void EnbSceneObjState_Slot10Noop(void *disp_raw) {
    (void)disp_raw;
}

s32 EnbSceneObjCmd_CopyNodeWord(void *disp_raw, void *stream_raw) {
    EnbSceneObjDispatcher *disp = disp_raw;
    EnbSceneObjVmStream *stream = stream_raw;
    s32 a0 = enb_disp_read_s32(stream);
    disp->vtable->slot_2c(disp, a0);
    return 1;
}

void EnbSceneObjState_Slot09Noop(void *disp_raw) {
    (void)disp_raw;
}

s32 EnbSceneObjCmd_CheckNodeWord(void *disp_raw, void *stream_raw) {
    EnbSceneObjDispatcher *disp = disp_raw;
    EnbSceneObjVmStream *stream = stream_raw;
    s32 a0 = enb_disp_read_s32(stream);
    (void)enb_disp_read_s32(stream);
    disp->vtable->slot_38(disp, a0 != 0);
    return 1;
}

void EnbSceneObjState_GetTargetOffset(void *disp_raw) {
    EnbSceneObjDispatcher *disp = disp_raw;
    disp->scene_obj->vtable->slot_18(disp->scene_obj);
}

void EnbSceneObjNode_GetRefType(void *node_raw, s32 bit_val) {
    EnbSceneObjDispatcher *node = node_raw;
    node->scene_obj->flags_08 = (u8)((node->scene_obj->flags_08 & 0xFEU) | ((u8)bit_val & 1U));
}

s32 EnbSceneObjNode_SetWorldFlagA(void *disp_raw) {
    EnbSceneObjDispatcher *disp = disp_raw;
    disp->vtable->slot_3c(disp);
    return 1;
}

void EnbSceneObjState_Slot13Noop(void *disp_raw) {
    (void)disp_raw;
}

s32 EnbSceneObjNode_DispatchAndClearAudio(void *disp_raw, void *stream_raw) {
    EnbSceneObjDispatcher *disp = disp_raw;
    EnbSceneInstance *scene = disp->scene_obj->owner->scene_inst;
    (void)stream_raw;
    if (scene != NULL) {
        EnbGhostScene_DispatchEvent(scene, 0x531, 0);
        EnbSceneAudioPool_Clear(scene->audio_pool);
    }
    return 1;
}

s32 EnbSceneObjNode_PlaySfxDirectional(void *disp_raw, void *stream_raw) {
    EnbSceneObjDispatcher *disp = disp_raw;
    EnbSceneObjVmStream *stream = stream_raw;
    s32 args[8];
    EnbVec4f pos;
    EnbVec3f rot;
    void *emitter;

    memcpy(args, stream->cursor, sizeof(args));
    stream->cursor += sizeof(args);
    pos.x = (f32)args[2] * 0.01f;
    pos.y = (f32)args[3] * 0.01f;
    pos.z = (f32)args[4] * 0.01f;
    pos.w = 1.0f;
    rot.x = (f32)args[5] * kEnbMath_DegToRadF32;
    rot.y = (f32)args[6] * kEnbMath_DegToRadF32;
    rot.z = (f32)args[7] * kEnbMath_DegToRadF32;

    emitter = disp->scene_obj->vtable->get_name(disp->scene_obj);
    if (emitter != NULL && disp->scene_obj->scene_inst != NULL) {
        void *handle = NULL;
        void *handle_ptr = &handle;
        EnbSfxHandle_AcquireDir(&handle, disp->scene_obj->scene_inst->audio_pool, args[0], emitter, &pos, &rot);
        EnbSfxEmitter_AttachHandle(&disp->scene_obj->state_14, &handle);
        EnbRefCountedTarget_Release(handle_ptr);
    }
    return 1;
}

s32 EnbSceneObjNode_Slot15Noop(void *disp_raw) {
    (void)disp_raw;
    return 0;
}

s32 EnbSceneObjNode_SetStateWord(void *disp_raw, void *stream_raw) {
    EnbSceneObjDispatcher *disp = disp_raw;
    EnbSceneObjVmStream *stream = stream_raw;
    s32 enabled = enb_disp_read_s32(stream);
    disp->scene_obj->vtable->slot_1c(disp->scene_obj, enabled != 0);
    return 1;
}

s32 EnbSceneObjNode_SyncKeyframeAudio(void *disp_raw, void *stream_raw, f32 dt) {
    EnbSceneObjDispatcher *disp = disp_raw;
    EnbSceneObjVmStream *stream = stream_raw;
    u8 op_mode = stream->cursor[0];
    EnbSceneObjSubSlot *src_slot;
    stream->cursor += 8;

    src_slot = disp->scene_obj->vtable->get_sub_slot(disp->scene_obj);
    if (src_slot != NULL) {
        EnbGhostSoundSlot slot;
        EnbSceneObjKeyframeIter iter;
        EnbSceneObjCallbackPair cb_pair;
        f32 dt_frames;

        slot.active_flag = src_slot->active_flag;
        slot.pad_08 = src_slot->pad_08;
        slot.timer = 0.0f;
        slot.mode = op_mode;
        slot.loop_flag = 0U;

        cb_pair.vtable = gEnbData_Table_272;
        cb_pair.target_obj = disp->scene_obj;

        dt_frames = dt * 60.0f;
        if (slot.active_flag != 0U && slot.timer >= 0.0f) {
            void *iter_raw = &iter;
            EnbGhostSound_QueryKeyframes(iter_raw, &slot, slot.mode, dt_frames);
            while (!EnbSceneObjNode_GetTimerFlag(&iter)) {
                const u8 **kf_ptr = EnbSceneObjNode_GetTimerPtr(&iter);
                EnbGhostSound_SyncRefTimer(&cb_pair, *kf_ptr);
                if (slot.timer < 0.0f) {
                    break;
                }
                EnbSceneObjNode_SetTimerFlag(&iter);
            }
            if (EnbSceneObjNode_ResetTimerNoop(&iter) != 0U) {
                slot.timer = (slot.loop_flag != 0U) ? 0.0f : -1.0f;
            } else {
                slot.timer += dt_frames;
            }
            EnbGhostActor_DestroyArrayNode(&iter, -1);
        }
    }
    return 1;
}

u8 EnbSceneObjNode_ResetTimerNoop(EnbSceneObjKeyframeIter *iter) {
    return iter->changed_flag;
}

s32 EnbSceneObjNode_GetTimerFlag(const EnbSceneObjKeyframeIter *iter) {
    return iter->cur_node == NULL || iter->cur_node == iter->end_node;
}

void EnbSceneObjNode_SetTimerFlag(EnbSceneObjKeyframeIter *iter) {
    u16 stride;
    u8 prev_tag = iter->cur_node[1];
    memcpy(&stride, iter->cur_node + 2, sizeof(stride));
    iter->cur_node += stride;
    iter->changed_flag = (prev_tag != iter->cur_node[1]) ? 1U : 0U;
}

const u8 **EnbSceneObjNode_GetTimerPtr(EnbSceneObjKeyframeIter *iter) {
    return &iter->cur_node;
}

s32 EnbSceneObjNode_Slot13Noop(void *disp_raw) {
    (void)disp_raw;
    return 0;
}

s32 EnbSceneObjNode_ReadWorldFlag(void *disp_raw, void *stream_raw) {
    EnbSceneObjDispatcher *disp = disp_raw;
    EnbSceneObjVmStream *stream = stream_raw;
    u8 a0 = stream->cursor[0];
    s32 a1;
    EnbSceneObjSubSlot *sub;

    memcpy(&a1, stream->cursor + 4, sizeof(a1));
    stream->cursor += 8;
    sub = disp->scene_obj->vtable->get_sub_slot(disp->scene_obj);
    if (sub != NULL) {
        sub->vtable->set_sub_flag(sub, a0, a1 != 0);
    }
    return 1;
}

s32 EnbSceneObjNode_ReadWorldWord(void *disp_raw, void *stream_raw) {
    EnbSceneObjDispatcher *disp = disp_raw;
    EnbSceneObjVmStream *stream = stream_raw;
    s32 a0 = enb_disp_read_s32(stream);
    (void)enb_disp_read_s32(stream);
    disp->scene_obj->vtable->slot_20(disp->scene_obj, a0 != 0);
    return 1;
}

void EnbSceneObjNode_SetEnabled(void *node_raw, s32 enabled) {
    EnbSceneObjDispatcher *node = node_raw;
    node->scene_obj->flags_08 = (u8)((node->scene_obj->flags_08 & 0xFBU) | (((u8)enabled & 1U) << 2));
}

s32 EnbSceneObjNode_CheckFlagTrigger(void *disp_raw, void *stream_raw) {
    EnbSceneObjDispatcher *disp = disp_raw;
    EnbSceneObjVmStream *stream = stream_raw;
    s32 p0 = enb_disp_read_s32(stream);
    s32 p1 = enb_disp_read_s32(stream);
    s32 p2 = enb_disp_read_s32(stream);
    s32 p3 = enb_disp_read_s32(stream);
    const void *vt_raw = disp->scene_obj->vtable;
    const EnbSceneObjNodeVtable *nvt = vt_raw;
    u8 hit = nvt->eval_flag_range(disp->scene_obj, (f32)p0 / 100.0f, (f32)p1, (f32)p2, (f32)p3 / 100.0f);
    EnbGhostActor_OnSpawnOrUpdateFlag(disp->scene_obj, (hit != 0U) ? 0x506 : 0x507, 0);
    return 1;
}

s32 EnbSceneObjNode_GetFlagValue(void *disp_raw, void *stream_raw) {
    EnbSceneObjVmStream *stream = stream_raw;
    EnbWorldCore *world = gEnbWorld_ActiveInstance;
    u16 key_hi = enb_disp_read_u16(stream);
    (void)disp_raw;
    (void)EnbDocCore_GetKeyValueFlagAlt(&world->doc_ptr->core, (u32)key_hi << 16, 0);
    return 1;
}

s32 EnbSceneObjStream_SetParam(void *disp_raw, void *stream_raw) {
    EnbSceneObjDispatcher *disp = disp_raw;
    EnbSceneObjVmStream *stream = stream_raw;
    s32 a0 = enb_disp_read_s32(stream);
    s32 a1 = enb_disp_read_s32(stream);
    disp->vtable->slot_24(disp, a0, a1, disp->scene_obj->owner);
    return 1;
}

s32 EnbSceneObjStream_GetParam(void *disp_raw, void *stream_raw) {
    EnbSceneObjDispatcher *disp = disp_raw;
    EnbSceneObjVmStream *stream = stream_raw;
    s32 a0 = enb_disp_read_s32(stream);
    s32 a1 = enb_disp_read_s32(stream);
    disp->scene_obj->vtable->slot_30(disp->scene_obj, a0, a1);
    return 1;
}

void EnbSceneObjNode_Slot10Noop(void *disp_raw) {
    (void)disp_raw;
}

s32 EnbSceneObjStream_EvalCond(void *disp_raw) {
    EnbSceneObjDispatcher *disp = disp_raw;
    (void)EnbSceneObj_EvalJudgeExpr(&disp->scene_obj->flags_08);
    return 3;
}

s32 EnbSceneObjStream_ApplyProgressOp(void *disp_raw, void *stream_raw) {
    EnbSceneObjDispatcher *disp = disp_raw;
    EnbSceneObjVmStream *stream = stream_raw;
    s32 val = enb_disp_read_s32(stream);
    s32 add_mode = enb_disp_read_s32(stream);
    s32 obj_id = disp->scene_obj->owner->vtable->get_id(disp->scene_obj->owner);
    EnbSceneObj_UpdateProgressFlag(disp, obj_id, (u8)add_mode, val);
    return 1;
}

s32 EnbSceneObjStream_TriggerRandomFilter(void *disp_raw, void *stream_raw) {
    EnbSceneObjDispatcher *disp = disp_raw;
    EnbSceneObjVmStream *stream = stream_raw;
    s32 chance = enb_disp_read_s32(stream);
    s32 filter_idx = enb_disp_read_s32(stream);

    if (chance >= 100 || (rand() % 100) <= chance) {
        EnbSceneObjFilterPair pair;
        pair.base_val = disp->scene_obj->base_idx_18;
        pair.target_val = pair.base_val + filter_idx;
        EnbGhostFilterSlot_SetTarget(disp->scene_obj->filter_slot_78, &pair);
    }
    return 1;
}

s32 EnbSceneObjStream_RollRandomChoice(void *disp_raw, void *stream_raw) {
    EnbSceneObjDispatcher *disp = disp_raw;
    EnbSceneObjVmStream *stream = stream_raw;
    s32 chance = enb_disp_read_s32(stream);
    s32 state_val = enb_disp_read_s32(stream);

    if (chance >= 100 || (rand() % 100) <= chance) {
        disp->scene_obj->state_14 = state_val;
        return 2;
    }
    return 1;
}
