#include <stdio.h>
#include <string.h>
#ifdef __clang__
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#include "field/scene_obj_ctrl_core.h"

static void enb_release_default_type_id(EnbSceneObjTypeSlot **slot_ptr) {
    if (!EnbTypeId_IsDefaultSentinel(*slot_ptr)) {
        EnbTypeId_Release(*slot_ptr);
        *slot_ptr = EnbTypeId_GetDefault();
    }
}

static void enb_assign_type_ref(EnbSceneObjTypeHost *host, EnbSceneObjTypeSlot *ref, void **out_ref) {
    if (EnbTypeId_AcquirePtr(&ref) != NULL) {
        enb_release_default_type_id(&host->holder->type_0c);
        host->holder->type_0c = ref;
        host->holder->type_0c->ref_count += 1;
    }
    *out_ref = ref;
    ref->ref_count += 1;
    if (!EnbTypeId_IsDefaultSentinel(ref)) {
        EnbTypeId_Release(ref);
        ref = EnbTypeId_GetDefault();
    }
}

void **EnbSceneObj_LookupMgrEntry(void **out_ref, void *scene_obj, s32 msg_tag, void *target_name) {
    EnbWorldCore *world = gEnbWorld_ActiveInstance;
    EnbSceneObjTypeHost *host = scene_obj;
    EnbSceneObjTypeSlot *ref = NULL;
    EnbWorldSceneMgr_LookupByName(&ref, &world->scene_mgr, msg_tag, target_name, host->holder->owner->scene_id_tag);
    enb_assign_type_ref(host, ref, out_ref);
    return NULL;
}

void **EnbSceneObj_LookupMgrEntryConst(void **out_ref, void *scene_obj, s32 msg_tag, void *target_name) {
    EnbWorldCore *world = gEnbWorld_ActiveInstance;
    EnbSceneObjTypeHost *host = scene_obj;
    EnbSceneObjTypeSlot *ref = NULL;
    EnbWorldSceneMgr_LookupConstByName(&ref, &world->scene_mgr, msg_tag, target_name, host->holder->owner->scene_id_tag);
    enb_assign_type_ref(host, ref, out_ref);
    return NULL;
}

void **EnbGhostScene_BindTypeId(void **out_type, void *scene_obj, s32 msg_tag) {
    EnbWorldCore *world = gEnbWorld_ActiveInstance;
    EnbSceneObjTypeHost *host = scene_obj;
    EnbSceneObjTypeSlot *ref = NULL;
    EnbWorld_FindSceneIdByCode(&ref, &world->scene_mgr, msg_tag, (s32)(size_t)host->holder->owner->scene_id_tag);
    enb_assign_type_ref(host, ref, out_type);
    return NULL;
}

void EnbSceneObj_UpdateFilterSub(void *obj_raw, f32 dt) {
    u8 *obj_bytes = obj_raw;
    EnbGhostActor_StepAnimState(obj_bytes + 8, dt);
}

void EnbGhostFilterSub_ResetTail(void *filter_raw) {
    EnbSceneObjJudge *judge = filter_raw;
    judge->owner_id = 0;
    judge->cur_state = -1;
    judge->prev_state = -1;
    judge->handler = NULL;
}

s32 EnbSceneObj_EvalDefaultJudge(void *judge_raw) {
    return EnbSceneObj_EvalJudgeExpr(judge_raw);
}

s32 EnbSceneObj_JudgeFlagEq(void *judge_raw, s32 unused_a1, void *stream_raw) {
    const EnbSceneObjJudge *judge = judge_raw;
    EnbWorldCore *world = gEnbWorld_ActiveInstance;
    const EnbSceneObjJudgeParam *param = stream_raw;
    char name_buf[16];
    s32 hi = 0;
    s32 lo = 0;
    s32 packed = 0;
    s32 val;
    (void)unused_a1;

    strncpy(name_buf, kEnbStr_ReverbDefaultEmpty, 0x0F);
    name_buf[0x0F] = '\0';

    if (param->target_code < 0) {
        EnbSceneObjEntity *ent = EnbWorld_FindEntityById(world, judge->owner_id);
        if (ent != NULL && ent->scene_inst != NULL) {
            strcpy(name_buf, ent->scene_inst->id_str);
        }
    } else {
        u32 tmp_a[4];
        u32 tmp_b[4];
        const void *tmp_b_raw = tmp_b;
        const char *tmp_b_str = tmp_b_raw;
        EnbString_InitEmpty(tmp_a);
        EnbString_Format(tmp_a, kEnbStr_m_03d_02d_2, param->target_code / 100, param->target_code % 100);
        EnbString_AssignCStr(tmp_b, EnbString_CStr(tmp_a));
        strcpy(name_buf, tmp_b_str);
    }

    if (sscanf(name_buf, kEnbStr_m_03d_02d, &hi, &lo) == 2) {
        packed = (hi * 100) + (lo % 100);
    }

    val = EnbDocCore_GetKeyValueFlagAlt(&world->doc_ptr->core, 0x75300000U | ((u32)packed & 0xFFFFU), 0);
    if (val >= 0 && val < 4) {
        return val == param->expected_val;
    }

    {
        void *g = kEnbRoData_Table_313;
        u8 *warn_once = g;
        if (*warn_once != 0U) {
            const void *fmt_raw = kEnbRoData_Table_1956;
            const char *fmt_str = fmt_raw;
            s32 keep = EnbDebug_AssertPrompt(kEnbStr_EN3_SceneObject_cpp, 0x2B1, fmt_str, param->target_code, val);
            *warn_once = ((u8)keep & 1U);
        }
    }
    return 0;
}

s32 EnbSceneObj_JudgeSlot0Noop(void *judge_raw) {
    (void)judge_raw;
    return 1;
}

s32 EnbSceneObj_JudgeKeyEq(void *judge_raw, s32 unused_a1, void *key_raw) {
    EnbWorldCore *world = gEnbWorld_ActiveInstance;
    const EnbSceneObjJudgeKey *key_info = key_raw;
    s32 val = EnbDocCore_GetKeyValueFlagAlt(&world->doc_ptr->core, (u32)key_info->key_hi << 16, -1);
    (void)judge_raw;
    (void)unused_a1;

    if (val < 0) {
        void *g = kEnbRoData_Table_312;
        u8 *warn_once = g;
        if (*warn_once != 0U) {
            const void *fmt_raw = kEnbRoData_Table_1957;
            const char *fmt_str = fmt_raw;
            s32 keep = EnbDebug_AssertPrompt(kEnbStr_EN3_SceneObject_cpp, 0x289, fmt_str, key_info->key_hi, val);
            *warn_once = ((u8)keep & 1U);
        }
        return 0;
    }
    return val == key_info->expected_val;
}

s32 EnbSceneObj_JudgeSlot2Noop(void *judge_raw, s32 val, const s32 *expected_ptr) {
    (void)judge_raw;
    return *expected_ptr == val;
}

s32 EnbSceneObj_BindCmdTable(void *judge_raw, s32 cur_val) {
    EnbSceneObjJudge *judge = judge_raw;
    const EnbSceneObjCmdOp *cmd = judge->active_entry->cmds;
    u8 * const dst_slots[4] = {
        gEnbBss_Buffer_77, gEnbBss_Buffer_78, gEnbBss_Buffer_79, gEnbBss_Buffer_80
    };
    const u32 * const src_tables[4] = {
        kEnbRoData_Table_305, kEnbRoData_Table_306, kEnbRoData_Table_307, kEnbRoData_Table_308
    };

    while (cmd->op_or_end >= 0) {
        if (gEnbBss_Buffer_81 == 0U) {
            s32 i;
            for (i = 0; i < 4; i++) {
                memcpy(dst_slots[i], src_tables[i], 12);
            }
            gEnbBss_Buffer_81 = 1U;
        }
        if (cmd->mode >= 4U) {
            void *g = kEnbRoData_Table_309;
            u8 *warn_once = g;
            if (*warn_once != 0U) {
                s32 keep = EnbDebug_AssertPrompt(kEnbStr_EN3_SceneObject_cpp, 0x25F, kEnbStr_Entry_JudgeCmd_d_Error);
                *warn_once = ((u8)keep & 1U);
            }
        } else if (CRT____ptmf_scall(judge, cur_val, cmd, dst_slots[cmd->mode]) != 0) {
            if (cmd->action == 0U) {
                return cmd->arg_04;
            }
            if (cmd->action == 1U) {
                const void *next_raw = judge->script_base + cmd->arg_04;
                cmd = next_raw;
                continue;
            }
            {
                void *g = kEnbRoData_Table_310;
                u8 *warn_once = g;
                if (*warn_once != 0U) {
                    const void *fmt_raw = kEnbRoData_Table_1958;
                    const char *fmt_str = fmt_raw;
                    s32 keep = EnbDebug_AssertPrompt(kEnbStr_EN3_SceneObject_cpp, 0x274, fmt_str);
                    *warn_once = ((u8)keep & 1U);
                }
            }
        }
        cmd++;
    }

    {
        void *g = kEnbRoData_Table_311;
        u8 *warn_once = g;
        if (*warn_once != 0U) {
            const void *fmt_raw = kEnbRoData_Table_1959;
            const char *fmt_str = fmt_raw;
            s32 keep = EnbDebug_AssertPrompt(kEnbStr_EN3_SceneObject_cpp, 0x278, fmt_str, cur_val);
            *warn_once = ((u8)keep & 1U);
        }
    }
    return -1;
}

s32 EnbSceneObj_EvalJudgeExpr(void *judge_raw) {
    EnbSceneObjJudge *judge = judge_raw;
    EnbWorldCore *world = gEnbWorld_ActiveInstance;
    const EnbSceneObjStateDesc *desc = judge->active_entry->descs;
    const void *tbl_v = kEnbRoData_Table_301;
    const u8 *tbl_u8 = tbl_v;
    s32 cur_val;
    s32 next_state;
    EnbSceneObjFilterPair pair;

    if (judge->handler != NULL) {
        judge->handler->vtable->on_eval(judge->handler);
    }

    cur_val = EnbDocCore_GetKeyValueFlagAlt(&world->doc_ptr->core, ((u32)(u16)judge->owner_id) << 16, 0);
    next_state = EnbSceneObj_BindCmdTable(judge, cur_val);
    while (desc->state_id >= 0) {
        if (desc->state_id == next_state) {
            break;
        }
        desc++;
    }
    if (desc->state_id < 0) {
        const void *sent_raw = kEnbRoData_Table_300;
        desc = sent_raw;
        if (*kEnbRoData_Table_304 != 0U) {
            void *g = kEnbRoData_Table_304;
            u8 *warn_once = g;
            const void *fmt_raw = kEnbRoData_Table_1960;
            const char *fmt_str = fmt_raw;
            s32 keep = EnbDebug_AssertPrompt(kEnbStr_EN3_SceneObject_cpp, 0x23F, fmt_str, judge->cur_state, next_state);
            *warn_once = ((u8)keep & 1U);
        }
    }

    judge->cur_state = next_state;
    judge->prev_state = next_state;
    pair.base_val = (s32)(size_t)judge->script_base;
    pair.target_val = pair.base_val + desc->filter_off;
    EnbGhostFilterSlot_SetTarget(judge->filter_slot, &pair);
    EnbGhostFilterSlot_BindHandle(judge->bind_slot);

    if (desc->msg_table_off != 0 && judge->script_base != tbl_u8) {
        const void *msg_raw = judge->script_base + desc->msg_table_off;
        judge->msg_ranges = msg_raw;
    } else {
        const void *fallback_raw = gEnbBss_Buffer_76;
        judge->msg_ranges = fallback_raw;
    }
    return desc->state_id >= 0;
}

void EnbSceneObj_Slot08Noop(void *disp_raw) {
    (void)disp_raw;
}

s32 EnbSceneObj_DispatchMsgRange(void *judge_raw, s32 frame, u32 msg_type) {
    EnbSceneObjJudge *judge = judge_raw;
    if (judge->handler != NULL && judge->msg_ranges != NULL) {
        const EnbSceneObjMsgRange *rng = judge->msg_ranges;
        u32 hi = msg_type >> 16;
        u32 lo = msg_type & 0xFFFFU;
        while (rng->type_hi != 0U) {
            if (rng->type_hi == hi && rng->type_lo == lo &&
                frame >= rng->min_frame && frame <= rng->max_frame) {
                EnbSceneObjFilterPair pair;
                pair.base_val = (s32)(size_t)judge->script_base;
                pair.target_val = pair.base_val + rng->payload_off;
                judge->handler->vtable->on_msg(judge->handler, &pair);
                return 1;
            }
            rng++;
        }
    }
    return Crt_PureVirtualCallTrap(judge_raw, frame, (s32)msg_type, 0, 0);
}

void EnbSceneObjStream_EvalExpr(void *judge_raw, s32 trigger_code) {
    EnbSceneObjJudge *judge = judge_raw;
    if (judge->handler != NULL) {
        const void *scr_raw = judge->script_base;
        const EnbSceneObjStateScript *scr = scr_raw;
        const EnbSceneObjStateEntry *entry = scr->entries;
        if (scr->entries[0].descs != NULL) {
            while (entry->descs != NULL) {
                if (entry->code == 0 || entry->code == trigger_code) {
                    judge->active_entry = entry;
                    goto eval_ready;
                }
                entry++;
            }
        }
        {
            const void *def_raw = kEnbRoData_Table_302;
            judge->active_entry = def_raw;
        }
    eval_ready:
        EnbSceneObj_EvalJudgeExpr(judge);
    }
}
