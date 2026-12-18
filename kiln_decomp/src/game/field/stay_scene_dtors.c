#include "field/stay_scene_dtors.h"
#include "game_protos.h"
#include "globals.h"
#include "boot/file_manager.h"
#include "boot/memory_arena_core.h"
#include "field/ghost_manager.h"
#include "field/ghost_region_dtors.h"
#include "field/ghost_vtable_stubs.h"
#include "field/scene_dispatch_mgr.h"
#include "field/scene_entry_cleanup.h"
#include "field/scene_loader_dtors.h"
#include "field/world_scene_dtors.h"
#include "render/draw_target_pool.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

extern s32 EnbWorldSoundStream_Pause(void *stream_slot_raw);
extern void EnbGhostFilter_CleanupScene(void *scene_raw);
extern void EnbGhostFilterAlt_CleanupScene(void *scene_raw);
extern void EnbGhostClip_CleanupScene(void *scene_raw);
extern void EnbGhostShaderA_CleanupScene(void *scene_raw);
extern void EnbGhostShaderB_CleanupScene(void *scene_raw);
extern void EnbGhostShaderItem_UnloadModel(void *scene_raw);

static void enb_stay_set_vtable_word(u8 *obj_ptr, const void *vtbl) {
    *((const void **)(void *)obj_ptr) = vtbl;
}

static void enb_stay_destroy_region_table(
    u8 *base, u32 zone_off, u32 entry_a_off, u32 stream_off, u32 table7c_off) {
    enb_stay_set_vtable_word(base + zone_off, gEnbData_Table_147);
    EnbGhostRegionTable7c_Destroy(base + table7c_off, -1);
    EnbGhostRegionStream_Destroy(base + stream_off, -1);
    EnbGhostRegionEntryAList_Destroy(base + entry_a_off, -1);
    EnbGhostZoneNode_Destroy(base + zone_off, 0);
}

static void enb_stay_destroy_bind_slot(u8 *base, u32 bind_off, u32 entry_off, u32 fs_off) {
    EnbFromLogoBindSlot_Cleanup(base + bind_off);
    EnbFileSystemHandle_Destroy(base + fs_off, -1);
    EnbStayDataEntry_Destroy(base + entry_off, -1);
}

static void enb_stay_destroy_title_sub_mgr(u8 *sub) {
    enb_stay_set_vtable_word(sub, kEnbTitleSceneMgr_Vtable);
    enb_stay_set_vtable_word(sub + 0x4, kEnbTitleSceneMgr_SubVtable);
    EnbTitleSub_Cleanup(sub);
    EnbSceneVmdGroup_Destroy(sub + 0x660, -1);
    EnbGhostWorldRegionNode_Destroy(sub + 0x110, -1);
    EnbStaySceneSlotList_Destroy(sub + 0x10, -1);
    EnbSceneMgrA_ShutdownSubsystems((EnbSceneMgrA *)sub, 0);
}

static void enb_stay_destroy_scene_mgr_a_full(u8 *base) {
    enb_stay_set_vtable_word(base, kEnbSceneMgrA_BaseVtable);
    enb_stay_set_vtable_word(base + 0x4, kEnbSceneMgrA_SubVtable);
    enb_stay_set_vtable_word(base + 0x60, kEnbStayNodeBase_Vtable);
    enb_stay_set_vtable_word(base + 0x10, kEnbStayEntryBase_Vtable);
    enb_stay_set_vtable_word(base, kEnbSceneMgrA_Vtable);
    enb_stay_set_vtable_word(base + 0x4, kEnbSceneMgrA_ExtVtable);
    EnbSceneMgrA_ShutdownSubsystems((EnbSceneMgrA *)base, 0);
}

static void enb_stay_free_if_delete(void *obj, s16 delete_flag) {
    if (delete_flag > 0) {
        if (gEnbMemoryArena_Initialized == 0) {
            EnbMemoryArena_Construct(&gEnbMemoryArena);
            Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbBss_Buffer_617);
            gEnbMemoryArena_Initialized = 1;
        }
        EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, obj);
    }
}

/* 0x0022D010 */
void *EnbStayShaderItemScene_Destroy(void *scene_raw, s16 delete_flag) {
    u8 *base = (u8 *)scene_raw;

    if (base != NULL) {
        enb_stay_set_vtable_word(base, gEnbData_Table_603);
        enb_stay_set_vtable_word(base + 0x4, gEnbData_Table_604);
        EnbGhostShaderItem_UnloadModel(base);
        enb_stay_destroy_title_sub_mgr(base + 0x1390);
        enb_stay_set_vtable_word(base + 0x1B0, gEnbData_Table_398);
        EnbItemModelScene_UnloadModel(base + 0x1B0);
        EnbGhostMi3ObjArray_Destroy(base + 0x1380, -1);
        EnbDrawTargetPool_Cleanup(base + 0xB70, -1);
        EnbGhostSoundSlotNode_Destroy(base + 0xB38, -1);
        EnbSceneLoaderSubObj_Destroy(base + 0xB20, -1);
        EnbSceneDataLoader_BaseCleanupDestroy(base + 0x1B4, -1);
        enb_stay_destroy_scene_mgr_a_full(base);
        enb_stay_free_if_delete(base, delete_flag);
    }
    return base;
}

/* 0x0022D210 */
void *EnbStayShaderBScene_Destroy(void *scene_raw, s16 delete_flag) {
    u8 *base = (u8 *)scene_raw;

    if (base != NULL) {
        enb_stay_set_vtable_word(base, gEnbData_Table_596);
        enb_stay_set_vtable_word(base + 0x4, gEnbData_Table_597);
        EnbGhostShaderB_CleanupScene(base);
        enb_stay_destroy_title_sub_mgr(base + 0x854);
        enb_stay_set_vtable_word(base + 0x79C, &kEnbMiBase_Vtable);
        enb_stay_set_vtable_word(base + 0x72C, &kEnbMiBase_Vtable);
        enb_stay_destroy_region_table(base, 0x1DC, 0x24C, 0x488, 0x5A0);
        enb_stay_destroy_bind_slot(base, 0x1B8, 0x1BC, 0x1D0);
        enb_stay_destroy_scene_mgr_a_full(base);
        enb_stay_free_if_delete(base, delete_flag);
    }
    return base;
}

/* 0x0022D4A0 */
void *EnbStayShaderAScene_Destroy(void *scene_raw, s16 delete_flag) {
    u8 *base = (u8 *)scene_raw;

    if (base != NULL) {
        enb_stay_set_vtable_word(base, gEnbData_Table_594);
        enb_stay_set_vtable_word(base + 0x4, gEnbData_Table_595);
        EnbGhostShaderA_CleanupScene(base);
        enb_stay_set_vtable_word(base + 0x588, &kEnbMiBase_Vtable);
        enb_stay_destroy_region_table(base, 0x38, 0xA8, 0x2E4, 0x3FC);
        enb_stay_destroy_bind_slot(base, 0x14, 0x18, 0x2C);
        EnbSceneMgrA_ShutdownSubsystems((EnbSceneMgrA *)base, 0);
        enb_stay_free_if_delete(base, delete_flag);
    }
    return base;
}

/* 0x0022D610 */
void *EnbStayClipScene_Destroy(void *scene_raw, s16 delete_flag) {
    u8 *base = (u8 *)scene_raw;

    if (base != NULL) {
        enb_stay_set_vtable_word(base, gEnbData_Table_572);
        enb_stay_set_vtable_word(base + 0x4, gEnbData_Table_573);
        EnbGhostClip_CleanupScene(base);
        enb_stay_destroy_region_table(base, 0x54, 0xC4, 0x300, 0x418);
        enb_stay_destroy_bind_slot(base, 0x2C, 0x30, 0x44);
        EnbSceneMgrA_ShutdownSubsystems((EnbSceneMgrA *)base, 0);
        enb_stay_free_if_delete(base, delete_flag);
    }
    return base;
}

/* 0x0022D750 */
void *EnbStayFilterScene_Destroy(void *scene_raw, s16 delete_flag) {
    u8 *base = (u8 *)scene_raw;

    if (base != NULL) {
        enb_stay_set_vtable_word(base, gEnbData_Table_557);
        enb_stay_set_vtable_word(base + 0x4, gEnbData_Table_558);
        EnbGhostFilter_CleanupScene(base);
        enb_stay_destroy_region_table(base, 0x154, 0x1C4, 0x400, 0x518);
        enb_stay_set_vtable_word(base + 0xC4, &kEnbMiBase_Vtable);
        enb_stay_set_vtable_word(base + 0x38, &kEnbMiBase_Vtable);
        enb_stay_destroy_bind_slot(base, 0x14, 0x18, 0x2C);
        EnbSceneMgrA_ShutdownSubsystems((EnbSceneMgrA *)base, 0);
        enb_stay_free_if_delete(base, delete_flag);
    }
    return base;
}

/* 0x0022D910 */
void *EnbStayFilterAltScene_Destroy(void *scene_raw, s16 delete_flag) {
    u8 *base = (u8 *)scene_raw;

    if (base != NULL) {
        enb_stay_set_vtable_word(base, gEnbData_Table_559);
        enb_stay_set_vtable_word(base + 0x4, gEnbData_Table_560);
        EnbGhostFilterAlt_CleanupScene(base);
        enb_stay_destroy_region_table(base, 0x154, 0x1C4, 0x400, 0x518);
        enb_stay_set_vtable_word(base + 0xC4, &kEnbMiBase_Vtable);
        enb_stay_set_vtable_word(base + 0x38, &kEnbMiBase_Vtable);
        enb_stay_destroy_bind_slot(base, 0x14, 0x18, 0x2C);
        EnbSceneMgrA_ShutdownSubsystems((EnbSceneMgrA *)base, 0);
        enb_stay_free_if_delete(base, delete_flag);
    }
    return base;
}

/* 0x0022DAD0 */
void EnbStayGhostSync_OnDisable(void *sync_raw) {
    EnbStayGhostSyncObj *sync = (EnbStayGhostSyncObj *)sync_raw;

    if (sync->actor_0c != NULL) {
        EnbGhostActor_OnSpawnOrUpdateFlag(sync->actor_0c, 0x529, 0);
    }
}

/* 0x0022DB00 */
void EnbStayGhostSync_OnEnable(void *sync_raw) {
    EnbStayGhostSyncObj *sync = (EnbStayGhostSyncObj *)sync_raw;

    if (sync->actor_0c != NULL) {
        EnbGhostActor_OnSpawnOrUpdateFlag(sync->actor_0c, 0x528, 0x63);
    }
}

/* 0x0022DB30 */
void EnbStayGhostSync_Noop(void) {
}

/* 0x0022DB40 */
u8 EnbStayGhostSync_GetFlag(const void *sync_raw) {
    const EnbStayGhostSyncObj *sync = (const EnbStayGhostSyncObj *)sync_raw;
    return sync->sync_flag;
}

/* 0x0022DB50 */
s32 EnbStayGhostSync_TryDispatchWrapA(void *sync_raw, void *arg_raw) {
    EnbStayGhostSyncObj *sync = (EnbStayGhostSyncObj *)sync_raw;

    if (sync->sync_flag == 0U && sync->actor_0c != NULL) {
        void *wrap = sync->actor_0c->vtable->get_wrap_obj(sync->actor_0c);
        if (wrap != NULL) {
            EnbStayGhostActorObj *wrap_obj = (EnbStayGhostActorObj *)wrap;
            return wrap_obj->vtable->slot_2c(wrap_obj, arg_raw);
        }
    }
    return 0;
}

/* 0x0022DBD0 */
void EnbStayGhostSync_DispatchWrapB(void *sync_raw, void *arg_raw) {
    EnbStayGhostSyncObj *sync = (EnbStayGhostSyncObj *)sync_raw;

    if (sync->actor_0c != NULL) {
        void *wrap = sync->actor_0c->vtable->get_wrap_obj(sync->actor_0c);
        if (wrap != NULL) {
            EnbStayGhostActorObj *wrap_obj = (EnbStayGhostActorObj *)wrap;
            wrap_obj->vtable->slot_28(wrap_obj, arg_raw);
        }
    }
}

/* 0x0022DC30 */
s32 EnbStayGhostSync_PauseStream(void *sync_raw) {
    EnbStayGhostSyncObj *sync = (EnbStayGhostSyncObj *)sync_raw;
    return EnbWorldSoundStream_Pause(sync->stream_slot_08);
}
