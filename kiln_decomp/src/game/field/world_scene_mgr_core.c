#include "common.h"
#include "types/all_types.h"
#include "globals.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

#include "game_protos.h"
#include "field/world_scene_mgr_core.h"

static void enb_world_scene_mgr_release_slots(EnbWorldSceneMgrView *mgr_view) {
    s32 i;

    for (i = 0; i < mgr_view->count; i++) {
        EnbGhostVmdSlotView *slot = &mgr_view->slots[i];

        if (slot->sound_handle >= 0) {
            EnbEchoSoundSys_StopEmitter(gEnbEcho3_AppInstancePtr, (u32)slot->sound_handle);
            slot->sound_handle = -1;
        }
        slot->sound_handle = -1;
        slot->sound_id = 0;
        slot->timeout_armed = 0U;
        slot->keepalive_flag = 1U;
        slot->owner_ptr = NULL;
    }

    if (mgr_view->owned_slots != 0U) {
        CRT____destroy_new_array3(mgr_view->slots, EnbGhostVmdController_Destroy, EnbMi3Obj_DeleteThunk, 0);
        mgr_view->owned_slots = 0U;
    }
    mgr_view->slots = NULL;
    mgr_view->count = 0;
    mgr_view->active_scene_10 = NULL;
    sceVu0UnitMatrix(&mgr_view->listener_mat_20);
}

/* 0x001CA080 */
void EnbWorldSceneMgr_ConstructTail(void *mgr_obj) {
    (void)mgr_obj;
}

/* 0x001CA090 */
void EnbWorldSceneMgr_Unregister(void *mgr, void *scene) {
    EnbWorldSceneMgrView *mgr_view = mgr;
    EnbEcho3AudioApp *audio_app = gEnbEcho3_AppInstancePtr;
    s32 i;

    for (i = 0; i < mgr_view->count; i++) {
        EnbGhostVmdSlotView *slot = &mgr_view->slots[i];

        if (slot->owner_ptr == scene) {
            if (slot->sound_handle >= 0) {
                EnbEchoSoundSys_StopEmitter(gEnbEcho3_AppInstancePtr, (u32)slot->sound_handle);
                slot->sound_handle = -1;
            }
            slot->sound_handle = -1;
            slot->sound_id = 0;
            slot->timeout_armed = 0U;
            slot->keepalive_flag = 1U;
            slot->owner_ptr = NULL;
        }
    }

    if (audio_app != NULL) {
        EnbStreamAudioPlayer_BeginFadeOut(&audio_app->stream_player, 0.0f);
    }
    EnbEchoSoundSys_SetStreamMasterVol(gEnbEcho3_AppInstancePtr, 1.0f);
}

/* 0x001CA180 */
s32 EnbWorld_FindSceneIdByCode(void *out_id, void *world_sub, s32 code, s32 mode) {
    const EnbWorldSceneCodePool *pool = world_sub;
    void *sentinel_raw = kEnbTypeId_DefaultSentinel;
    void **out_slot = out_id;
    EnbWorldSceneCodeSlot *selected = sentinel_raw;
    EnbWorldSceneCodeSlot *bound;
    s32 matched;
    s32 i;

    for (i = 0; i < pool->count; i++) {
        EnbWorldSceneCodeSlot *slot = &pool->items[i];

        if (slot->ref_count <= 0 && slot->active_state < 0) {
            selected = slot;
            break;
        }
    }

    matched = selected->vtable->find_by_code(selected, code, mode);
    if (matched == 0) {
        selected = sentinel_raw;
    }

    *out_slot = selected;
    bound = *out_slot;
    bound->ref_count += 1;
    return matched;
}

/* 0x001CA3F0 */
void EnbWorldSceneMgr_Update(void *mgr_obj) {
    EnbWorldSceneMgrView *mgr_view = mgr_obj;
    s32 i;

    for (i = 0; i < mgr_view->count; i++) {
        EnbGhostVmdSlotView *slot = &mgr_view->slots[i];
        void *active_scene = NULL;

        if (slot->timeout_armed != 0U) {
            active_scene = mgr_view->active_scene_10;
            if (slot->keepalive_flag == 0U) {
                if (slot->sound_handle >= 0) {
                    EnbEchoSoundSys_StopEmitter(gEnbEcho3_AppInstancePtr, (u32)slot->sound_handle);
                    slot->sound_handle = -1;
                }
                slot->sound_handle = -1;
                slot->sound_id = 0;
                slot->timeout_armed = 0U;
                slot->keepalive_flag = 1U;
                slot->owner_ptr = NULL;
            }
            slot->keepalive_flag = 0U;
        }

        if (slot->sound_handle >= 0) {
            void *snd_app = gEnbEcho3_AppInstancePtr;

            if (EnbEchoSoundSys_IsEmitterActive(snd_app, (u32)slot->sound_handle) != 0) {
                s16 vol = (slot->owner_ptr != NULL && slot->owner_ptr == active_scene) ? 0 : 0x7F;
                EnbEchoSoundSys_SetEmitterVolume(snd_app, (u32)slot->sound_handle, vol);
            } else {
                slot->sound_handle = -1;
            }
        }
    }

    EnbReverbListener_UpdateActiveRegion(&mgr_view->active_scene_10);
    EnbEchoSoundSys_SetListenerMatrix(gEnbEcho3_AppInstancePtr, &mgr_view->listener_mat_20);
}

/* 0x001CA530 */
void EnbWorldSceneMgr_Cleanup(void *mgr) {
    EnbWorldSceneMgrView *mgr_view = mgr;

    enb_world_scene_mgr_release_slots(mgr_view);
}

/* 0x001CA600 */
void EnbWorldSceneMgr_Init(void *mgr_obj, s32 capacity) {
    EnbWorldSceneMgrView *mgr_view = mgr_obj;

    enb_world_scene_mgr_release_slots(mgr_view);
    EnbGhostVmdCtrlArray_Alloc(mgr_view, capacity, kEnbStr_m_aSoundObj);
}

/* 0x001CA9E0 */
s32 EnbWorldSceneMgr_GetSpawnPose(void *pose_out, void *voice_sub) {
    EnbWorldMgrSpawnPoseOut *dst = pose_out;
    const EnbWorldVoicePoseView *src = voice_sub;

    dst->cam_tag = src->cam_tag_10;
    sceVu0CopyMatrix(&dst->mat, &src->spawn_mat_1540);
    return (s32)(sptr)pose_out;
}
