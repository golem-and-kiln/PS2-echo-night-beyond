#include "audio/sfx_manager.h"

#include <stdarg.h>

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

static void enb_sfx_mgr_format_tag(char *dst, const char *fmt, va_list args) {
    char *nul_slot;

    CRT__strncpy(dst, kEnbStr_Empty, 31);
    nul_slot = Crt_InternalHelper_091(dst, 31);
    *nul_slot = '\0';
    if (fmt != NULL) {
        SCE__vsnprintf(dst, 32, fmt, args);
        nul_slot = Crt_InternalHelper_091(dst, 31);
        *nul_slot = '\0';
    } else {
        nul_slot = Crt_InternalHelper_091(dst, 0);
        *nul_slot = '\0';
    }
}

static f32 enb_sfx_wrap_angle_pi(f32 angle) {
    f32 two_pi = kEnbMath_TwoPiF32;
    f32 pi = kEnbMath_PiF32;
    s32 q = (s32)(angle / two_pi);
    f32 rem = angle - (two_pi * (f32)q);

    if (rem > pi) {
        rem -= two_pi;
    } else if (rem < -pi) {
        rem += two_pi;
    }
    return rem;
}

static void enb_sfx_bind_handle_target(void *out_handle, EnbRefCountedTarget *target) {
    EnbRefCountedTarget **slot = out_handle;

    if (target != NULL) {
        *slot = target;
        target->ref_count++;
    }
}

static void enb_sfx_init_ring_slot(void *slot_raw, const void *vt_init, const void *vt_final) {
    u8 *slot = slot_raw;
    const void **vt_ptr = slot_raw;
    void *ptr_field_raw = slot + 0x04;
    void **ptr_field = ptr_field_raw;
    void *cnt_raw = slot + 0x08;
    u32 *cnt_field = cnt_raw;
    void *cap_raw = slot + 0x0C;
    u32 *cap_field = cap_raw;

    *vt_ptr = vt_init;
    *ptr_field = slot + 0x10;
    *cnt_field = 0U;
    *cap_field = 0x40U;
    *vt_ptr = vt_final;
}

/* 0x001CE020 */
void EnbSfxManager_InitHook(void *sfx_mgr) {
    (void)sfx_mgr;
}

/* 0x001CE0E0 */
void EnbSfxManager_StepHook(void *sfx_mgr, f32 width, f32 height) {
    (void)sfx_mgr;
    (void)width;
    (void)height;
}

/* 0x001CE0F0 */
void EnbGhostActiveMgr_Cleanup(void *mgr) {
    EnbSfxManagerState *sfx_mgr = mgr;

    if (sfx_mgr->emitter_storage.owned != 0U) {
        CRT____destroy_new_array3(
            sfx_mgr->emitter_storage.data,
            EnbSfxEmitter_Destroy,
            EnbGhostLayout_DeleteArrayElemSlot1,
            0);
        sfx_mgr->emitter_storage.owned = 0U;
    }
    sfx_mgr->emitter_storage.data = NULL;
    sfx_mgr->emitter_storage.capacity = 0;
    EnbGhostActiveSlot_Cleanup(&sfx_mgr->bank_14);
}

/* 0x001CE150 */
void EnbSfxManager_LoadBank(void *sfx_mgr) {
    EnbSfxManagerState *mgr = sfx_mgr;
    EnbTaggedTaskDescriptor task_desc;
    void *mem_scope = NULL;
    char path_buf[0x110];

    EnbGhostActiveMgr_Cleanup(mgr);

    EnbMemTracker_TagPtr(&mem_scope, kEnbStr_SFX_2);
    EnbPathStatic_Format(path_buf, 2, kEnbStr_SfxData_bnd);
    EnbFileBindHandle_LoadFromFs(&mgr->bnd_buf_3c, path_buf);

    EnbTaggedTaskDescriptor_Init(&task_desc, (u32)(uptr)&mgr->bnd_buf_3c, 0U);
    EnbStackVm_PushWord(&gEnbScene_TaskVm, (u32)(uptr)&task_desc);
    EnbSfxDataBank_LoadResources(&mgr->bank_14);
    EnbStackVm_PopWord(&gEnbScene_TaskVm);

    task_desc.vtable_address = &kEnbMiBase_Vtable;
    EnbMemTracker_DetachScope(&mem_scope, -1);
    EnbSfxManager_AllocEmitterPool(&mgr->emitter_storage, 4, kEnbStr_SfxEmitter);
}

/* 0x001CE240 */
s32 EnbSfxManager_AllocEmitterPool(EnbArrayStorage *storage, s32 count, const char *fmt, ...) {
    va_list args;

    va_start(args, fmt);
    if (storage->owned != 0U) {
        CRT____destroy_new_array3(
            storage->data,
            EnbSfxEmitter_Destroy,
            EnbGhostLayout_DeleteArrayElemSlot1,
            0);
        storage->owned = 0U;
    }
    storage->data = NULL;
    storage->capacity = 0;

    if (count > 0) {
        char tag_buf[64];
        void *raw_mem;

        enb_sfx_mgr_format_tag(tag_buf, fmt, args);
        if (gEnbMemoryArena_Initialized == 0U) {
            EnbMemoryArena_Construct(&gEnbMemoryArena);
            Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbBss_Buffer_319);
            gEnbMemoryArena_Initialized = 1U;
        }
        raw_mem = EnbMemoryArena_AllocInSlotTagged(
            &gEnbMemoryArena,
            1U,
            (count * 0xB28) + 0x10,
            tag_buf);
        storage->data = CRT____construct_new_array(
            raw_mem,
            EnbSfxEmitter_Construct,
            EnbSfxEmitter_Destroy,
            0xB28U,
            count);
        storage->capacity = count;
        storage->owned = 1U;
    }
    va_end(args);
    return (storage->data != NULL) ? 1 : 0;
}

/* 0x001CE410 */
void *EnbSfxEmitter_Construct(void *emitter_raw) {
    u8 *emitter = emitter_raw;
    const void **vt_00 = emitter_raw;

    *vt_00 = kEnbGhostVmdSlotA_Vtable;
    *vt_00 = kEnbSfxEmitter_Vtable;
    enb_sfx_init_ring_slot(emitter + 0x08, kEnbGhostVmdSlotB_Vtable, kEnbGhostVmdSlotC_Vtable);
    enb_sfx_init_ring_slot(emitter + 0x118, kEnbGhostVmdSlotD_Vtable, kEnbGhostVmdSlotE_Vtable);
    EnbSfxEmitter_ResetFields(emitter_raw);
    return emitter_raw;
}

/* 0x001CE4B0 */
void EnbSfxActiveSlot_InitHook(void *slot_obj) {
    (void)slot_obj;
}

/* 0x001CEF20 */
void *EnbSfxHandle_AcquireDir(
    void *out_handle,
    const void *sfx_bank,
    s32 sfx_id,
    void *emitter,
    const void *pos_vec,
    const void *rot_vec) {
    const void *const *bank_ptr = sfx_bank;
    const void *bank = *bank_ptr;

    if (bank == NULL) {
        EnbSfxHandle_Clear(out_handle);
    } else {
        EnbRefCountedTarget *target =
            EnbSfxBank_SpawnEmitter(bank, sfx_id, pos_vec, rot_vec, emitter);
        enb_sfx_bind_handle_target(out_handle, target);
    }
    return out_handle;
}

/* 0x001CEF90 */
void EnbSfxHandle_Clear(void *handle_raw) {
    void **slot = handle_raw;
    *slot = NULL;
}

/* 0x001CEFA0 */
void EnbSfxHandle_Acquire(void *out_handle, const void *sfx_bank, s32 mode, void *sfx_emitter) {
    const void *const *bank_ptr = sfx_bank;
    const void *bank = *bank_ptr;
    void **slot = out_handle;
    const u8 *em = sfx_emitter;
    const void *vx_raw = em + 0x20;
    const void *vz_raw = em + 0x28;
    const f32 *vx = vx_raw;
    const f32 *vz = vz_raw;
    EnbVec3f rot;
    EnbRefCountedTarget *target;

    if (bank == NULL) {
        *slot = NULL;
        return;
    }

    rot.x = 0.0f;
    rot.y = enb_sfx_wrap_angle_pi(Crt_InternalHelper_763(*vx, *vz));
    rot.z = 0.0f;

    target = EnbSfxBank_SpawnEmitter(bank, mode, em + 0x30, &rot, NULL);
    enb_sfx_bind_handle_target(out_handle, target);
}

/* 0x001CF0E0 */
void EnbSfxHandle_PlayAt(void *out_handle, void *emitter, s32 mode, const void *pos_vec, f32 delay) {
    void *const *bank_ptr = emitter;
    void *bank = *bank_ptr;
    void **slot = out_handle;
    EnbVec3f rot;
    EnbRefCountedTarget *target;

    if (bank == NULL) {
        *slot = NULL;
        return;
    }

    rot.x = 0.0f;
    rot.y = delay;
    rot.z = 0.0f;

    target = EnbSfxBank_SpawnEmitter(bank, mode, pos_vec, &rot, NULL);
    enb_sfx_bind_handle_target(out_handle, target);
}

/* 0x001CF150 */
void EnbRefCountedHandle_Release(void *handle_slot) {
    EnbRefCountedTarget **slot = handle_slot;
    EnbRefCountedTarget *target = *slot;

    if (target != NULL) {
        target->ref_count--;
        if (target->ref_count < 0 && (kEnbRoData_Table_65[0] & 0xFFU) != 0U) {
            s32 keep = EnbDebug_AssertPrompt(
                kEnbStr_EN3_SfxEmitter_h_2,
                0x25,
                kEnbStr_SfxEmitter_RefCount_d,
                target->ref_count);
            kEnbRoData_Table_65[0] =
                (kEnbRoData_Table_65[0] & ~0xFFU) | (((keep & 0xFF) == 1) ? 1U : 0U);
        }
        *slot = NULL;
    }
}

/* 0x001CF1D0 */
void EnbSfxEmitter_AttachHandle(void *emitter_slot, void *handle) {
    EnbRefCountedTarget **dst = emitter_slot;
    EnbRefCountedTarget **src = handle;

    if (*dst != NULL) {
        (*dst)->ref_count--;
        *dst = NULL;
    }
    *dst = *src;
    if (*dst != NULL) {
        (*dst)->ref_count++;
    }
}

/* 0x001CF250 */
void EnbSfxEmitter_DetachAndRelease(void *handle_slot) {
    EnbRefCountedTarget **slot = handle_slot;
    EnbRefCountedTarget *target = *slot;

    if (target != NULL) {
        EnbSfxEmitter_StopRecursive(target, 1);
        target = *slot;
        target->ref_count--;
        *slot = NULL;
    }
}

/* 0x001CF2A0 */
void *EnbRefCountedTarget_Init(void *target_handle) {
    void **slot = target_handle;
    *slot = NULL;
    return target_handle;
}

/* 0x001CF2B0 */
void EnbSfxTag_EnqueueProjected(void *tag_raw, s32 unused_slot, void *payload, const EnbVec4f *pos) {
    EnbSfxTagWrapper *wrap = tag_raw;
    (void)unused_slot;
    EnbDrawZOrderTable_EnqueueProjected(wrap->target_04, 0, payload, pos);
}

/* 0x001CF2C0 */
void EnbSfxTag_EnqueueDirect(void *tag_raw, s32 unused_slot, void *payload) {
    EnbSfxTagWrapper *wrap = tag_raw;
    (void)unused_slot;
    EnbDrawZOrderTable_EnqueueDirect(wrap->target_04, 0, payload, 0);
}

/* 0x001CF2D0 */
void EnbSfxAudioTag_EnqueueProjected(void *tag_raw, s32 slot_id, void *payload, const EnbVec4f *pos) {
    EnbSfxTagWrapper *wrap = tag_raw;

    if (gEnbGp_State_308 == 1U) {
        u8 *scene = wrap->target_04;
        EnbDrawZOrderTable_EnqueueProjected(scene + 0x2A20, slot_id + 0xF, payload, pos);
    }
}

/* 0x001CF310 */
void EnbSfxAudioTag_EnqueueDirect(void *tag_raw, s32 slot_id, void *payload) {
    EnbSfxTagWrapper *wrap = tag_raw;

    if (gEnbGp_State_308 == 1U) {
        u8 *scene = wrap->target_04;
        EnbDrawZOrderTable_EnqueueDirect(scene + 0x2A20, slot_id + 0xF, payload, 0);
    }
}
