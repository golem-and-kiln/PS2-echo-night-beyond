/* Sound-backed ghost VMD controller slots, TypeId ref-counting, and reverb region polling. */

#include "audio/ghost_vmd_ctrl.h"
#include "globals.h"
#include "game_protos.h"
#include <stdarg.h>

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

static void enb_ghost_vmd_ensure_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbBss_Buffer_312);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void enb_ghost_vmd_reset_slot(EnbGhostVmdSlotView *ctrl) {
    if (ctrl->sound_handle >= 0) {
        EnbEchoSoundSys_StopEmitter(gEnbEcho3_AppInstancePtr, (u32)ctrl->sound_handle);
        ctrl->sound_handle = -1;
    }
    ctrl->sound_handle = -1;
    ctrl->sound_id = 0;
    ctrl->timeout_armed = 0U;
    ctrl->keepalive_flag = 1U;
    ctrl->owner_ptr = NULL;
}

static s32 enb_ghost_vmd_is_looping_active(const EnbGhostVmdSlotView *ctrl) {
    const EnbAudioBankEntry *entry;

    if (ctrl->sound_handle < 0) {
        return 0;
    }
    entry = EnbEchoSoundSys_LookupBankEntry(gEnbEcho3_AppInstancePtr, ctrl->sound_id);
    return (entry != NULL && entry->loop_mode == 1U) ? 1 : 0;
}

static s32 enb_ghost_vmd_finish_play(EnbGhostVmdSlotView *ctrl, s32 handle, s32 sound_id, void *owner) {
    ctrl->sound_handle = handle;
    if (ctrl->sound_handle >= 0) {
        ctrl->sound_id = sound_id;
        ctrl->owner_ptr = owner;
        return 1;
    }
    return 0;
}

/* 0x001CA6F0 */
s32 EnbGhostVmdCtrlArray_Alloc(void *array_raw, s32 count, const char *fmt, ...) {
    EnbArrayStorage *arr = array_raw;
    va_list args;

    va_start(args, fmt);
    if (arr->owned != 0U) {
        CRT____destroy_new_array3(arr->data, EnbGhostVmdController_Destroy, EnbMi3Obj_DeleteThunk, 0);
        arr->owned = 0U;
    }
    arr->data = NULL;

    if (count <= 0) {
        arr->capacity = 0;
    } else {
        char tag_buf[32];
        const char *empty_str = kEnbStr_Empty;
        char *nul_slot;
        void *raw_mem;

        if (empty_str != NULL) {
            CRT__strncpy(tag_buf, empty_str, 0x1F);
            nul_slot = Crt_InternalHelper_091(tag_buf, 0x1F);
            *nul_slot = '\0';
        } else {
            nul_slot = Crt_InternalHelper_091(tag_buf, 0);
            *nul_slot = '\0';
        }

        if (fmt != NULL) {
            SCE__vsnprintf(tag_buf, 0x20, fmt, args);
            nul_slot = Crt_InternalHelper_091(tag_buf, 0x1F);
            *nul_slot = '\0';
        } else {
            nul_slot = Crt_InternalHelper_091(tag_buf, 0);
            *nul_slot = '\0';
        }

        enb_ghost_vmd_ensure_arena();
        raw_mem = EnbMemoryArena_AllocInSlotTagged(
            &gEnbMemoryArena,
            0U,
            (count * ENB_GHOST_VMD_CTRL_STRIDE) + 0x10,
            tag_buf);
        arr->data = CRT____construct_new_array(
            raw_mem,
            EnbGhostVmdCtrl_InitSlot,
            EnbGhostVmdController_Destroy,
            (u32)ENB_GHOST_VMD_CTRL_STRIDE,
            count);
        arr->capacity = count;
        arr->owned = 1U;
    }
    va_end(args);

    return (arr->data != NULL) ? 1 : 0;
}

/* 0x001CA8C0 */
void *EnbGhostVmdCtrl_InitSlot(void *ctrl_raw) {
    EnbGhostVmdSlotView *ctrl = ctrl_raw;

    ctrl->vtable = &kEnbMiBase_Vtable;
    ctrl->vtable = kEnbGhostVmdController_Vtable;
    ctrl->sound_handle = -1;
    ctrl->volume_scale = 1.0f;
    ctrl->ref_count = 0;
    ctrl->sound_handle = -1;
    ctrl->sound_id = 0;
    ctrl->timeout_armed = 0U;
    ctrl->keepalive_flag = 1U;
    ctrl->owner_ptr = NULL;
    return ctrl_raw;
}

/* 0x001CA910 */
void EnbReverbListener_UpdateActiveRegion(void *listener_raw) {
    const EnbReverbListenerView *listener = listener_raw;
    const EnbGhostSceneState *scene = listener->scene;
    const EnbReverbRegion *regions;
    s32 count;
    s32 i;

    if (scene == NULL) {
        return;
    }

    count = scene->env_layer_b.items.capacity;
    if (count <= 0) {
        return;
    }

    regions = scene->env_layer_b.items.data;
    for (i = 0; i < count; i++) {
        const EnbReverbRegion *region = &regions[i];

        if (listener->pos_x >= region->x_min &&
            listener->pos_x <= region->x_max &&
            listener->pos_z >= region->z_min &&
            listener->pos_z <= region->z_max) {
            EnbEchoSoundSys_SetActive(gEnbEcho3_AppInstancePtr, region->reverb_id);
            break;
        }
    }
}

/* 0x001CAA60 */
void EnbTypeId_ResetSlot(void *slot_raw) {
    EnbGhostVmdSlotView **slot_ptr = slot_raw;
    EnbGhostVmdSlotView *ctrl = *slot_ptr;
    void *sentinel_raw = kEnbTypeId_DefaultSentinel;

    if (ctrl != sentinel_raw) {
        enb_ghost_vmd_reset_slot(ctrl);
    }
}

/* 0x001CAAD0 */
void *EnbTypeId_GetDefault(void) {
    return kEnbTypeId_DefaultSentinel;
}

/* 0x001CAB00 */
void *EnbTypeId_AcquirePtr(void *ref_holder) {
    const EnbGhostVmdSlotView *ctrl = ref_holder;
    union {
        sptr flag;
        void *ptr;
    } ret;

    ret.flag = enb_ghost_vmd_is_looping_active(ctrl);
    return ret.ptr;
}

/* 0x001CAB70 */
void EnbTypeId_Release(void *type_desc) {
    EnbGhostVmdSlotView *ctrl = type_desc;

    ctrl->ref_count -= 1;
    if (ctrl->ref_count == 0) {
        if (enb_ghost_vmd_is_looping_active(ctrl) != 0) {
            enb_ghost_vmd_reset_slot(ctrl);
        }
    }
}

/* 0x001CAC40 */
void EnbGhostVmdCtrl_Cleanup(void *ctrl) {
    enb_ghost_vmd_reset_slot(ctrl);
}

/* 0x001CACA0 */
s32 EnbGhostVmdCtrl_Play2D(void *ctrl_raw, s32 sound_id, void *owner) {
    EnbGhostVmdSlotView *ctrl = ctrl_raw;
    s32 handle;

    enb_ghost_vmd_reset_slot(ctrl);
    handle = EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, sound_id, 1.0f);
    return enb_ghost_vmd_finish_play(ctrl, handle, sound_id, owner);
}

/* 0x001CAD60 */
s32 EnbGhostVmdCtrl_PlayTracked(void *ctrl_raw, s32 sound_id, const EnbVec4f *pos, void *owner) {
    EnbGhostVmdSlotView *ctrl = ctrl_raw;
    s32 handle;

    enb_ghost_vmd_reset_slot(ctrl);
    handle = EnbEchoSoundSys_PlayEntryTracked(gEnbEcho3_AppInstancePtr, sound_id, pos, 1.0f);
    return enb_ghost_vmd_finish_play(ctrl, handle, sound_id, owner);
}

/* 0x001CAE30 */
s32 EnbGhostVmdCtrl_PlaySpatial(void *ctrl_raw, s32 sound_id, const EnbVec4f *pos, void *owner) {
    EnbGhostVmdSlotView *ctrl = ctrl_raw;
    s32 handle;

    enb_ghost_vmd_reset_slot(ctrl);
    handle = EnbEchoSoundSys_PlayEntrySpatial(gEnbEcho3_AppInstancePtr, sound_id, pos, 1.0f);
    return enb_ghost_vmd_finish_play(ctrl, handle, sound_id, owner);
}

/* 0x001CAF00 */
s32 EnbGhostVmdCtrlAlt_NoopSlot03(void *ctrl_raw) {
    (void)ctrl_raw;
    return 0;
}

/* 0x001CAF10 */
s32 EnbGhostVmdCtrlAlt_NoopSlot01(void *ctrl_raw) {
    (void)ctrl_raw;
    return 0;
}

/* 0x001CAF20 */
void *EnbGhostVmdCtrlAlt_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostVmdSlotView *ctrl = self_raw;

    if (ctrl == NULL) {
        return NULL;
    }

    ctrl->vtable = gEnbData_Table_305;
    ctrl->vtable = kEnbGhostVmdController_Vtable;
    enb_ghost_vmd_reset_slot(ctrl);
    ctrl->vtable = &kEnbMiBase_Vtable;

    if (delete_flag > 0) {
        enb_ghost_vmd_ensure_arena();
        EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, ctrl);
    }
    return ctrl;
}
