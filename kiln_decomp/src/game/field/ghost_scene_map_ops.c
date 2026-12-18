#include "field/ghost_scene_map_ops.h"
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

extern void EnbMapObjActor_SubmitModel(void *actor_raw, void *render_ctx);
extern void EnbGhostSubObj_UpdateDt(void *sub_obj_raw, f32 dt);

/* 0x001F0040 */
void *EnbGhostSceneMap_FindObjTexture(void *obj_raw, u8 slot_mode) {
    EnbGhostSceneMapObj *self = (EnbGhostSceneMapObj *)obj_raw;
    const EnbGhostSceneObjMeta *meta = self->meta_18;
    s32 tex_id;
    s32 key_offset;
    const EnbGhostWorldDocAccessor *world;
    void *found_tex = NULL;

    if (slot_mode == 1U) {
        tex_id = meta->tex_id_alt;
    } else {
        tex_id = meta->tex_id;
    }

    world = (const EnbGhostWorldDocAccessor *)gEnbWorld_ActiveInstance;
    key_offset = EnbDocCore_GetKeyValueFlagAlt(
        &world->doc_holder->core_anchor,
        ((u32)meta->group_id << 16) | 2U,
        0);
    tex_id += key_offset;

    if (self->meta_18 != NULL && tex_id != 0 && self->layer_10 != NULL) {
        found_tex = EnbMapEnvLayerA_FindTextureById(&self->layer_10->tex_layer_anchor, tex_id);
        if (found_tex == NULL && (s32)gEnbScene_ActiveDataLoader->loader_buf_970.size > 0) {
            const void *entry_out = NULL;
            EnbResourceDirectory_Lookup(
                &entry_out,
                (const EnbResourceDirectory *)gEnbScene_ActiveDataLoader->loader_buf_970.data,
                tex_id);
            found_tex = (void *)entry_out;
        }
    }

    return found_tex;
}

/* 0x001F0130 */
s32 EnbGhostSceneMap_DispatchPrimary(void *obj_raw, s32 op_a, s32 op_b, s32 op_c, s32 op_d) {
    EnbGhostSceneMapObj *self = (EnbGhostSceneMapObj *)obj_raw;
    EnbGhostSceneChildObj *child = self->child_1C;

    if (child != NULL && child->vtable->slot_10(child) != 0) {
        return 1;
    }
    return Crt_PureVirtualCallTrap(obj_raw, op_a, op_b, op_c, op_d);
}

/* 0x001F01C0 */
void EnbGhostSceneMap_ApplyMetaOrFallback(void *obj_raw, void *target_raw) {
    EnbGhostSceneMapObj *self = (EnbGhostSceneMapObj *)obj_raw;
    EnbGhostSceneTargetObj *target = (EnbGhostSceneTargetObj *)target_raw;

    if (self->meta_18->flags_00 == 0) {
        target->vtable->slot_10(target, self);
    } else {
        target->vtable->slot_0C(target, self);
    }
}

/* 0x001F0220 */
void EnbGhostSceneMap_UpdateObj(void *obj_raw, f32 dt) {
    EnbGhostSceneMapObj *self = (EnbGhostSceneMapObj *)obj_raw;
    EnbGhostSoundRefProbe ref_probe;

    self->child_1C->vtable->slot_6C(self->child_1C);

    if (self->parent_mtx_110 != NULL) {
        EnbMat44 mul_mtx;
        EnbMat44 copy_mtx;
        EnbVu0_MulMatrices(&mul_mtx, self->parent_mtx_110, &self->local_mtx_90);
        sceVu0CopyMatrix(&copy_mtx, &mul_mtx);
        sceVu0CopyMatrix(&self->world_mtx_D0, &copy_mtx);
    } else {
        sceVu0CopyMatrix(&self->world_mtx_D0, &self->local_mtx_90);
    }

    ref_probe.table_ptr = gEnbData_Table_272;
    ref_probe.model_obj = self->child_1C;

    if (self->sound_slot_74.active_flag != 0U && self->sound_slot_74.timer >= 0.0f) {
        f32 dt_frames = 60.0f * dt;
        EnbGhostSoundEvalCursor cursor;
        EnbGhostSound_QueryKeyframes(&cursor, &self->sound_slot_74, self->sound_slot_74.mode, dt_frames);
        while (cursor.cur_node != NULL && cursor.cur_node != cursor.end_node) {
            EnbGhostSound_SyncRefTimer(&ref_probe, &self->sound_slot_74.mode);
            if (self->sound_slot_74.timer < 0.0f) {
                break;
            }
            {
                EnbGhostSoundKeyNode *cur_key = cursor.cur_node;
                u8 prev_val = cur_key->value;
                EnbGhostSoundKeyNode *next_key = (EnbGhostSoundKeyNode *)((u8 *)cur_key + cur_key->stride);
                cursor.cur_node = next_key;
                cursor.changed_flag = (u8)(prev_val != next_key->value);
            }
        }

        if (cursor.changed_flag != 0U) {
            self->sound_slot_74.timer = (self->sound_slot_74.loop_flag != 0U) ? 0.0f : -1.0f;
        } else {
            self->sound_slot_74.timer += dt_frames;
        }
    }

    if (self->sub_obj_70 != NULL) {
        EnbGhostSubObj_UpdateDt(self->sub_obj_70, dt);
    }

    EnbMi3Player_UpdateAll(&self->mi3_player_54, 60.0f * dt);
    EnbMapObjCtrl_UpdateWorldPose(self);
}

/* 0x001F0530 */
void *EnbGhostSceneObjSub_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostSceneObjSub *self = (EnbGhostSceneObjSub *)self_raw;

    if (self != NULL) {
        self->vtable = gEnbData_Table_390;
        if (self->owned_E8 != NULL) {
            self->owned_E8->vtable->destroy(self->owned_E8, 1);
        }
        self->owned_E8 = NULL;
        self->vtable = kEnbGhostSceneObjBase_Vtable;
        EnbOwnedMemBuf_Destroy(&self->membuf_D8, -1);
        EnbGhostFilterObj_Destroy(self->filter_08, -1);
        EnbDocument_DestroyBase(self, 0);
    }

    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(self);
    }

    return self;
}

/* 0x001F09B0 */
const void *EnbGhostSceneObjSub_GetTypeInfo(void *self_raw) {
    (void)self_raw;
    return kEnbRoData_Table_2273;
}

/* 0x001F09C0 */
void EnbGhostSceneObjRoot_SubThunkA(void *sub_raw, void *render_ctx) {
    EnbMapObjActor_SubmitModel((u8 *)sub_raw - 4, render_ctx);
}

/* 0x001F09D0 */
void *EnbGhostSceneObjRoot_SubDestroyThunk(void *sub_raw, s16 delete_flag) {
    return EnbGhostSceneObjRoot_Destroy((u8 *)sub_raw - 4, delete_flag);
}
