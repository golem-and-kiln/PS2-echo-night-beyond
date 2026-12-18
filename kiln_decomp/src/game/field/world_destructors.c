#include "field/world_destructors.h"

#include "game_protos.h"
#include "globals.h"
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

static void enb_world_ensure_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, &EnbMemoryArena_Destroy, &gEnbWorld_ArenaAtexitNode);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void enb_world_free_arena_slot(u8 slot, void *ptr) {
    enb_world_ensure_arena();
    EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, slot, ptr);
}

static void enb_array_storage_free_raw(EnbArrayStorage *storage) {
    if (storage->owned != 0U) {
        EnbMemoryArena_Delete(storage->data);
        storage->owned = 0U;
    }
    storage->data = NULL;
    storage->capacity = 0;
}

static void enb_array_storage_free_with_hdr(EnbArrayStorage *storage) {
    if (storage->owned != 0U) {
        if (storage->data != NULL) {
            EnbNewArrayHeader *hdr = storage->data;
            EnbMemoryArena_Delete(hdr - 1);
        }
        storage->owned = 0U;
    }
    storage->data = NULL;
    storage->capacity = 0;
}

static void enb_array_storage_clear_raw(EnbArrayStorage *storage) {
    enb_array_storage_free_raw(storage);
    enb_array_storage_free_raw(storage);
}

static void enb_array_storage_clear_with_hdr(EnbArrayStorage *storage) {
    enb_array_storage_free_with_hdr(storage);
    enb_array_storage_free_with_hdr(storage);
}

static void enb_scene_data_loader_teardown(EnbSceneDataLoader *loader) {
    loader->base_vtable = &kEnbSceneDataLoader_BaseVtable;
    loader->base_vtable->cleanup(&loader->base_vtable);
    EnbSceneStreamSlot_Destroy(loader->stream_slots[7], -1);
    EnbSceneStreamSlotAlt1_Destroy(loader->stream_slots[6], -1);
    EnbSceneStreamSlotAlt2_Destroy(loader->stream_slots[5], -1);
    EnbSceneStreamSlotAlt3_Destroy(loader->stream_slots[4], -1);
    EnbSceneStreamSlotAlt4_Destroy(loader->stream_slots[3], -1);
    EnbVmdObject_Destroy(loader->stream_slots[2], -1);
    EnbSceneStreamSlotAlt6_Destroy(loader->stream_slots[1], -1);
    EnbVmdObject_Destroy(loader->stream_slots[0], -1);
    EnbSceneTable7c_Destroy(loader->sub_table_7c, -1);
    EnbSceneArchive4c_Destroy(loader->sub_archive_4c, -1);
    EnbOwnedMemBuf_Destroy(&loader->base_buf_38, -1);
    EnbOwnedMemBuf_Destroy(&loader->base_buf_28, -1);
    EnbOwnedMemBuf_Destroy(&loader->base_buf_18, -1);
    EnbOwnedMemBuf_Destroy(&loader->base_buf_08, -1);
    EnbOwnedMemBuf_Destroy(&loader->base_vtable, -1);
    EnbMi3Obj_BaseDestroy(&loader->base_vtable, 0);
}

static void enb_ghost_ui_tail_teardown(void *ui_slot, void *ui_elem, void *ui_node_a,
                                       void *ui_node_b, void *ui_ptr, void *trail_node) {
    EnbGhostTrailNode_Cleanup(trail_node);
    EnbArrayStoragePtr_DestroyFree(ui_ptr, -1);
    EnbUiPtrSlot_Destroy(ui_node_b, -1);
    EnbUiNodeSlot_Destroy(ui_node_a, -1);
    EnbUiNodeSlot_Destroy(ui_elem, -1);
    EnbUiElementSlot_Destroy(ui_slot, -1);
    EnbGhostUiSlot_Destroy(ui_slot, 0);
}

/* 0x00171AA0 */
void *EnbWorld_Destroy(void *self_raw, s16 delete_flag) {
    EnbWorld *world = self_raw;

    if (world == NULL) {
        return NULL;
    }

    world->vtable = kEnbWorld_Vtable;
    world->reverb_ctrl.vtable = kEnbReverbController_Vtable;

    EnbWorldSceneRef_Cleanup(&world->scene_ref_vtable_238c);
    EnbAudioReverbSub_Cleanup(world->reverb_ctrl.reverb_sub);

    {
        EnbSceneInstance **scenes = world->scene_array.data;
        s32 i;
        for (i = 0; i < world->scene_array.capacity; i++) {
            EnbWorldSceneMgr_Unregister(&world->vmd_ctrl_array_2220, scenes[i]);
            if (scenes[i] != NULL) {
                void *scene_raw = scenes[i];
                EnbManifestHandlerObj *scene_obj = scene_raw;
                scene_obj->vtable->destroy(scene_obj, 1);
            }
        }
    }

    world->scene_array.capacity = 0;
    if (world->active_scene_ptr != NULL) {
        world->active_scene_ptr->vtable->destroy(world->active_scene_ptr, 1);
    }

    EnbGhostStateList_Clear(&world->state_list_vtable_2188);
    EnbWorldSoundChannel_Cleanup(world->sound_chan_2280);
    EnbWorldSceneMgr_Cleanup(&world->vmd_ctrl_array_2220);

    world->scene_array.capacity = 0;
    world->active_scene_ptr = NULL;
    world->world_state = 0U;
    world->grid_state = 0U;

    world->scene_ref_vtable_238c = kEnbWorldSceneSlotA_Vtable;
    EnbWorldSceneRef_Cleanup(&world->scene_ref_vtable_238c);
    world->scene_ref_vtable_238c = kEnbWorldSceneSlotB_Vtable;
    world->ref_state = 0U;
    world->scene_ref_vtable_2394 = kEnbWorldSceneSlotD_Vtable;

    world->sub_vtable_22f4 = kEnbMapGridSet_Vtable;
    world->grid_state = 0U;
    world->sub_vtable_22f8 = kEnbMapGridSlot_Vtable;

    EnbWorldSoundChannel_Cleanup(world->sound_chan_2280);
    EnbAudioEmitterHolder_Destroy(&world->emitter_holder_22d4, -1);
    EnbVoiceBankSlot_Destroy(&world->voice_bank_2290, -1);
    EnbGhostTrailSlot_Destroy(&world->trail_slot_2284, -1);

    if (world->vmd_ctrl_array_2220.owned != 0U) {
        CRT____destroy_new_array3(world->vmd_ctrl_array_2220.data,
                                  &EnbGhostVmdController_Destroy,
                                  &EnbMi3Obj_DeleteThunk,
                                  0);
        world->vmd_ctrl_array_2220.owned = 0U;
    }
    world->vmd_ctrl_array_2220.data = NULL;
    world->vmd_ctrl_array_2220.capacity = 0;

    world->state_list_vtable_2188 = kEnbGhostStateEntry_BaseVtable;
    EnbGhostStateList_Clear(world->state_list_21d0);
    EnbGhostPtrArraySub_Destroy(&world->ghost_state_2198, -1);
    EnbGhostStateEntry_Destroy(&world->state_list_vtable_2188, -1);
    EnbDocument_DestroyBase(&world->state_list_vtable_2188, 0);

    world->scene_array_vtable_2160 = kEnbWorldSceneSlotC_Vtable;

    world->reverb_ctrl.vtable = kEnbGhostRenderUnit_BaseVtable;
    EnbAudioReverbSub_Cleanup(world->track_sub_10);
    world->track_group.vtable = kEnbGhostRenderUnit_SubB_Vtable;
    EnbGhostTrackSlot_Destroy(world->track_slot_20f0, -1);
    EnbGhostRenderUnit_Destroy(&world->render_unit, -1);
    EnbGhostEffectHolder_Destroy(&world->effect_holder, -1);
    EnbGhostModelBind_Destroy(&world->model_bind, -1);
    EnbGhostModelNode_Destroy(&world->model_node, -1);
    EnbWorldTrackGroup_Destroy(&world->track_group, 0);
    EnbWorldTrackSub_Destroy(world->track_sub_10, 0);

    gEnbWorld_ActiveInstance = NULL;
    world->vtable = kEnbBaseSceneObject_AltVtable;

    if (delete_flag > 0) {
        enb_world_free_arena_slot(0U, world);
    }
    return world;
}

/* 0x00171E60 */
void *EnbWorldTrackGroup_Destroy(void *self_raw, s16 delete_flag) {
    EnbWorldTrackGroup *group = self_raw;

    if (group == NULL) {
        return NULL;
    }

    group->vtable = kEnbWorldTrackGroup_Vtable;
    group->track_state = 0U;
    group->sub_vtable = kEnbWorldTrackSubA_Vtable;

    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(group);
    }
    return group;
}

/* 0x00171EE0 */
void *EnbGhostModelNode_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostModelNode *node = self_raw;

    if (node == NULL) {
        return NULL;
    }

    node->vtable = kEnbGhostModelNode_Vtable;
    node->loader.vtable = kEnbGhostModelNode_SubVtable;
    node->sub_vtable_9d0 = kEnbDrawBase_Vtable;

    node->sub_vtable_994 = kEnbGhostSoundSlot_Vtable;
    EnbGhostSoundSlot_Destroy(node->sound_slot_998, -1);
    EnbGhostSoundSub_Destroy(&node->sub_vtable_994, -1);
    EnbMi3Obj_BaseDestroy(&node->sub_vtable_994, 0);

    node->sub_vtable_974 = kEnbSceneLoaderSubObj_Vtable;
    EnbSceneLoaderSubObj_Cleanup(&node->sub_vtable_974);
    node->sub_vtable_974 = &kEnbMiBase_Vtable;

    enb_scene_data_loader_teardown(&node->loader);

    node->loader.vtable = kEnbDrawBase_Vtable;
    node->vtable = kEnbBaseSceneObject_AltVtable;

    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(node);
    }
    return node;
}

/* 0x00172100 */
void *EnbGhostModelBind_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostModelBind *bind = self_raw;

    if (bind == NULL) {
        return NULL;
    }

    bind->vtable = kEnbGhostModelBind_Vtable;
    EnbGhostModelBind_Cleanup(bind);
    bind->sub_vtable = kEnbDrawBase_Vtable;
    bind->vtable = kEnbGhostEffectHolder_BaseVtable;

    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(bind);
    }
    return bind;
}

/* 0x00172190 */
void *EnbGhostEffectHolder_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostEffectHolder *holder = self_raw;

    if (holder == NULL) {
        return NULL;
    }

    holder->vtable = kEnbGhostEffectHolder_Vtable;
    EnbGhostEffectHolder_Cleanup(holder);
    holder->sub_b38 = kEnbBaseSceneObject_AltVtable;

    holder->vtable_b14 = kEnbGhostSoundSubB_Vtable;
    holder->effect_state = 0U;
    holder->vtable_b18 = kEnbMapGridSlot_Vtable;

    EnbGhostSoundSlotNode_Destroy(holder->track_node_2c, -1);
    EnbSceneDataLoader_BaseCleanupDestroy(&holder->effect_table, -1);
    EnbGhostEffectTable_Destroy(&holder->effect_table, -1);

    holder->vtable = kEnbBaseSceneObject_AltVtable;

    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(holder);
    }
    return holder;
}

/* 0x001722C0 */
void *EnbGhostEffectTable_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostEffectTable *table = self_raw;

    if (table == NULL) {
        return NULL;
    }

    table->vtable = kEnbGhostEffectTable_Vtable;
    table->table_state = 0U;
    table->sub_vtable = kEnbMapGridSlot_Vtable;

    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(table);
    }
    return table;
}

/* 0x00172340 */
void *EnbGhostRenderUnit_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostRenderUnit *unit = self_raw;

    if (unit == NULL) {
        return NULL;
    }

    unit->vtable = kEnbGhostRenderUnit_Vtable;
    EnbGhostRenderUnit_Cleanup(unit);

    unit->ui_slot_9b0[0] = 0U;
    enb_ghost_ui_tail_teardown(unit->ui_slot_9b0, unit->ui_elem_9b4, unit->ui_node_9c0,
                               unit->ui_node_9cc, unit->ui_ptr_9d8, unit->trail_node_9e4);

    EnbRefCountedHandle_Release(unit->ref_handle_9ac);

    unit->sub_vtable_984 = kEnbSceneLoaderSubObj_Vtable;
    EnbSceneLoaderSubObj_Cleanup(&unit->sub_vtable_984);
    unit->sub_vtable_984 = &kEnbMiBase_Vtable;

    enb_scene_data_loader_teardown(&unit->loader);

    unit->vtable = kEnbBaseSceneObject_AltVtable;

    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(unit);
    }
    return unit;
}

/* 0x00172550 */
void *EnbGhostStateEntry_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostStateEntry *entry = self_raw;

    if (entry == NULL) {
        return NULL;
    }

    entry->sub_vtable = kEnbGhostSoundSubB_Vtable;
    enb_array_storage_clear_with_hdr(&entry->array_b);
    entry->sub_vtable = kEnbGhostTrackNode_Vtable;

    entry->vtable = &kEnbDynArrayPtr_Vtable;
    enb_array_storage_clear_with_hdr(&entry->array_a);
    entry->vtable = &kEnbArrayStorageName32_Vtable;

    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(entry);
    }
    return entry;
}

/* 0x00172680 */
void *EnbGhostVmdController_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostVmdController *ctrl = self_raw;

    if (ctrl == NULL) {
        return NULL;
    }

    ctrl->vtable = kEnbGhostVmdController_Vtable;
    EnbGhostVmdCtrl_Cleanup(ctrl);
    ctrl->vtable = &kEnbMiBase_Vtable;

    if (delete_flag > 0) {
        enb_world_free_arena_slot(0U, ctrl);
    }
    return ctrl;
}

/* 0x00172740 */
void *EnbGhostTrailSlot_Destroy(void *self_raw, s16 delete_flag) {
    EnbArrayStorage *slot = self_raw;

    if (slot == NULL) {
        return NULL;
    }

    if (slot->owned != 0U) {
        CRT____destroy_new_array(slot->data, &EnbGhostVmdController_Destroy);
        slot->owned = 0U;
    }
    slot->data = NULL;
    slot->capacity = 0;

    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(slot);
    }
    return slot;
}

/* 0x001727C0 */
void *EnbVoiceMemory_Destroy(void *self_raw, s16 delete_flag) {
    EnbVoiceMemory *mem = self_raw;

    const void *vt_mem = kEnbVoiceMemory_Vtable;
    const void *vt_slot4 = kEnbPrintOwnedBufSub_Vtable;
    const void *vt_slot3 = kEnbPrintOwnedBufBase_Vtable;
    const void *vt_link = kEnbSceneLinkCursor_Vtable;

    if (mem == NULL) {
        return NULL;
    }

    mem->base_buf.vtable = vt_mem;
    if (mem->ref_count != 0) {
        if (gEnbVoiceMemory_WarnRefCountOnDestroy != 0U) {
            s32 prompt_ret = EnbDebug_AssertPrompt(kEnbStr_EN3_Voice_h, 0x14,
                                                   kEnbStr_VoiceMemory_RefCount_d, mem->ref_count);
            gEnbVoiceMemory_WarnRefCountOnDestroy = ((prompt_ret & 0xFF) == 1) ? 1U : 0U;
        }
    }

    mem->base_buf.vtable = vt_slot4;
    mem->base_buf.vtable = vt_slot3;
    EnbOwnedMemBuf_Clear(&mem->base_buf);
    mem->base_buf.vtable = vt_link;
    EnbOwnedMemBuf_Clear(&mem->base_buf);

    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(mem);
    }
    return mem;
}

/* 0x001728A0 */
void *EnbVoiceBankSlot_Destroy(void *self_raw, s16 delete_flag) {
    EnbVoiceBankSlot *slot = self_raw;

    if (slot == NULL) {
        return NULL;
    }

    EnbVoiceBankSlot_Cleanup(slot);
    EnbAudioVoiceSlot_Destroy(&slot->sub_slot, -1);
    EnbAudioEmitterNode_Destroy(&slot->emitter_node, -1);

    if (slot->voice_array.owned != 0U) {
        CRT____destroy_new_array(slot->voice_array.data, &EnbVoiceMemory_Destroy);
        slot->voice_array.owned = 0U;
    }
    slot->voice_array.data = NULL;
    slot->voice_array.capacity = 0;

    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(slot);
    }
    return slot;
}

/* 0x00172950 */
void *EnbAudioEmitterNode_Destroy(void *self_raw, s16 delete_flag) {
    EnbAudioEmitterNode *node = self_raw;

    if (node == NULL) {
        return NULL;
    }

    node->vtable = kEnbAudioEmitterNode_Vtable;
    enb_array_storage_clear_with_hdr(&node->entry_array);
    node->vtable = kEnbAudioVoiceSub_Vtable;

    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(node);
    }
    return node;
}

/* 0x00172A20 */
void *EnbAudioVoiceSlot_Destroy(void *self_raw, s16 delete_flag) {
    EnbAudioVoiceSubSlot *slot = self_raw;

    if (slot == NULL) {
        return NULL;
    }

    slot->vtable = kEnbAudioVoiceSlot_Vtable;
    enb_array_storage_free_raw(&slot->entry_array);
    enb_array_storage_free_raw(&slot->entry_array);
    slot->vtable = kEnbAudioEmitterSlot_Vtable;

    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(slot);
    }
    return slot;
}

/* 0x00172AD0 */
void *EnbAudioEmitterHolder_Destroy(void *self_raw, s16 delete_flag) {
    EnbAudioEmitterHolder *holder = self_raw;

    if (holder == NULL) {
        return NULL;
    }

    holder->vtable = kEnbAudioEmitterHolder_Vtable;
    holder->emitter_state = 0U;
    holder->sub_vtable = kEnbMapGridSlot_Vtable;

    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(holder);
    }
    return holder;
}

/* 0x00172B50 */
void *EnbGhostActiveMgr_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostActiveMgr *mgr = self_raw;

    if (mgr == NULL) {
        return NULL;
    }

    mgr->vtable = kEnbGhostActiveMgr_Vtable;
    EnbGhostActiveMgr_Cleanup(&mgr->sub_vtable_14);

    mgr->sub_vtable_14 = kEnbGhostActiveSlot_Vtable;
    EnbGhostActiveSlot_Cleanup(mgr->active_slot_3c);
    EnbStayDataEntry_Destroy(mgr->handle_slot_30, -1);
    EnbSceneVmdHandleSlot_Destroy(&mgr->vmd_handle_array_24, -1);
    EnbAudioChannelEntry_Destroy(&mgr->chan_array_18, -1);
    EnbOwnedMemBufArray_Destroy(&mgr->sub_vtable_14, -1);
    EnbSceneTrailMgr_Destroy(&mgr->sub_vtable_14, 0);

    if (mgr->sfx_array.owned != 0U) {
        CRT____destroy_new_array3(mgr->sfx_array.data,
                                  &EnbSfxEmitter_Destroy,
                                  &EnbGhostLayout_DeleteArrayElemSlot1,
                                  0);
        mgr->sfx_array.owned = 0U;
    }
    mgr->sfx_array.data = NULL;
    mgr->sfx_array.capacity = 0;

    gEnbGhost_ActiveEmitterMgr = NULL;

    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(mgr);
    }
    return mgr;
}

/* 0x00172C50 */
void EnbGhostLayout_DeleteArrayElemSlot1(void *elem_raw) {
    enb_world_free_arena_slot(1U, elem_raw);
}

/* 0x00172CD0 */
void *EnbSfxEmitter_Destroy(void *self_raw, s16 delete_flag) {
    EnbSfxEmitter *emitter = self_raw;

    if (emitter == NULL) {
        return NULL;
    }

    emitter->vtable = kEnbSfxEmitter_Vtable;
    EnbSfxEmitter_Cleanup(emitter);
    if (emitter->ref_count != 0) {
        if (gEnbSfxEmitter_WarnRefCountOnDestroy != 0U) {
            s32 prompt_ret = EnbDebug_AssertPrompt(kEnbStr_EN3_SfxEmitter_h, 0x15,
                                                   kEnbStr_CSfxEmitter_RefCount_d, emitter->ref_count);
            gEnbSfxEmitter_WarnRefCountOnDestroy = ((prompt_ret & 0xFF) == 1) ? 1U : 0U;
        }
    }

    emitter->inner_vtable = kEnbSfxEmitterSlot_Vtable;
    emitter->sub_vtable_08 = kEnbGhostVmdSlotD_Vtable;
    emitter->vtable = kEnbGhostVmdSlotE_Vtable;

    if (delete_flag > 0) {
        enb_world_free_arena_slot(1U, emitter);
    }
    return emitter;
}

/* 0x00172E20 */
void *EnbSceneTrailMgr_Destroy(void *self_raw, s16 delete_flag) {
    if (self_raw != NULL && delete_flag > 0) {
        gEnbWorld_SceneTrailMgr = NULL;
        EnbMemoryArena_DeleteArray(self_raw);
    }
    return self_raw;
}

/* 0x00172E70 */
void *EnbAudioChannelEntry_Destroy(void *self_raw, s16 delete_flag) {
    EnbArrayStorage *entry = self_raw;

    if (entry == NULL) {
        return NULL;
    }

    if (entry->owned != 0U) {
        CRT____destroy_new_array3(entry->data,
                                  &EnbSceneVmdModelSlot_Destroy,
                                  &EnbMi3Obj_DeleteThunk,
                                  0);
        entry->owned = 0U;
    }
    entry->data = NULL;
    entry->capacity = 0;

    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(entry);
    }
    return entry;
}

/* 0x00172EF0 */
void *EnbSceneVmdModelSlot_Destroy(void *self_raw, s16 delete_flag) {
    EnbSceneVmdModelSlot *slot = self_raw;

    const void *vt_slot = kEnbSceneVmdModelSlot_Vtable;

    if (slot == NULL) {
        return NULL;
    }

    slot->loader.base_vtable = vt_slot;
    EnbSceneVmdModelSlot_Cleanup(slot);
    EnbSceneVmdEffectObj_Destroy(&slot->effect_obj, 0);
    enb_scene_data_loader_teardown(&slot->loader);

    if (delete_flag > 0) {
        enb_world_free_arena_slot(0U, slot);
    }
    return slot;
}

/* 0x001730A0 */
void *EnbSceneVmdEffectObj_Destroy(void *self_raw, s16 delete_flag) {
    EnbSceneVmdEffectObj *obj = self_raw;

    const void *vt_link = kEnbSceneLinkCursor_Vtable;

    if (obj == NULL) {
        return NULL;
    }

    obj->vtable = kEnbSceneVmdEffect_BaseVtable;
    obj->tex_slot_110.vtable = kEnbSceneResourceEntry_Vtable;
    EnbTextureSlot_Reset(&obj->tex_slot_110);
    obj->entry_buf_150.vtable = vt_link;
    EnbOwnedMemBuf_Clear(&obj->entry_buf_150);
    obj->tex_slot_110.vtable = &kEnbMiBase_Vtable;

    obj->vtable = kEnbSceneVmdModelBase_Vtable;
    EnbVmdMeshPktList_Destroy(obj->anim_slot_38, -1);
    EnbPrintOwnedBufSub_Destroy(obj->track_container_2c, -1);
    EnbVmdMeshPktArray_Destroy(obj, -1);
    EnbMi3Obj_BaseDestroy(obj, 0);

    if (delete_flag > 0) {
        enb_world_free_arena_slot(0U, obj);
    }
    return obj;
}

/* 0x001731D0 */
void *EnbSceneVmdHandleSlot_Destroy(void *self_raw, s16 delete_flag) {
    EnbArrayStorage *slot = self_raw;

    if (slot == NULL) {
        return NULL;
    }

    if (slot->owned != 0U) {
        CRT____destroy_new_array(slot->data, &EnbSceneTable7c_Destroy);
        slot->owned = 0U;
    }
    slot->data = NULL;
    slot->capacity = 0;

    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(slot);
    }
    return slot;
}

/* 0x00173250 */
void *EnbGhostLayout_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostLayout *layout = self_raw;

    const void *vt_link = kEnbSceneLinkCursor_Vtable;

    if (layout == NULL) {
        return NULL;
    }

    layout->vtable = kEnbGhostLayout_Vtable;
    EnbGhostLayout_Cleanup(layout);

    layout->sub_vtable_4e54 = kEnbDrawBase_Vtable;
    layout->sub_vtable_4e50 = kEnbDrawBase_Vtable;

    layout->sub_vtable_4d78 = kEnbMapEnvLayerC_Vtable;
    enb_array_storage_clear_raw(&layout->array_4d88);
    layout->sub_vtable_4d78 = kEnbMapEnvLayerD_Vtable;

    EnbRefCountedHandle_Release(layout->handle_4d6c);
    enb_array_storage_free_raw(&layout->array_4d60);
    enb_array_storage_free_raw(&layout->array_4d54);

    layout->sub_group_4cac.vtable = kEnbGhostLayout_BaseVtable;
    EnbMapObjSubGroup_Destroy(&layout->sub_group_4cac, -1);
    EnbWorldTrackSub_Destroy(&layout->sub_group_4cac, 0);

    if (layout->array_4ca0.owned != 0U) {
        CRT____destroy_new_array3(layout->array_4ca0.data,
                                  &EnbGhostTriggerSlot_Destroy,
                                  &EnbWorld_DeleteArrayElemSlot0,
                                  0);
        layout->array_4ca0.owned = 0U;
    }
    layout->array_4ca0.data = NULL;
    layout->array_4ca0.capacity = 0;

    if (layout->array_4c94.owned != 0U) {
        CRT____destroy_new_array3(layout->array_4c94.data,
                                  &EnbGhostScriptSlot_Destroy,
                                  &EnbWorld_DeleteArrayElemSlot0,
                                  0);
        layout->array_4c94.owned = 0U;
    }
    layout->array_4c94.data = NULL;
    layout->array_4c94.capacity = 0;

    layout->sub_vtable_4c74 = kEnbMapEnvLayerB_Vtable;
    enb_array_storage_free_with_hdr(&layout->array_4c78);
    layout->sub_vtable_4c74 = &kEnbMiBase_Vtable;

    layout->layer_vtable_4b44 = kEnbMapEnvLayerA_Vtable;
    EnbMapEnvLayer_Cleanup(&layout->layer_vtable_4b44);
    EnbMapEnvStreamSlot_Destroy(layout->env_stream_4bc0, -1);
    EnbGhostRenderSubNode_Destroy(&layout->render_sub_4bb4, -1);
    EnbGhostLightNode_Destroy(&layout->light_node_4ba8, -1);
    CRT____destroy_arr(layout->name_arrays_4b90, &EnbArrayStorageName32_DestroyFree,
                       sizeof(layout->name_arrays_4b90[0]), 2);
    CRT____destroy_arr(layout->slot_arrays_4b78, &EnbStaySubObjA_Destroy,
                       sizeof(layout->slot_arrays_4b78[0]), 2);
    EnbMi3Obj_BaseDestroy(&layout->layer_vtable_4b44, 0);

    layout->buf_4b34.vtable = vt_link;
    EnbOwnedMemBuf_Clear(&layout->buf_4b34);

    EnbDrawTargetPool_Cleanup(layout->light_rig_sub_4320, -1);
    EnbGhostLightList_Destroy(layout->light_list_42fc, -1);
    EnbGhostShadowGroup_Destroy(layout->shadow_group_42d8, -1);
    EnbGhostRenderChannel_Destroy(layout->render_chan_42c0, -1);
    EnbGhostLightRig_Destroy(&layout->light_rig_240, -1);
    EnbDrawViewportBase_Destroy(layout->rig_sub_1a0, -1);
    EnbGhostLayoutTail_Destroy(layout->tail_b0, -1);

    layout->vtable = kEnbBaseSceneObject_AltVtable;

    if (delete_flag > 0) {
        enb_world_free_arena_slot(0U, layout);
    }
    return layout;
}

/* 0x00173680 */
void *EnbGhostLightRig_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostLightRig *rig = self_raw;

    if (rig == NULL) {
        return NULL;
    }

    rig->vtable = kEnbWorldSceneSlotD_Vtable;
    enb_ghost_ui_tail_teardown(rig->ui_slot_27f0, rig->ui_elem_27f4, rig->ui_node_2800,
                               rig->ui_node_280c, rig->ui_ptr_2818, rig->trail_node_2824);

    CRT____destroy_arr(rig->path_chains, &EnbGhostPathChain_Destroy,
                       sizeof(rig->path_chains[0]), 0xFF);
    rig->vtable = kEnbDrawBase_Vtable;

    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(rig);
    }
    return rig;
}

/* 0x00173760 */
void *EnbGhostPathChain_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostPathChain *chain = self_raw;

    if (chain == NULL) {
        return NULL;
    }

    chain->vtable = kEnbDrawBase_Vtable;

    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(chain);
    }
    return chain;
}

/* 0x001737C0 */
void *EnbGhostLightNode_Destroy(void *self_raw, s16 delete_flag) {
    EnbArrayStorage *node = self_raw;

    if (node == NULL) {
        return NULL;
    }

    if (node->owned != 0U) {
        CRT____destroy_new_array3(node->data,
                                  &EnbGhostRenderGroup_Destroy,
                                  &EnbMi3Obj_DeleteThunk,
                                  0);
        node->owned = 0U;
    }
    node->data = NULL;
    node->capacity = 0;

    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(node);
    }
    return node;
}

/* 0x00173840 */
void *EnbGhostRenderGroup_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostRenderGroup *group = self_raw;

    const void *vt_group = kEnbGhostRenderGroup_Vtable;
    const void *vt_base = kEnbBaseSceneObject_AltVtable;

    if (group == NULL) {
        return NULL;
    }

    group->loader.base_vtable = vt_group;
    EnbGhostRenderGroup_Cleanup(group);

    group->tail_d90[0] = 0U;
    EnbVmdObject_Destroy(group->tail_d90, 0);

    EnbSceneResourceEntry_Destroy(&group->effect_obj_c08, -1);
    group->effect_obj_c08.vtable = kEnbSceneVmdEffect_BaseVtable;
    EnbVmdObject_Destroy(&group->effect_obj_c08, 0);

    EnbSceneResourceEntry_Destroy(&group->effect_obj_970, -1);
    group->effect_obj_970.vtable = kEnbSceneVmdEffect_BaseVtable;
    EnbVmdObject_Destroy(&group->effect_obj_970, 0);

    enb_scene_data_loader_teardown(&group->loader);
    group->loader.base_vtable = vt_base;

    if (delete_flag > 0) {
        enb_world_free_arena_slot(0U, group);
    }
    return group;
}

/* 0x00173A70 */
void *EnbGhostRenderSubNode_Destroy(void *self_raw, s16 delete_flag) {
    EnbArrayStorage *node = self_raw;

    if (node == NULL) {
        return NULL;
    }

    if (node->owned != 0U) {
        CRT____destroy_new_array3(node->data,
                                  &EnbMapEnvGroup_Destroy,
                                  &EnbMi3Obj_DeleteThunk,
                                  0);
        node->owned = 0U;
    }
    node->data = NULL;
    node->capacity = 0;

    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(node);
    }
    return node;
}

/* 0x00173AF0 */
void *EnbMapEnvGroup_Destroy(void *self_raw, s16 delete_flag) {
    EnbMapEnvGroup *group = self_raw;

    if (group == NULL) {
        return NULL;
    }

    group->vtable = kEnbMapEnvGroup_Vtable;
    enb_array_storage_free_with_hdr(&group->array_4c);
    enb_array_storage_free_with_hdr(&group->array_40);

    if (group->array_34.owned != 0U) {
        CRT____destroy_new_array(group->array_34.data, &EnbMapObjSlot_Destroy);
        group->array_34.owned = 0U;
    }
    group->array_34.data = NULL;
    group->array_34.capacity = 0;

    enb_array_storage_free_with_hdr(&group->array_28);
    enb_array_storage_free_with_hdr(&group->array_1c);
    enb_array_storage_free_with_hdr(&group->array_10);
    enb_array_storage_free_with_hdr(&group->array_04);

    group->vtable = &kEnbMiBase_Vtable;

    if (delete_flag > 0) {
        enb_world_free_arena_slot(0U, group);
    }
    return group;
}

/* 0x00173D60 */
void *EnbMapObjSlot_Destroy(void *self_raw, s16 delete_flag) {
    EnbMapObjSlot *slot = self_raw;

    if (slot == NULL) {
        return NULL;
    }

    enb_array_storage_free_with_hdr(&slot->data_array);

    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(slot);
    }
    return slot;
}

/* 0x00173DF0 */
void EnbWorld_DeleteArrayElemSlot0(void *elem_raw) {
    enb_world_free_arena_slot(0U, elem_raw);
}

/* 0x00173E70 */
void *EnbMapObjSubGroup_Destroy(void *self_raw, s16 delete_flag) {
    EnbMapObjSubGroup *group = self_raw;

    if (group == NULL) {
        return NULL;
    }

    group->vtable = kEnbMapObjSubGroup_Vtable;
    enb_array_storage_clear_with_hdr(&group->data_array);
    group->vtable = kEnbMapObjSubGroup_BaseVtable;

    if (delete_flag > 0) {
        EnbMemoryArena_DeleteArray(group);
    }
    return group;
}
