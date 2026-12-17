#include "actor/ghost_scene_slots.h"

/* Upstream ee_sdk.h declares SDK/CRT helpers with empty () parameter lists. */
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

static const EnbGhostClipEntry s_default_ghost_clip = { -1, 0, 0, { 0 } };

static void assert_flag_u8(u32 *table_word, s32 line, const void *fmt_table, const char *ctx_name, s32 arg_val) {
    if ((*table_word & 0xFFU) != 0U) {
        const char *fmt = fmt_table;
        s32 keep = EnbDebug_AssertPrompt(kEnbStr_EN3_SceneObject_cpp, line, fmt, ctx_name, arg_val);
        *table_word = (*table_word & ~0xFFU) | (((keep & 0xFF) == 1) ? 1U : 0U);
    }
}

/* 0x001B2070 */
void EnbGhostActor_StepAnimState(void *actor_raw, f32 dt) {
    EnbGhostActorWork *actor = actor_raw;
    if (actor->owner_c8 == NULL) {
        return;
    }

    EnbGhostFilterSlot_Apply(actor->ctrl_a, actor->ctrl_b, dt);
    if (actor->next_state_0c == actor->cur_state_08) {
        EnbGhostFilterSlot_Apply(actor->ctrl_b, actor->ctrl_b, 60.0f * dt);
        return;
    }

    actor->owner_c8->vtable->on_state_change(actor->owner_c8);
    {
        const EnbGhostClipEntry *found = &s_default_ghost_clip;
        if (actor->slot_link.active_entry != NULL && actor->slot_link.bank_base != kEnbRoData_Table_301) {
            const EnbGhostSlotEntryRaw *slot_entry = actor->slot_link.active_entry;
            if (slot_entry->header_or_buf != 0U) {
                const u8 *bank_bytes = actor->slot_link.bank_base;
                const void *clips_ptr = bank_bytes + slot_entry->header_or_buf;
                const EnbGhostClipEntry *clips = clips_ptr;
                s32 idx = 0;
                while (clips[idx].clip_id >= 0) {
                    if (clips[idx].clip_id == actor->next_state_0c) {
                        found = &clips[idx];
                        break;
                    }
                    idx += 1;
                }
            }
        }

        if (found->clip_id < 0 && (kEnbRoData_Table_304[0] & 0xFFU) != 0U) {
            const void *fmt_ptr = kEnbRoData_Table_1960;
            const char *fmt = fmt_ptr;
            s32 keep = EnbDebug_AssertPrompt(
                kEnbStr_EN3_SceneObject_cpp,
                0x23F,
                fmt,
                actor->cur_state_08,
                actor->next_state_0c);
            kEnbRoData_Table_304[0] = (kEnbRoData_Table_304[0] & ~0xFFU) | (((keep & 0xFF) == 1) ? 1U : 0U);
        }

        actor->cur_state_08 = actor->next_state_0c;
        {
            const u8 *bank_bytes = actor->slot_link.bank_base;
            const void *anim_pair[2];
            anim_pair[0] = bank_bytes;
            anim_pair[1] = bank_bytes + found->anim_idx;
            EnbGhostFilterSlot_SetTarget(actor->ctrl_a, anim_pair);
        }
        EnbGhostFilterSlot_BindHandle(actor->ctrl_b);

        if (found->link_flags != 0 && actor->slot_link.bank_base != kEnbRoData_Table_301) {
            const u8 *bank_bytes = actor->slot_link.bank_base;
            actor->active_ptr_cc = bank_bytes + found->link_flags;
        } else {
            actor->active_ptr_cc = gEnbBss_Buffer_76;
        }
    }
}

/* 0x001B2200 */
void EnbGhostFilterBase_Cleanup(void *filter_raw) {
    EnbGhostActorWork *actor = filter_raw;
    EnbGhostFilterSlot_Release(actor->ctrl_a);
    EnbGhostFilterSlot_Release(actor->ctrl_b);
    actor->bank_obj = NULL;
    actor->cur_state_08 = -1;
    actor->next_state_0c = -1;
    actor->owner_c8 = NULL;
}

/* 0x001B2250 */
void EnbGhostActor_BindClipBank(
    void *actor_raw,
    void *bank_obj_raw,
    const void *src_slot_raw,
    void *owner_raw) {
    EnbGhostActorWork *actor = actor_raw;
    EnbGhostSceneHostObj *bank_obj = bank_obj_raw;
    const EnbGhostSlotLink *src_slot = src_slot_raw;
    EnbGhostSlotOwner *owner = owner_raw;
    void *bank_data;
    const EnbGhostSlotBankBinary *bank_bin;
    s32 i = 0;

    EnbGhostFilterSlot_Release(actor->ctrl_a);
    EnbGhostFilterSlot_Release(actor->ctrl_b);
    actor->bank_obj = NULL;
    actor->cur_state_08 = -1;
    actor->next_state_0c = -1;
    actor->owner_c8 = NULL;

    bank_data = bank_obj->vtable->get_bank_data(bank_obj);
    actor->bank_obj = bank_data;
    EnbGhostFilterSlot_Reset(actor->ctrl_a);
    EnbGhostFilterSlot_Reset(actor->ctrl_b);

    actor->owner_c8 = owner;
    actor->slot_link.bank_base = kEnbRoData_Table_301;
    actor->slot_link.active_entry = kEnbRoData_Table_302;
    {
        void *src_header = NULL;
        CRT__memcpy(&src_header, &src_slot->active_entry, sizeof(src_header));
        EnbGhostSlot_BindBankHeader(&actor->slot_link, src_header);
    }

    if (actor->slot_link.bank_base == kEnbRoData_Table_301) {
        actor->slot_link.active_entry = kEnbRoData_Table_302;
        return;
    }

    bank_bin = actor->slot_link.bank_base;
    while (bank_bin->entries[i].header_or_buf != 0U) {
        if (bank_bin->entries[i].slot_mode == 0) {
            actor->slot_link.active_entry = &bank_bin->entries[i];
            EnbSceneObj_EvalJudgeExpr(actor);
            return;
        }
        i += 1;
    }
    actor->slot_link.active_entry = kEnbRoData_Table_302;
}

/* 0x001B2380 */
const char *EnbGhostActor_GetTypeLabel(void) {
    return kEnbStr_Text_25;
}

/* 0x001B2390 */
void EnbGhostSlot_ResetLink(void *slot_raw) {
    EnbGhostSlotLink *slot = slot_raw;
    slot->bank_base = kEnbRoData_Table_301;
    slot->active_entry = kEnbRoData_Table_302;
}

/* 0x001B23B0 */
void EnbGhostSlot_BindBankHeader(EnbGhostSlotLink *slot, void *bank_raw) {
    EnbGhostSlotBankBinary *bank = bank_raw;
    if (bank_raw == NULL) {
        slot->bank_base = kEnbRoData_Table_301;
        slot->active_entry = kEnbRoData_Table_302;
        return;
    }

    /* Keep 32-bit offsets inside EnbGhostSlotEntryRaw intact on 64-bit hosts. */
    if (bank->initialized_flag == 0U) {
        bank->initialized_flag = 1U;
    }
    slot->bank_base = bank;
    slot->active_entry = bank->entries;
}

/* 0x001B2480 */
void EnbGhostFilterSlot_Cleanup(void *slot_raw) {
    EnbGhostSlotLink *slot = slot_raw;
    slot->bank_base = kEnbRoData_Table_301;
    slot->active_entry = kEnbRoData_Table_302;
}

/* 0x001B24A0 */
s32 EnbGhostFilterSlot_ReleaseTarget(EnbGhostFilterSlot *slot) {
    EnbRefCountedTarget_Release(&slot->ref_target);
    return 1;
}

/* 0x001B24C0 */
void EnbGhostActorSub_Init(void *actor_raw) {
    EnbGhostActorSubState *state = actor_raw;
    u8 flags = state->flags_08;

    state->ref_ptr = NULL;
    flags = (u8)((flags & 0xFCU) | 0x02U);
    state->flags_08 = flags;
    flags = (u8)((flags & 0xFEU) | 0x01U);
    state->flags_08 = flags;
    flags = (u8)((flags & 0xFBU) | 0x04U);
    state->flags_08 = flags;
    flags = (u8)(flags & 0xF7U);
    state->flags_08 = flags;
}

/* 0x001B2530 */
void EnbGhostScene_ClearPrimaryType(void *scene_raw) {
    EnbGhostSceneCtrl *ctrl = scene_raw;
    EnbTypeId_ResetSlot(&ctrl->type_id_0c);
}

/* 0x001B2540 */
void EnbGhostActor_BindDefaultSlot(EnbGhostSceneCtrl *ctrl) {
    EnbGhostSceneHostObj *host = ctrl->vtable->get_scene_host(ctrl);
    if (host != NULL) {
        EnbSceneObj_SyncKeyframeTimers(host, 1);
        host->vtable->post_msg(host, 0x4E20, 0x004E0002U, NULL, NULL);
    }
}

/* 0x001B25B0 */
void EnbGhostActor_ResetSlotState(EnbGhostSceneCtrl *ctrl) {
    EnbGhostSceneHostObj *host = ctrl->vtable->get_scene_host(ctrl);
    if (host != NULL) {
        (void)host->vtable->get_bank_data(host);
    }
}

/* 0x001B2600 */
void EnbGhostActor_NoOpSlot(void) {
}

/* 0x001B2610 */
s32 EnbGhostSceneCtrl_HandleMessage(EnbGhostSceneCtrl *ctrl, const s32 *msg_hdr, void *msg_data) {
    EnbGhostSceneHostObj *host;
    void *slot_entry;
    void *entity;

    if (msg_hdr == NULL) {
        if ((kEnbRoData_Table_295[0] & 0xFFU) != 0U) {
            s32 keep = EnbDebug_AssertPrompt(kEnbStr_EN3_SceneObject_cpp, 0xB1, kEnbStr_OnMsg_ObjGlue_pParam_0);
            kEnbRoData_Table_295[0] = (kEnbRoData_Table_295[0] & ~0xFFU) | (((keep & 0xFF) == 1) ? 1U : 0U);
        }
        return 0;
    }

    host = ctrl->vtable->get_scene_host(ctrl);
    if (host == NULL) {
        slot_entry = NULL;
    } else if (msg_hdr[2] != 0) {
        slot_entry = host->vtable->lookup_slot_b(host, msg_hdr[1]);
    } else {
        slot_entry = host->vtable->lookup_slot_a(host, msg_hdr[1]);
    }

    if (slot_entry == NULL) {
        assert_flag_u8(&kEnbRoData_Table_296[0], 0xC5, kEnbRoData_Table_1961, ctrl->vtable->get_name(ctrl), msg_hdr[1]);
        return 0;
    }

    entity = EnbWorld_FindEntityById(gEnbWorld_ActiveInstance, msg_hdr[0]);
    if (entity == NULL) {
        assert_flag_u8(&kEnbRoData_Table_297[0], 0xCE, kEnbRoData_Table_1962, ctrl->vtable->get_name(ctrl), msg_hdr[0]);
        return 0;
    }

    {
        EnbGhostActorWork *target_actor = entity;
        EnbGhostSceneHostObj *target_host = target_actor->vtable->get_owner_scene(target_actor);
        if (target_host != NULL) {
            (void)target_host->vtable->get_bank_data(target_host);
            (void)msg_data;
            return 1;
        }
    }

    assert_flag_u8(&kEnbRoData_Table_298[0], 0xDA, kEnbRoData_Table_1963, ctrl->vtable->get_name(ctrl), msg_hdr[0]);
    return 0;
}

/* 0x001B28D0 */
s32 EnbGhostSceneCtrl_ResolveStandPos(EnbGhostSceneCtrl *ctrl, s32 pos_arg) {
    EnbGhostSceneState *scene = ctrl->scene_10;
    if (scene == NULL) {
        return 0;
    }

    if (pos_arg < 0) {
        EnbGhostSceneHostObj *host = ctrl->vtable->get_scene_host(ctrl);
        const EnbGhostStandPosHost *stand_host = host->vtable->get_stand_host(host);
        EnbVec4f pos_vec;
        EnbVec4f extra_vec;

        if (stand_host == NULL) {
            return 0;
        }
        pos_vec.x = stand_host->pos_1570.x;
        pos_vec.y = stand_host->pos_1570.y;
        pos_vec.z = stand_host->pos_1570.z;
        pos_vec.w = 1.0f;
        extra_vec.x = 0.0f;
        extra_vec.y = 0.0f;
        extra_vec.z = 0.0f;
        extra_vec.w = 1.0f;
        (void)extra_vec;
        ctrl->vtable->on_stand_resolved(ctrl, &pos_vec);
        return 1;
    }

    {
        void *env_group = EnbMapEnvLayerA_GetEnvGroup(&scene->env_layer_a, 0);
        void *stand_pos;
        if (env_group == NULL) {
            return 0;
        }
        stand_pos = EnbSceneLayout_FindStandPosById(env_group, pos_arg);
        if (stand_pos == NULL) {
            return 0;
        }
        ctrl->vtable->on_stand_resolved(ctrl, stand_pos);
        return 1;
    }
}

/* 0x001B2A60 */
void EnbGhostActor_StepSlot20(void *actor_raw) {
    EnbGhostSceneCtrl *ctrl = actor_raw;
    EnbRefCountedTarget_Release(&ctrl->ref_14);
    if (EnbTypeId_IsDefaultSentinel(ctrl->type_id_0c) == 0) {
        EnbTypeId_Release(ctrl->type_id_0c);
        ctrl->type_id_0c = EnbTypeId_GetDefault();
    }
}

/* 0x001B2AB0 */
void EnbGhostActor_StepSlot19(void *actor_raw, void *render_ctx) {
    EnbGhostSceneCtrl *ctrl = actor_raw;
    EnbGhostSceneHostObj *host = ctrl->vtable->get_scene_host(ctrl);
    if (host != NULL) {
        host->vtable->step_render(host, render_ctx);
    }
}
