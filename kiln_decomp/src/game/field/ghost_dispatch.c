#include "field/ghost_dispatch.h"
#include "globals.h"
#include "game_protos.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

static u32 enb_pack_scene_msg_id(u32 low_id) {
    return (low_id & 0xFFFFU) | 0x4E0000U;
}

void EnbGhostScene_BroadcastMsg(void *scene_raw, s32 param1, s32 msg_id, s32 param3) {
    EnbGhostSceneAccessView *scene = scene_raw;
    s32 i;

    if (scene->dispatch_count == 0) {
        return;
    }

    for (i = 0; i < scene->dispatch_count; i++) {
        EnbGhostVoiceTarget *obj = (void *)scene->dispatch_items[i];
        obj->vtable->dispatch_msg(
            obj,
            (u32)param1,
            (s32)enb_pack_scene_msg_id((u32)msg_id),
            param3,
            0);
    }
}

s32 EnbGhostScene_DispatchEvent(void *scene_raw, s32 event_id, s32 param2) {
    EnbGhostSceneAccessView *scene = scene_raw;
    s32 handled = 0;
    s32 i;

    if (event_id == 0x50F) {
        EnbWorldCore *world = gEnbWorld_ActiveInstance;
        u32 packed = EnbMath_PackU16Pair(0x7000U, 1U);
        EnbDocCore_SetKeyValueFlag(&world->doc_ptr->core, packed, 0);
    }

    for (i = 0; i < scene->dispatch_count; i++) {
        s32 res = EnbGhostActor_OnSpawnOrUpdateFlag(scene->dispatch_items[i], event_id, param2);
        if ((((u8)handled) | ((u8)res)) != 0U) {
            handled = 1;
        } else {
            handled = 0;
        }
    }

    return handled;
}

void EnbGhostScene_SetActive(void *scene_raw, s32 active) {
    EnbGhostSceneAccessView *scene = scene_raw;
    EnbWorldCore *world = gEnbWorld_ActiveInstance;
    EnbEcho3AudioApp *app = gEnbEcho3_AppInstancePtr;
    s32 msg_mode;
    s32 i;

    msg_mode = (active == 0) ? 3 : 2;
    if (active != 0) {
        s32 hi_num = 0;
        s32 lo_num = 0;
        s32 area_state = 0;

        if (SCE__sscanf(scene->id_str, kEnbStr_m_03d_02d, &hi_num, &lo_num) == 2) {
            area_state = (lo_num % 100) + (hi_num * 100);
        }
        EnbDocCore_SetAreaState(&world->doc_ptr->core, area_state);
    }

    for (i = 0; i < scene->dispatch_count; i++) {
        EnbGhostVoiceTarget *obj = (void *)scene->dispatch_items[i];
        obj->vtable->dispatch_msg(
            obj,
            0x4E20U,
            (s32)enb_pack_scene_msg_id((u32)msg_mode),
            0,
            0);
    }

    if (active == 0) {
        EnbWorldSceneMgr_Unregister(&world->scene_mgr, scene);
        EnbWorldSoundCore_StopAll(&world->sound_core, 0.0f);
    }

    EnbStreamAudioPlayer_BeginFadeOut(&app->stream_player, 0.0f);
}

void EnbGhostScene_UpdateDoorVisibility(void *scene_raw, void *view_obj, s32 hide_flag) {
    EnbGhostSceneState *scene = scene_raw;
    u8 *slot_base;

    if (scene->nav_count <= 0) {
        return;
    }

    slot_base = EnbDoorArray_GetByIndex(&scene->nav_data, 0);
    if (hide_flag != 0) {
        EnbDrawTargetPool_RemoveDoorRig(scene->target_pool, slot_base + 0x20, view_obj);
    } else {
        EnbDrawTargetPool_AddDoorRig(scene->target_pool, slot_base + 0x20, view_obj);
    }
}

void EnbGhostScene_RenderTargetPool(void *scene_raw, void *render_ctx, void *render_flags, void *render_param) {
    EnbGhostSceneState *scene = scene_raw;

    EnbDrawTargetPool_RenderScene(scene->target_pool, render_ctx, render_flags, render_param);
}
