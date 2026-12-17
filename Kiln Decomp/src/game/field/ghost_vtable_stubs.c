#include "types/all_types.h"
#include "globals.h"
#include "game_protos.h"
#include "actor/mi3_player.h"
#include "boot/memory_arena_core.h"
#include "core/task_hooks_thunks.h"
#include "field/ghost_actor.h"
#include "field/ghost_manipulator.h"
#include "field/ghost_vtable_stubs.h"
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

static void *EnbGhostStub_ResetVtableAndFree(void *self_raw, const void *base_vtable, s16 delete_flag) {
    if (self_raw != NULL) {
        EnbGhostObj *obj = self_raw;
        obj->vtable = base_vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(self_raw);
        }
    }
    return self_raw;
}

static void EnbGhostStub_FreeInArenaSlot0(void *ptr) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, &gEnbGhost_ArenaAtexitNode);
        gEnbMemoryArena_Initialized = 1U;
    }
    EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, ptr);
}

void *EnbGhostActor_DestroyArrayNode(void *self_raw, s16 delete_flag) {
    if (self_raw != NULL && delete_flag > 0) {
        EnbMemoryArena_DeleteArray(self_raw);
    }
    return self_raw;
}

s32 EnbGhostActor_InitFromTableAndConfig(
    void *actor_raw,
    s32 ghost_id,
    const void *name_raw,
    const void *config_raw) {
    const char *name_str = name_raw;
    const EnbGhostSetupConfig *config = config_raw;
    EnbGhostManipActor *actor = actor_raw;

    if (actor->model_obj != NULL) {
        const EnbGhostObj *model_obj = actor->model_obj;
        model_obj->vtable->destroy(actor->model_obj, 1);
    }
    if (actor->vmd_ctrl != NULL) {
        const EnbGhostObj *vmd_obj = actor->vmd_ctrl;
        vmd_obj->vtable->destroy(actor->vmd_ctrl, 1);
    }

    actor->vmd_ctrl = NULL;
    actor->model_obj = NULL;
    actor->speed_scale = 1.0f;

    if (name_str != NULL) {
        CRT__strncpy(actor->name_str, name_str, 0x1FU);
        char *term = Crt_InternalHelper_091(actor->name_str, 0x1FU);
        *term = '\0';
    } else {
        char *term = Crt_InternalHelper_091(actor->name_str, 0);
        *term = '\0';
    }

    if (ghost_id == 0) {
        actor->ghost_id = 0xC8;
        actor->route_tbl = EnbGhostRouteTable_FindByName(gEnbScene_ActiveDataLoader, name_str);
    } else {
        actor->ghost_id = ghost_id;
        const void *found = EnbItemTable_FindEntry(gEnbScene_ActiveDataLoader, ghost_id);
        actor->route_tbl = found;
    }

    actor->event_a = &actor->route_tbl->event_a_entry;
    actor->event_b = &actor->route_tbl->event_b_entry;

    void *vmd_mem = EnbMemoryArena_OpNewArray(0x470U, kEnbStr_CGhostModel);
    if (vmd_mem != NULL) {
        EnbGhostVmdCtrl_Construct(vmd_mem);
    }
    actor->vmd_ctrl = vmd_mem;

    if (EnbGhostVmdCtrl_InitWithConfig(actor->vmd_ctrl, config) == 0) {
        return 0;
    }

    EnbGhostVmdInitCtrl *vmd_init = actor->vmd_ctrl;
    if (vmd_init->item_count > 0) {
        EnbMi3Obj *node_0 = vmd_init->root_node_1c;
        node_0->pos.x = 0.0f;
        node_0->pos.y = 0.0f;
        node_0->pos.z = 0.0f;
        node_0->pos_w = 1.0f;
        node_0->rot.x = 0.0f;
        node_0->rot.y = 0.0f;
        node_0->rot.z = 0.0f;
        node_0->scale.x = 1.0f;
        node_0->scale.y = 1.0f;
        node_0->scale.z = 1.0f;
        node_0->scale_w = 1.0f;
        EnbMi3Obj_UpdateLocalMatrix(node_0);
        vmd_init->root_node_1c->flags |= 4U;
    }

    EnbVmdCtrl_TriggerAction(actor->vmd_ctrl, 0);
    sceVu0UnitMatrix(&actor->probe_mtx);
    actor->dirty_flag = 0U;
    EnbGhostVmdCtrl_UpdateWorldPose(actor->vmd_ctrl, &actor->probe_mtx);
    EnbGhostSoundArray_BindFromConfig(&actor->sound_slots, 2, config->sound_cfg);

    if (vmd_init->item_count > 0) {
        EnbGhostRenderHook_SetRange(
            &actor->range_hook,
            EnbPtr_AdvanceBytes(vmd_init->sub_node_08, 0x30),
            actor->event_a->radius,
            actor->event_a->half_height);
    } else {
        EnbGhostRenderHook_SetRange(
            &actor->range_hook,
            &actor->probe_mtx.m[3][0],
            actor->event_a->radius,
            actor->event_a->half_height);
    }

    void *manip_mem = EnbMemoryArena_OpNewArray(0x154U, kEnbStr_GhostManipulator);
    if (manip_mem != NULL) {
        EnbGhostManipModel_Construct(manip_mem, actor_raw);
    }
    actor->model_obj = manip_mem;
    EnbGhostManipModel_SetupCollider(actor->model_obj);

    if (ghost_id == 0) {
        const EnbGhostSlot18Target *target = actor->model_obj;
        target->vtable->slot_1c(actor->model_obj, 0);
    }
    return 1;
}

void EnbGhostActor_SetSubFlagBit1(void *sub_obj_raw, s32 enabled) {
    const EnbGhostSubFlagHolder *sub_obj = sub_obj_raw;
    EnbGhostManipActor *actor = sub_obj->owner;
    actor->flags = (actor->flags & 0xFFFFFFFDU) | (((u32)enabled & 1U) << 1U);
}

const void *EnbGhostActor_GetManipMetaTable(void) {
    return kEnbRoData_Table_1505;
}

void *EnbGhostSceneSubB_Destroy(void *self_raw, s16 delete_flag) {
    return EnbGhostStub_ResetVtableAndFree(self_raw, kEnbMapGridSlot_Vtable, delete_flag);
}

void *EnbGhostSceneSubA_Destroy(void *self_raw, s16 delete_flag) {
    if (self_raw != NULL) {
        EnbGhostSceneSubAObj *obj = self_raw;
        obj->vtable = kEnbGhostSceneSubA_Vtable;
        obj->count = 0U;
        obj->sub_vtable = kEnbMapGridSlot_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(self_raw);
        }
    }
    return self_raw;
}

void *EnbGhostSoundSlotNode_Destroy(void *self_raw, s16 delete_flag) {
    if (self_raw != NULL) {
        EnbGhostSoundSlotEntry *entry = self_raw;
        entry->vtable = kEnbGhostSoundSlot_Vtable;
        entry->player.vtable = &kEnbGhostSoundSlotBase_Vtable;
        EnbMi3Player_Release(&entry->player);
        entry->player.vtable = &kEnbMiBase_Vtable;

        if (entry->ref_handle.owned_flag != 0U) {
            if (entry->ref_handle.buf_ptr != NULL) {
                EnbMemoryArena_Delete(EnbPtr_AdvanceBytes(entry->ref_handle.buf_ptr, -0x10));
            }
            entry->ref_handle.owned_flag = 0U;
        }
        entry->ref_handle.buf_ptr = NULL;
        entry->ref_handle.end_ptr = NULL;
        entry->vtable = &kEnbMiBase_Vtable;

        if (delete_flag > 0) {
            EnbGhostStub_FreeInArenaSlot0(self_raw);
        }
    }
    return self_raw;
}

void *EnbGhostVmdRigSubB_Destroy(void *self_raw, s16 delete_flag) {
    return EnbGhostStub_ResetVtableAndFree(self_raw, kEnbDrawBase_Vtable, delete_flag);
}

void *EnbGhostVmdRigSubA_Destroy(void *self_raw, s16 delete_flag) {
    return EnbGhostStub_ResetVtableAndFree(self_raw, kEnbDrawBase_Vtable, delete_flag);
}

void EnbGhostSoundRefHandle_Assign(void *self_raw, void *ref_buf) {
    EnbGhostSoundRefHandle *handle = self_raw;
    handle->vtable->clear(self_raw);
    if (ref_buf != NULL) {
        handle->buf_ptr = ref_buf;
        handle->end_ptr = EnbPtr_AdvanceBytes(ref_buf, 0x10);
    }
}

void EnbGhostSoundRefHandle_Reset(void *self_raw) {
    EnbGhostSoundRefHandle *handle = self_raw;
    handle->vtable->release(self_raw);
    handle->buf_ptr = NULL;
    handle->end_ptr = NULL;
}

void EnbGhostSoundSlotNode_Configure(void *self_raw, u8 mode, u8 loop_flag) {
    EnbGhostSoundSlot *slot = self_raw;
    slot->timer = 0.0f;
    slot->mode = mode;
    slot->loop_flag = loop_flag;
}

void EnbGhostSoundSlotNode_Invalidate(void *self_raw) {
    EnbGhostSoundSlot *slot = self_raw;
    slot->timer = -1.0f;
    slot->mode = 0xFFU;
    slot->loop_flag = 0U;
}

void *EnbGhostTrackNodeEx_Destroy(void *self_raw, s16 delete_flag) {
    return EnbGhostStub_ResetVtableAndFree(self_raw, kEnbGhostTrackNode_Vtable, delete_flag);
}

void *EnbGhostPtrArrayBase_Destroy(void *self_raw, s16 delete_flag) {
    return EnbGhostStub_ResetVtableAndFree(self_raw, &kEnbGhostPtrArrayBase_Vtable, delete_flag);
}

void *EnbGhostPtrArraySub_Destroy(void *self_raw, s16 delete_flag) {
    return EnbGhostStub_ResetVtableAndFree(self_raw, &kEnbGhostPtrArrayBase_Vtable, delete_flag);
}

s32 EnbGhostActor_Slot07Zero(void) {
    return 0;
}

s32 EnbGhostActor_ForwardSlot18(void *arg_raw, void *target_raw) {
    const EnbGhostSlot18Target *target = target_raw;
    return target->vtable->slot_18(target_raw, arg_raw);
}

s32 EnbGhostActor_Slot12One(void) {
    return 1;
}

s32 EnbGhostActor_Slot04Zero(void) {
    return 0;
}

s32 EnbGhostActor_Slot10Zero(void) {
    return 0;
}

void EnbGhostVmdRigSubB_InvokeCallback(void *self_raw) {
    EnbGhostPtmfHolder *holder = self_raw;
    if (holder->cb_target != NULL) {
        CRT____ptmf_scall(holder->cb_target, &holder->callback);
    }
}

void *EnbGhostU32Array_EraseAt(void *arr_raw, s32 index) {
    EnbGhostU32Array *arr = arr_raw;
    if (arr->count <= 0) {
        return &arr->items[arr->count];
    }
    arr->count -= 1;
    s32 i;
    for (i = index; i < arr->count; i++) {
        arr->items[i] = arr->items[i + 1];
    }
    return &arr->items[index];
}

u8 *EnbGhostU8Array_EraseAt(void *arr_raw, s32 index) {
    EnbGhostU8Array *arr = arr_raw;
    if (arr->count <= 0) {
        return &arr->items[arr->count];
    }
    arr->count -= 1;
    s32 i;
    for (i = index; i < arr->count; i++) {
        arr->items[i] = arr->items[i + 1];
    }
    return &arr->items[index];
}

s32 EnbGhostU32Buf_Append(void *buf_raw, void *value) {
    EnbGhostU32Buf *buf = buf_raw;
    buf->items[buf->count] = value;
    buf->count += 1;
    return 1;
}

void EnbGhostTransformRelay_Apply(void *relay_raw, void *target_raw) {
    EnbGhostTransformRelay *relay = relay_raw;
    EnbGhostRelayTarget *target = target_raw;
    f32 offset_z = relay->offset_z;
    EnbMat44 mtx_a;
    EnbMat44 mtx_b;

    sceVu0UnitMatrix(&mtx_a);
    mtx_a.m[3][0] = 0.0f;
    mtx_a.m[3][1] = 0.0f;
    mtx_a.m[3][2] = -offset_z;
    mtx_a.m[3][3] = 1.0f;
    mtx_a.m[0][2] *= -1.0f;
    mtx_a.m[1][2] *= -1.0f;
    mtx_a.m[2][2] *= -1.0f;
    mtx_a.m[3][2] *= -1.0f;

    sceVu0UnitMatrix(&mtx_b);
    mtx_b.m[3][0] = 0.0f;
    mtx_b.m[3][1] = 0.0f;
    mtx_b.m[3][2] = offset_z;
    mtx_b.m[3][3] = 1.0f;

    sceVu0MulMatrix(&mtx_a, &mtx_b, &mtx_a);
    target->sub_480->mtx_ptr = &mtx_a;

    if (relay->cb_target != NULL) {
        CRT____ptmf_scall(relay->cb_target, target_raw, &relay->callback);
    }
}

void EnbGhostActorSub_EnterExitScopeThunk(void *sub_raw) {
    (void)sub_raw;
    EnbGhostActor_EnterExitProfileScope();
}

void *EnbGhostScriptSlot_DestroySubThunk(void *sub_raw, s16 delete_flag) {
    return EnbGhostScriptSlot_Destroy(EnbPtr_AdvanceBytes(sub_raw, -4), delete_flag);
}

void *EnbGhostRenderHookBase_DestroySubThunk(void *sub_raw, s16 delete_flag) {
    return EnbGhostRenderHookBase_Destroy(EnbPtr_AdvanceBytes(sub_raw, -4), delete_flag);
}
