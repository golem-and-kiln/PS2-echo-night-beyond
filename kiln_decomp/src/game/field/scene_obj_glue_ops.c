#include <stdio.h>
#include <string.h>
#ifdef __clang__
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#include "field/scene_obj_glue_ops.h"

static inline void enb_glue_copy_ptmf_table(u8 *const *dst_slots, const u32 *const *src_tables, s32 count) {
    s32 i;
    for (i = 0; i < count; i++) {
        memcpy(dst_slots[i], src_tables[i], 12);
    }
}

void EnbSceneObjCtrl_DispatchWorldMsgs(void *disp_raw, s32 target_id, s32 msg_id, s32 param3) {
    EnbSceneObjDispatcher *disp = disp_raw;
    u8 handled = 0U;

    if (target_id == -1) {
        EnbGhostActor_OnSpawnOrUpdateFlag(disp->scene_obj->owner, msg_id, param3);
        return;
    }

    if (target_id == 0) {
        void *vm_raw = &gEnbScene_TaskVm;
        EnbSceneObjTaskVmView *vm = vm_raw;
        handled = vm->vtable->dispatch_msg(vm, 0, (s32)(((u32)msg_id & 0xFFFFU) << 16), 0, 0);
    } else if (target_id == 0x32) {
        if (gEnbWorld_ActiveInstance != NULL) {
            handled = (u8)EnbGhostActor_OnSpawnOrUpdateFlag(gEnbWorld_ActiveInstance, msg_id, param3);
        }
    } else if (target_id == 0x4E20) {
        EnbSceneInstance *scene = disp->scene_obj->owner->scene_inst;
        if (scene != NULL) {
            handled = (u8)EnbGhostScene_DispatchEvent(scene, msg_id, param3);
        }
    } else {
        handled = (u8)EnbWorld_DispatchEntityMsg(gEnbWorld_ActiveInstance, target_id, msg_id, param3);
    }

    if (handled == 0U) {
        u32 fallback_msg = 0x05100000U | ((u32)msg_id & 0xFFFFU);
        disp->scene_obj->owner->vtable->dispatch_msg(disp->scene_obj->owner, 0, (s32)fallback_msg, 0, 0);
    }
}

void EnbSceneObjCtrl_RunJudgeStream(void *disp_raw, s32 trigger_code) {
    EnbSceneObjDispatcher *disp = disp_raw;
    EnbSceneObjStream_EvalExpr(&disp->scene_obj->flags_08, trigger_code);
}

void EnbSceneObjCtrl_SetWorldInt(void *disp_raw, s32 index, s32 val) {
    EnbWorldCore *world = gEnbWorld_ActiveInstance;
    void *base = world->doc_ptr;
    s32 *slot = EnbGhostStride_AddWordIndexB(base, index);
    (void)disp_raw;
    *slot = val;
}

s32 EnbSceneObjCtrl_GetWorldInt(void *disp_raw, s32 index) {
    EnbWorldCore *world = gEnbWorld_ActiveInstance;
    const void *base = world->doc_ptr;
    const s32 *slot = EnbGhostStride_AddWordIndexC(base, index);
    (void)disp_raw;
    return *slot;
}

void EnbSceneObjCtrl_SetWorldFlag(void *disp_raw, s32 index, u8 val) {
    EnbWorldCore *world = gEnbWorld_ActiveInstance;
    void *base = world->doc_ptr;
    u8 *slot = EnbGhostStride_AddByteOffsetA(base, index);
    (void)disp_raw;
    *slot = val;
}

s32 EnbSceneObjCtrl_GetWorldFlag(void *disp_raw, s32 index) {
    EnbWorldCore *world = gEnbWorld_ActiveInstance;
    const void *base = world->doc_ptr;
    const u8 *slot = EnbGhostStride_AddByteOffsetB(base, index);
    (void)disp_raw;
    return *slot != 0U;
}

s32 EnbSceneObjCtrl_ApplyFilterSlot(void *target_raw, void *pair_raw) {
    u32 slot_buf[7];
    s32 ret;
    memset(slot_buf, 0, sizeof(slot_buf));
    EnbGhostFilterSlot_Release(slot_buf);
    EnbGhostFilterSlot_Reset(slot_buf);
    EnbGhostFilterSlot_SetTarget(slot_buf, pair_raw);
    ret = EnbGhostFilterSlot_Apply(slot_buf, target_raw, 1.0f / 60.0f);
    EnbGhostFilterSlot_Release(slot_buf);
    return ret;
}

void EnbSceneObjCtrl_InvokeCmdTable(void *judge_raw, const u32 *cmd_word_ptr) {
    u32 word = *cmd_word_ptr;
    u16 tag_hi = (u16)(word >> 16);
    u16 idx = (u16)(word & 0xFFFFU);
    if (tag_hi == 1U && idx < 0x2EU) {
        CRT____ptmf_scall(judge_raw, cmd_word_ptr, idx, gEnbBss_Buffer_107 + ((size_t)idx * 12U));
    } else {
        EnbScriptVm_Destroy(judge_raw, cmd_word_ptr);
    }
}

void *EnbAudioChannelAdapter_Destroy(void *self_raw, s16 delete_flag) {
    EnbSceneObjAdapterObj *obj = self_raw;
    if (obj != NULL) {
        obj->vtable = gEnbData_Table_293;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(obj);
        }
    }
    return obj;
}

void EnbSceneObjCtrl_ConstructAdapter(void *disp_raw) {
    EnbSceneObjDispatcher *disp = disp_raw;
    disp->scene_obj->vtable->slot_60(disp->scene_obj, 0, 0);
}

void EnbSceneObjNode_GetSubSlot22(void *self_raw) {
    (void)self_raw;
}

void EnbSceneObjCtrl_TriggerSoundStream(void *disp_raw, s32 unused_arg, const EnbSceneObjSoundStreamReq *req) {
    (void)disp_raw;
    (void)unused_arg;
    if (req == NULL) {
        return;
    }
    EnbEchoSoundSys_SetStreamMasterVol(gEnbEcho3_AppInstancePtr, 1.5f);
    if (req->enable != 0 && req->slot_idx >= 0 && req->slot_idx < 0x21) {
        EnbEchoSoundSys_TriggerStreamSlot(gEnbEcho3_AppInstancePtr, req->slot_idx, req->trigger_flag != 0);
    }
}

void EnbSceneObjCtrl_ResetTypeSlot(void *disp_raw) {
    EnbSceneObjDispatcher *disp = disp_raw;
    EnbTypeId_ResetSlot(&disp->scene_obj->owner->reserved_0c);
}

void EnbSceneObjCtrl_IsTargetActive(void *disp_raw, s32 unused_arg, const EnbVec3f *local_vec) {
    EnbSceneObjDispatcher *disp = disp_raw;
    const void *vt_raw = disp->scene_obj->vtable;
    const EnbSceneObjMatrixVtable *mvt = vt_raw;
    const EnbMat44 *mtx = mvt->get_matrix(disp->scene_obj);
    EnbWorldCore *world = gEnbWorld_ActiveInstance;
    void *accum_raw = &world->voice_sub.tail_10c[0x1564];
    EnbVec3f *accum = accum_raw;
    f32 x = local_vec->x;
    f32 y = local_vec->y;
    f32 z = local_vec->z;
    (void)unused_arg;

    accum->x += (mtx->m[0][0] * x) + (mtx->m[1][0] * y) + (mtx->m[2][0] * z);
    accum->y += (mtx->m[0][1] * x) + (mtx->m[1][1] * y) + (mtx->m[2][1] * z);
    accum->z += (mtx->m[0][2] * x) + (mtx->m[1][2] * y) + (mtx->m[2][2] * z);
}

void EnbSceneObjCtrl_RegisterVmCmds(void *disp_raw, void *msg_raw) {
    const EnbSceneObjCmdMsg *msg = msg_raw;
    u8 * const dst_slots[12] = {
        gEnbBss_Buffer_94, gEnbBss_Buffer_95, gEnbBss_Buffer_96, gEnbBss_Buffer_97,
        gEnbBss_Buffer_98, gEnbBss_Buffer_99, gEnbBss_Buffer_100, gEnbBss_Buffer_101,
        gEnbBss_Buffer_102, gEnbBss_Buffer_103, gEnbBss_Buffer_104, gEnbBss_Buffer_105
    };
    const u32 * const src_tables[12] = {
        kEnbRoData_Table_321, kEnbRoData_Table_322, kEnbRoData_Table_323, kEnbRoData_Table_324,
        kEnbRoData_Table_325, kEnbRoData_Table_326, kEnbRoData_Table_327, kEnbRoData_Table_328,
        kEnbRoData_Table_329, kEnbRoData_Table_330, kEnbRoData_Table_331, kEnbRoData_Table_332
    };

    if (gEnbBss_Buffer_106 == 0U) {
        enb_glue_copy_ptmf_table(dst_slots, src_tables, 12);
        gEnbBss_Buffer_106 = 1U;
    }
    if (msg->cmd_id < 0xCU) {
        CRT____ptmf_scall(disp_raw, msg, msg->payload, dst_slots[msg->cmd_id]);
    }
}

void EnbSceneObjCtrl_RegisterNoop(void *disp_raw) {
    (void)disp_raw;
}

void EnbSceneObjCtrl_ResolveTargetId(void *disp_raw, const EnbSceneObjCmdMsg *msg) {
    EnbSceneObjDispatcher *disp = disp_raw;
    void *ref = NULL;

    if (msg->cmd_id == 1U) {
        EnbGhostScene_BindTypeId(&ref, disp->scene_obj, msg->target_id);
        if (!EnbTypeId_IsDefaultSentinel(ref)) {
            EnbTypeId_Release(ref);
            ref = EnbTypeId_GetDefault();
        }
    } else if (msg->cmd_id == 3U) {
        void *node_raw = disp->scene_obj->vtable->get_name(disp->scene_obj);
        if (node_raw != NULL) {
            u8 *node_bytes = node_raw;
            EnbSceneObj_LookupMgrEntry(&ref, disp->scene_obj, msg->target_id, node_bytes + 0x30);
            if (!EnbTypeId_IsDefaultSentinel(ref)) {
                EnbTypeId_Release(ref);
                ref = EnbTypeId_GetDefault();
            }
        } else {
            void *g = kEnbRoData_Table_320;
            u8 *warn_once = g;
            if (*warn_once != 0U) {
                const void *fmt_raw = kEnbRoData_Table_1955;
                const char *fmt_str = fmt_raw;
                s32 keep = EnbDebug_AssertPrompt(kEnbStr_EN3_SceneObject_cpp, 0x464, fmt_str, msg->target_id, msg->payload[0]);
                *warn_once = ((u8)keep & 1U);
            }
        }
    } else if (msg->cmd_id == 0U || msg->cmd_id == 2U) {
        EnbSceneInstance *scene = disp->scene_obj->owner->scene_inst;
        if (msg->cmd_id == 0U || scene == NULL || ((u8)scene->id_str[0xF4] & 0x02U) == 0U) {
            u8 *tbl = disp->scene_obj->vtable->get_ref_obj(disp->scene_obj);
            EnbSceneObj_LookupMgrEntryConst(&ref, disp->scene_obj, msg->target_id, tbl + 0x30);
            if (!EnbTypeId_IsDefaultSentinel(ref)) {
                EnbTypeId_Release(ref);
                ref = EnbTypeId_GetDefault();
            }
        }
    }
}

void EnbSceneObjCtrl_PlaySfxAtWorldPos(void *disp_raw, const EnbSceneObjCmdMsg *msg) {
    EnbSceneObjDispatcher *disp = disp_raw;
    EnbSceneObjWorldEntity *ent = disp->scene_obj->vtable->get_entity(disp->scene_obj);
    if (ent != NULL) {
        EnbVec4f pos;
        void *handle = NULL;
        void *handle_ptr = &handle;
        pos.x = 0.0f;
        pos.y = 0.0f;
        pos.z = 1.0f;
        pos.w = 1.0f;
        EnbSfxHandle_PlayAt(&handle, ent->emitter_2034, msg->target_id, &pos, 0.0f);
        EnbRefCountedTarget_Release(handle_ptr);
    }
}

void EnbSceneObjCtrl_PlaySfxFromEntity(void *disp_raw, const EnbSceneObjCmdMsg *msg_holder, const EnbSceneObjSfxMsg *sfx_msg) {
    EnbSceneObjDispatcher *disp = disp_raw;
    const void *vt_raw = disp->scene_obj->vtable;
    const EnbSceneObjMatrixVtable *mvt = vt_raw;
    void *emitter = mvt->get_emitter_ctx(disp->scene_obj, sfx_msg->mode);

    if (emitter != NULL && disp->scene_obj->scene_inst != NULL) {
        EnbVec4f pos;
        EnbVec3f rot;
        void *handle = NULL;
        void *handle_ptr = &handle;

        pos.x = sfx_msg->pos.x;
        pos.y = sfx_msg->pos.y;
        pos.z = sfx_msg->pos.z;
        pos.w = 1.0f;
        rot.x = sfx_msg->rot_deg.x * kEnbMath_DegToRadF32;
        rot.y = sfx_msg->rot_deg.y * kEnbMath_DegToRadF32;
        rot.z = sfx_msg->rot_deg.z * kEnbMath_DegToRadF32;

        EnbSfxHandle_AcquireDir(&handle, disp->scene_obj->scene_inst->audio_pool,
                                msg_holder->target_id, emitter, &pos, &rot);
        EnbSfxEmitter_AttachHandle(&disp->scene_obj->state_14, &handle);
        EnbRefCountedTarget_Release(handle_ptr);
    }
}

void EnbSceneObjCtrl_PlaySfxFromWorld(void *disp_raw, const EnbSceneObjCmdMsg *msg) {
    EnbSceneObjDispatcher *disp = disp_raw;
    const void *vt_raw = disp->scene_obj->vtable;
    const EnbSceneObjMatrixVtable *mvt = vt_raw;
    void *emitter;

    if (gEnbBss_Buffer_90 == 0) {
        memset(gEnbBss_Buffer_91, 0, 12);
        gEnbBss_Buffer_90 = 1;
        gEnbBss_Buffer_92 = 0;
        gEnbBss_Buffer_93 = 0;
    }

    emitter = mvt->get_emitter_ctx(disp->scene_obj, 0);
    if (emitter != NULL && disp->scene_obj->scene_inst != NULL) {
        void *handle = NULL;
        void *handle_ptr = &handle;
        EnbSfxHandle_AcquireDir(&handle, disp->scene_obj->scene_inst->audio_pool,
                                msg->target_id, emitter, kEnbRoData_Table_1874, gEnbBss_Buffer_91);
        EnbSfxEmitter_AttachHandle(&disp->scene_obj->state_14, &handle);
        EnbRefCountedTarget_Release(handle_ptr);
    }
}

void EnbSceneObjCtrl_RegisterSfxCmds(void *disp_raw, const EnbSceneObjCmdMsg *msg) {
    u8 * const dst_slots[3] = { gEnbBss_Buffer_86, gEnbBss_Buffer_87, gEnbBss_Buffer_88 };
    const u32 * const src_tables[3] = {
        kEnbRoData_Table_317, kEnbRoData_Table_317 + 4, kEnbRoData_Table_319
    };

    if (gEnbBss_Buffer_89 == 0U) {
        enb_glue_copy_ptmf_table(dst_slots, src_tables, 3);
        gEnbBss_Buffer_89 = 1U;
    }
    if (msg->cmd_id < 3U) {
        CRT____ptmf_scall(disp_raw, msg, msg->payload, dst_slots[msg->cmd_id]);
    }
}

void EnbGhostSound_SyncRefTimer(void *cb_group, const u8 *keyframe_bytes) {
    u8 * const dst_slots[3] = { gEnbBss_Buffer_82, gEnbBss_Buffer_83, gEnbBss_Buffer_84 };
    const u32 * const src_tables[3] = {
        kEnbRoData_Table_314, kEnbRoData_Table_315, kEnbRoData_Table_316
    };
    u8 op = keyframe_bytes[0];

    if (gEnbBss_Buffer_85 == 0U) {
        enb_glue_copy_ptmf_table(dst_slots, src_tables, 3);
        gEnbBss_Buffer_85 = 1U;
    }
    if (op < 3U) {
        CRT____ptmf_scall(cb_group, keyframe_bytes, op, dst_slots[op]);
    }
}

s32 EnbSceneObjNode_Destroy(void *node_raw, s32 a1, s32 a2, s32 a3, s32 a4) {
    EnbSceneObjAdapterNode *node = node_raw;
    if (node->sub_08_vt->slot_10(&node->sub_08_vt) != 0) {
        return 1;
    }
    return Crt_PureVirtualCallTrap(node, a1, a2, a3, a4);
}

void EnbSceneObjNode_ResetAndEval(void *node_raw, const EnbSceneInstance *scene_inst) {
    u8 *node_bytes = node_raw;
    s32 hi = 0;
    s32 lo = 0;
    s32 code = 0;

    if (sscanf(scene_inst->id_str, kEnbStr_m_03d_02d, &hi, &lo) == 2) {
        code = (hi * 100) + (lo % 100);
    }
    EnbSceneObjStream_EvalExpr(node_bytes + 8, code);
}
