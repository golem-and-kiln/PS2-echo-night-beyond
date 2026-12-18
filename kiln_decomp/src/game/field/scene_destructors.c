/* Deleting destructors for scene managers, sub-scenes, and ghost layout objects. */

#include "field/scene_destructors.h"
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

extern void EnbSceneSlotBase_Cleanup(void *slot_raw);
extern void EnbGameSceneMain_CleanupSub(void *scene_raw);
extern void EnbGhostNodeHolder_Cleanup(void *holder_raw);
extern void EnbGameSubSys_Cleanup(void *sub_raw);
extern void EnbGhostTriggerGroup_Cleanup(void *group_raw);
extern void *EnbTitleSubEntry_Destroy(void *self_raw, s16 delete_flag);
extern void *EnbTitleRenderSlot_Destroy(void *self_raw, s16 delete_flag);
extern void EnbTitleSceneMgr_CleanupSub(void *mgr_raw);
extern void EnbTitleVoiceBank_Cleanup(void *bank_raw);
extern void EnbTitleDocument_Cleanup(void *doc_raw);
extern void EnbSceneLoadSlot_Cleanup(void *slot_raw);
extern void EnbEndCreditScene_CleanupSub(void *scene_raw);
extern void EnbEndingSceneMgr_CleanupSub(void *sub_raw);

static void enb_scene_dtor_free_in_arena(void *obj_raw) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbBss_Buffer_372);
        gEnbMemoryArena_Initialized = 1U;
    }
    EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, obj_raw);
}

static void enb_destroy_child_slot(EnbSceneDtorChild **slot) {
    if (*slot != NULL) {
        (*slot)->vtable->destroy(*slot, 1);
    }
}

static void enb_destroy_scene_mgr_a_base(void *obj_raw) {
    EnbSceneMgrABaseView *base = obj_raw;

    base->vtable = kEnbSceneMgrA_BaseVtable;
    base->sub_vtable_04 = kEnbSceneMgrA_SubVtable;
    base->sub_vt_60 = kEnbStayNodeSub_Vtable;
    base->sub_vt_60 = kEnbStayNodeBase_Vtable;
    base->sub_vt_10 = kEnbStayEntrySub_Vtable;
    base->sub_vt_10 = kEnbStayEntryBase_Vtable;
    base->vtable = kEnbSceneMgrA_Vtable;
    base->sub_vtable_04 = kEnbSceneMgrA_ExtVtable;
    EnbSceneMgrA_ShutdownSubsystems(obj_raw, 0);
}

static void enb_destroy_region_bundle(EnbGhostRegionBundleView *bundle) {
    bundle->vtable = gEnbData_Table_147;
    EnbGhostRegionTable7c_Destroy(bundle->table_3c4, -1);
    EnbGhostRegionStream_Destroy(bundle->stream_2ac, -1);
    EnbGhostRegionEntryAList_Destroy(bundle->entry_list_70, -1);
    EnbGhostZoneNode_Destroy(bundle, 0);
}

static void enb_destroy_stay_bind_slot(EnbStayBindSlotView *slot) {
    EnbFromLogoBindSlot_Cleanup(slot);
    EnbFileSystemHandle_Destroy(slot->fs_handle_18, -1);
    EnbStayDataEntry_Destroy(slot->stay_entry_04, -1);
}

static void enb_destroy_region_node_sub(const void **vtable_slot) {
    *vtable_slot = gEnbData_Table_429;
    *vtable_slot = kEnbStaySceneSlot_Vtable;
    *vtable_slot = &kEnbMiBase_Vtable;
}

static void enb_clear_link_owned_buf(EnbOwnedMemBuf *buf) {
    const void *vt_raw = kEnbSceneLinkCursor_Vtable;

    buf->vtable = vt_raw;
    EnbOwnedMemBuf_Clear(buf);
}

/* 0x001DE330 */
void *EnbGhostSceneObjA_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostSceneObjAView *obj = self_raw;

    if (obj != NULL) {
        obj->vtable = gEnbData_Table_369;
        obj->sub_vtable_04 = gEnbData_Table_370;
        enb_destroy_child_slot(&obj->child_380);
        enb_destroy_child_slot(&obj->child_37c);
        enb_destroy_child_slot(&obj->child_374);
        enb_destroy_child_slot(&obj->child_378);
        enb_destroy_child_slot(&obj->child_1b8);
        obj->state_1b0 = 0U;
        obj->state_1b4 = 0U;
        obj->child_1b8 = NULL;
        obj->child_374 = NULL;
        obj->child_378 = NULL;
        obj->child_37c = NULL;
        obj->child_380 = NULL;
        obj->state_384 = 1;
        obj->state_388 = 0;

        obj->inner_vt_1bc = gEnbData_Table_371;
        obj->inner_sub_vt_1c0 = gEnbData_Table_372;
        EnbSceneMgrA_Destroy(&obj->inner_vt_1bc, 0);

        enb_destroy_scene_mgr_a_base(obj);
        if (delete_flag > 0) {
            enb_scene_dtor_free_in_arena(obj);
        }
    }
    return obj;
}

/* 0x001DE560 */
void *EnbScreenQuadPassScene_Destroy(void *self_raw, s16 delete_flag) {
    EnbScreenQuadPassSceneView *obj = self_raw;

    if (obj != NULL) {
        obj->vtable = gEnbData_Table_376;
        obj->sub_vtable_04 = gEnbData_Table_377;
        obj->sub_vt_10 = gEnbData_Table_378;
        enb_destroy_child_slot(&obj->child_3c);

        obj->sub_items_ptr = 0U;
        obj->sub_item_count = 0U;
        obj->sub_item_capacity = 0U;
        obj->child_3c = NULL;
        obj->tail_state = 0U;
        obj->tail_flags = 0U;
        obj->pass_active = 0U;
        obj->quad_state_a = 0U;
        obj->quad_state_b = 0U;

        obj->target_vt_4c = kEnbDrawTargetSub_Vtable;
        {
            void *target_raw = &obj->target_vt_4c;
            EnbScreenImage_Reset(target_raw);
        }
        {
            const void *sub_vt = kEnbPrintOwnedBufSub_Vtable;
            const void *base_vt = kEnbPrintOwnedBufBase_Vtable;

            obj->buf_60.vtable = sub_vt;
            obj->buf_60.vtable = base_vt;
        }
        EnbOwnedMemBuf_Clear(&obj->buf_60);
        enb_clear_link_owned_buf(&obj->buf_60);
        obj->target_vt_4c = kEnbDrawBase_Vtable;

        obj->quad_pass_vt_28 = kEnbScreenQuadPass_Vtable;
        obj->quad_pass_vt_28 = kEnbDrawBase_Vtable;
        EnbSceneMgrA_ShutdownSubsystems(self_raw, 0);
        if (delete_flag > 0) {
            enb_scene_dtor_free_in_arena(obj);
        }
    }
    return obj;
}

/* 0x001DE710 */
void *EnbMonitorCamScene_Destroy(void *self_raw, s16 delete_flag) {
    EnbMonitorCamSceneFullView *obj = self_raw;

    if (obj != NULL) {
        obj->vtable = gEnbData_Table_467;
        obj->sub_vtable_04 = gEnbData_Table_468;
        obj->sub_vt_10 = gEnbData_Table_469;
        EnbSceneSlotBase_Cleanup(obj);

        obj->cam_sub_vt_7c8 = gEnbData_Table_366;
        obj->cam_sub_vt_7c8 = gEnbData_Table_365;
        obj->cam_sub_vt_7c8 = kEnbMonitorCamScene_Vtable;
        obj->cam_sub_vt_7c8 = kEnbMonitorCamSceneBase_Vtable;
        obj->cam_sub_vt_7c8 = &kEnbMiBase_Vtable;

        obj->cam_sub_vt_6d0 = gEnbData_Table_366;
        obj->cam_sub_vt_6d0 = gEnbData_Table_365;
        obj->cam_sub_vt_6d0 = kEnbMonitorCamScene_Vtable;
        obj->cam_sub_vt_6d0 = kEnbMonitorCamSceneBase_Vtable;
        obj->cam_sub_vt_6d0 = &kEnbMiBase_Vtable;

        obj->region_node_59c = gEnbData_Table_428;
        EnbGhostRegionNode_Destroy_Alt(&obj->region_node_59c, 0);

        enb_destroy_region_bundle(&obj->region_4c);
        enb_destroy_stay_bind_slot(&obj->slot_28);
        EnbSceneMgrA_ShutdownSubsystems(self_raw, 0);
        if (delete_flag > 0) {
            enb_scene_dtor_free_in_arena(obj);
        }
    }
    return obj;
}

/* 0x001DE920 */
void *EnbGhostRegionNode_Destroy_Alt(void *self_raw, s16 delete_flag) {
    EnbGhostRegionNodeAltView *node = self_raw;

    if (node != NULL) {
        node->vtable = gEnbData_Table_364;
        node->sub_vt_d0 = kEnbGhostRegionNode_Vtable;
        node->sub_vt_d0 = &kEnbMiBase_Vtable;
        enb_destroy_region_node_sub(&node->vtable);
        if (delete_flag > 0) {
            enb_scene_dtor_free_in_arena(node);
        }
    }
    return node;
}

/* 0x001DEA20 */
void *EnbStaySceneWrap_Destroy(void *self_raw, s16 delete_flag) {
    EnbStaySceneWrapView *obj = self_raw;

    if (obj != NULL) {
        const EnbSceneDtorVtable *vt;
        void *guard_raw = obj->guard_8c8;

        obj->vtable = gEnbData_Table_408;
        obj->sub_vtable_04 = gEnbData_Table_409;
        obj->sub_vt_1b0 = gEnbData_Table_410;
        vt = obj->vtable;
        vt->on_teardown_34(obj);

        EnbHeapScopeGuard_Destroy(guard_raw, -1);
        enb_destroy_region_node_sub(&obj->node_84c);
        enb_destroy_region_bundle(&obj->region_2fc);

        obj->arr_vt_1fc = gEnbData_Table_481;
        CRT____destroy_arr(obj->arr_204, EnbGhostRegionEntryA_Destroy, 0x78, 2);
        enb_destroy_stay_bind_slot(&obj->slot_1d8);
        enb_destroy_scene_mgr_a_base(obj);
        if (delete_flag > 0) {
            enb_scene_dtor_free_in_arena(obj);
        }
    }
    return obj;
}

/* 0x001DEC70 */
void *EnbTitleSceneMgr_Destroy(void *self_raw, s16 delete_flag) {
    EnbTitleSceneMgrFullView *obj = self_raw;

    if (obj != NULL) {
        obj->vtable = gEnbData_Table_584;
        obj->sub_vtable_04 = gEnbData_Table_585;
        EnbEndCreditScene_CleanupSub(obj);

        obj->title_1d4.vtable = kEnbTitleSceneMgr_Vtable;
        obj->title_1d4.sub_vtable_04 = kEnbTitleSceneMgr_SubVtable;
        EnbTitleSub_Cleanup(&obj->title_1d4);
        EnbSceneVmdGroup_Destroy(obj->title_1d4.vmd_664, -1);
        EnbGhostWorldRegionNode_Destroy(obj->title_1d4.region_114, -1);
        void *title_raw = &obj->title_1d4;

        EnbStaySceneSlotList_Destroy(obj->title_1d4.stay_14, -1);
        EnbSceneMgrA_ShutdownSubsystems(title_raw, 0);

        enb_destroy_stay_bind_slot(&obj->slot_1b0);
        enb_destroy_scene_mgr_a_base(obj);
        if (delete_flag > 0) {
            enb_scene_dtor_free_in_arena(obj);
        }
    }
    return obj;
}

/* 0x001DEE40 */
void *EnbMainSceneStub_Destroy(void *self_raw, s16 delete_flag) {
    EnbMainSceneStubView *obj = self_raw;

    if (obj != NULL) {
        obj->vtable = gEnbData_Table_611;
        obj->sub_vtable_04 = gEnbData_Table_612;
        EnbSceneMgrA_ShutdownSubsystems(self_raw, 0);
        if (delete_flag > 0) {
            enb_scene_dtor_free_in_arena(obj);
        }
    }
    return obj;
}

/* 0x001DEF00 */
void *EnbMainGameSceneMgr_Destroy(void *self_raw, s16 delete_flag) {
    EnbMainGameSceneMgrFullView *obj = self_raw;

    if (obj != NULL) {
        void *guard_raw = obj->guard_2740;

        obj->vtable = gEnbData_Table_471;
        obj->sub_vtable_04 = gEnbData_Table_472;
        EnbGameSceneMain_CleanupSub(obj);
        EnbHeapScopeGuard_Destroy(guard_raw, -1);

        if (obj->mem_2710.owned_18 != 0U) {
            if (obj->mem_2710.data_10 != NULL) {
                EnbMemoryArena_Delete(obj->mem_2710.data_10 - 1);
            }
            obj->mem_2710.owned_18 = 0U;
        }
        obj->mem_2710.data_10 = NULL;
        obj->mem_2710.size_14 = 0;

        obj->sub_1380.vtable = gEnbData_Table_482;
        obj->sub_1380.sub_vtable_04 = gEnbData_Table_483;
        obj->sub_1380.sub_vt_1b0 = gEnbData_Table_484;
        EnbGameSubSys_Cleanup(&obj->sub_1380);
        EnbGhostRenderSubNode_Destroy(obj->sub_1380.render_sub_1378, -1);
        EnbSceneVmdGroup_Destroy(obj->sub_1380.vmd_1308, -1);
        EnbGhostTriggerGroupScene_Destroy(obj->sub_1380.trig_944, -1);
        EnbGhostWorldRegionNode_Destroy(obj->sub_1380.region_3d0, -1);
        EnbStaySceneSlotList_Destroy(obj->sub_1380.stay_2d0, -1);
        EnbMainGameSubBuf_Destroy(obj->sub_1380.sub_buf_1c0, -1);
        EnbSceneMgrA_Destroy(&obj->sub_1380, 0);

        enb_destroy_region_bundle(&obj->region_e24);
        enb_destroy_stay_bind_slot(&obj->slot_1b0);
        enb_destroy_scene_mgr_a_base(obj);
        if (delete_flag > 0) {
            enb_scene_dtor_free_in_arena(obj);
        }
    }
    return obj;
}

/* 0x001DF1A0 */
void *EnbMainGameSubBuf_Destroy(void *self_raw, s16 delete_flag) {
    EnbMainGameSubBufView *buf = self_raw;

    if (buf != NULL) {
        EnbGhostNodeHolder_Cleanup(buf);
        buf->inner_vt_2c = gEnbData_Table_363;
        if (buf->owned_44 != 0U) {
            EnbMemoryArena_Delete(buf->inner_data);
            buf->owned_44 = 0U;
        }
        buf->inner_data = NULL;
        buf->size_40 = 0;
        buf->inner_vt_2c = gEnbData_Table_362;

        EnbOwnedMemBuf_Clear(&buf->buf_04);
        buf->buf_cursor = 0U;
        buf->buf_length = 0U;
        buf->buf_flags = 0U;
        enb_clear_link_owned_buf(&buf->buf_04);
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(buf);
        }
    }
    return buf;
}

/* 0x001DF2A0 */
void *EnbGhostTriggerGroupScene_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostTriggerGroupSceneView *obj = self_raw;

    if (obj != NULL) {
        obj->vtable = gEnbData_Table_485;
        obj->sub_vtable_04 = gEnbData_Table_486;
        EnbGhostTriggerGroup_Cleanup(obj);

        obj->trig_vt_700 = kEnbGhostTriggerGroup_Vtable;
        obj->trig_sub_vt_704 = kEnbGhostTriggerGroup_SubVtable;
        EnbMonitorSceneMgr_Close(&obj->trig_vt_700);
        EnbMonitorCamSlot_Destroy(obj->mon_slot_8b4, -1);
        EnbSceneMgrA_Destroy(&obj->trig_vt_700, 0);

        obj->sub_vt_5e0 = gEnbData_Table_361;
        obj->sub_vt_5e0 = gEnbData_Table_360;
        enb_destroy_region_node_sub(&obj->node_570);
        enb_destroy_region_bundle(&obj->region_20);
        EnbSceneMgrA_ShutdownSubsystems(self_raw, 0);
        if (delete_flag > 0) {
            enb_scene_dtor_free_in_arena(obj);
        }
    }
    return obj;
}

/* 0x001DF450 */
void *EnbGhostSceneLinkSub_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostSceneLinkSubView *obj = self_raw;

    if (obj != NULL) {
        obj->vtable = gEnbData_Table_367;
        obj->sub_vtable_04 = gEnbData_Table_368;
        enb_destroy_child_slot(&obj->child_1bc);
        obj->state_1b8 = 0U;
        obj->child_1bc = NULL;
        enb_destroy_scene_mgr_a_base(obj);
        if (delete_flag > 0) {
            enb_scene_dtor_free_in_arena(obj);
        }
    }
    return obj;
}

/* 0x001DF5C0 */
void *EnbTitleSceneWork_Destroy(void *self_raw, s16 delete_flag) {
    EnbTitleSceneWorkView *obj = self_raw;

    if (obj != NULL) {
        obj->vtable = gEnbData_Table_493;
        obj->sub_vtable_04 = gEnbData_Table_494;
        obj->render_slot_10 = gEnbData_Table_495;
        obj->sub_vt_1c = gEnbData_Table_496;
        EnbTitleSceneMgr_CleanupSub(obj);

        enb_clear_link_owned_buf(&obj->buf_2620);
        enb_clear_link_owned_buf(&obj->buf_2608);
        enb_clear_link_owned_buf(&obj->buf_25f8);
        EnbTitleSubEntry_Destroy(obj->sub_entry_13e8, -1);

        if (obj->wrap_owned_13e4 != 0U) {
            CRT____destroy_new_array(obj->wrap_ptr_13dc, EnbBaseSceneWrap_Destroy);
            obj->wrap_owned_13e4 = 0U;
        }
        obj->wrap_ptr_13dc = NULL;
        obj->wrap_count_13e0 = 0;

        obj->voice_vt_1394 = gEnbData_Table_359;
        EnbTitleVoiceBank_Cleanup(&obj->voice_vt_1394);
        enb_clear_link_owned_buf(&obj->voice_buf_13cc);
        if (obj->arr_owned_13c8 != 0U) {
            CRT____destroy_new_array3(obj->arr_ptr_13c0, EnbSceneResourceEntry_Destroy, EnbMi3Obj_DeleteThunk, 0);
            obj->arr_owned_13c8 = 0U;
        }
        obj->arr_ptr_13c0 = NULL;
        obj->arr_count_13c4 = 0;

        obj->cam_file_vt_e3c = gEnbData_Table_148;
        EnbSceneCamFile_Clear(&obj->cam_file_vt_e3c);
        EnbGhostWorldRegionNode_Destroy(obj->region_e44, -1);
        EnbMi3Obj_BaseDestroy(&obj->cam_file_vt_e3c, 0);

        obj->fx_table_vt_e24 = kEnbGhostEffectTable_Vtable;
        obj->fx_table_state = 0U;
        obj->voice_bank_vt_e28 = kEnbVoiceBankSlot_Vtable;
        obj->voice_bank_vt_e28 = kEnbMapGridSlot_Vtable;
        enb_clear_link_owned_buf(&obj->buf_e10);
        obj->snd_ref_vt_dfc = kEnbGhostSoundRef_Vtable;

        obj->doc_vt_d0 = gEnbData_Table_497;
        obj->doc_sub_vt_d4 = gEnbData_Table_498;
        EnbTitleDocument_Cleanup(&obj->doc_vt_d0);
        EnbMapEnvStreamSlot_Destroy(obj->stream_d98, -1);
        EnbWorldAudioBankGroup_Destroy(obj->audio_d20, -1);
        EnbDocument_DestroyBase(&obj->doc_vt_d0, 0);

        EnbTitleRenderSlot_Destroy(&obj->render_slot_10, 0);
        EnbSceneMgrA_ShutdownSubsystems(self_raw, 0);
        if (delete_flag > 0) {
            enb_scene_dtor_free_in_arena(obj);
        }
    }
    return obj;
}

/* 0x001DF8B0 */
void *EnbBaseSceneWrap_Destroy(void *self_raw, s16 delete_flag) {
    EnbBaseSceneWrapView *obj = self_raw;

    if (obj != NULL) {
        obj->vtable = gEnbData_Table_358;
        obj->vtable = kEnbBaseSceneObject_Vtable;
        obj->vtable = kEnbBaseSceneObject_AltVtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(obj);
        }
    }
    return obj;
}

/* 0x001DF920 */
void *EnbTitleAuxSub_Destroy(void *self_raw, s16 delete_flag) {
    EnbTitleAuxSubView *obj = self_raw;

    if (obj != NULL) {
        obj->vtable = gEnbData_Table_373;
        obj->sub_vtable_04 = gEnbData_Table_374;
        obj->sub_vt_10 = gEnbData_Table_375;
        EnbSceneMgrA_ShutdownSubsystems(self_raw, 0);
        if (delete_flag > 0) {
            enb_scene_dtor_free_in_arena(obj);
        }
    }
    return obj;
}

/* 0x001DF9F0 */
void *EnbStaySceneMgr_Destroy(void *self_raw, s16 delete_flag) {
    EnbMainSceneStubView *obj = self_raw;

    if (obj != NULL) {
        obj->vtable = gEnbData_Table_561;
        obj->sub_vtable_04 = gEnbData_Table_562;
        enb_destroy_scene_mgr_a_base(obj);
        if (delete_flag > 0) {
            enb_scene_dtor_free_in_arena(obj);
        }
    }
    return obj;
}

/* 0x001DFB40 */
void *EnbEndingSceneMgr_Destroy(void *self_raw, s16 delete_flag) {
    EnbMainSceneStubView *obj = self_raw;

    if (obj != NULL) {
        obj->vtable = gEnbData_Table_605;
        obj->sub_vtable_04 = gEnbData_Table_606;
        EnbEndingSceneMgr_CleanupSub(obj);
        obj->vtable = kEnbSceneMgrMain_Vtable;
        obj->sub_vtable_04 = kEnbSceneDrawSlotA_Vtable;
        obj->vtable = kEnbSceneMgrA_Vtable;
        obj->sub_vtable_04 = kEnbSceneMgrA_ExtVtable;
        EnbSceneMgrA_ShutdownSubsystems(self_raw, 0);
        if (delete_flag > 0) {
            enb_scene_dtor_free_in_arena(obj);
        }
    }
    return obj;
}

/* 0x001DFC40 */
void *EnbGameLoadScene_Destroy(void *self_raw, s16 delete_flag) {
    EnbGameLoadSceneView *obj = self_raw;

    if (obj != NULL) {
        obj->vtable = gEnbData_Table_525;
        obj->sub_vtable_04 = gEnbData_Table_526;
        EnbSceneLoadSlot_Cleanup(obj);
        enb_destroy_region_bundle(&obj->region_34);
        enb_destroy_stay_bind_slot(&obj->slot_10);
        EnbSceneMgrA_ShutdownSubsystems(self_raw, 0);
        if (delete_flag > 0) {
            enb_scene_dtor_free_in_arena(obj);
        }
    }
    return obj;
}
