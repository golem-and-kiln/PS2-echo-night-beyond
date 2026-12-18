#include "audio/sfx_bank_loader.h"

#include <stdarg.h>

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

static void enb_sfx_bank_format_tag(char *dst, const char *fmt, va_list args) {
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

/* 0x001CE4C0 */
void EnbSfxDataBank_LoadResources(void *bank_raw) {
    EnbSfxDataBank *bank = bank_raw;
    EnbHeapScopeGuard guard;
    EnbFileSystemObj *fs;
    const void *fs_vt_raw;
    const EnbFileSystemExVtable *fs_vt;
    void *mem_scope_mdl = NULL;
    void *mem_scope_tex = NULL;
    void *mem_scope_cfg = NULL;
    const void *tag_mdl_raw = kEnbRoData_Table_2106;
    const void *tag_tex_raw = kEnbRoData_Table_2107;
    const void *tag_cfg_raw = kEnbRoData_Table_2108;
    const char *tag_mdl = tag_mdl_raw;
    const char *tag_tex = tag_tex_raw;
    const char *tag_cfg = tag_cfg_raw;
    char path_buf[0x110];
    s32 i;

    EnbHeapScopeGuard_Init(&guard, 3, 1);
    fs = *gEnbFileSystem_ActivePtr;
    fs_vt_raw = fs->vtable;
    fs_vt = fs_vt_raw;

    EnbMemTracker_TagPtr(&mem_scope_mdl, tag_mdl);
    EnbSfxDataBank_AllocModelArray(&bank->mdl_storage, 0x40, kEnbStr_SfxMdl);
    {
        u8 *mdl_bytes = bank->mdl_storage.data;
        for (i = 0; i < bank->mdl_storage.capacity; i++) {
            EnbPathStatic_Format(path_buf, 3, kEnbStr_sfx_model_sfx_m_03d_sfx_, i, i);
            if (fs_vt->file_exists(fs, path_buf) != 0) {
                void *slot_raw = mdl_bytes + (i * 0xAF8);
                EnbSfxVmdSlotObj *slot_obj = slot_raw;
                slot_obj->vtable->load_mlt(slot_obj, path_buf);
            }
        }
    }
    EnbMemTracker_DetachScope(&mem_scope_mdl, -1);

    EnbMemTracker_TagPtr(&mem_scope_tex, tag_tex);
    EnbSfxDataBank_AllocTexArray(&bank->tex_storage, 0x80, kEnbStr_SfxTex);
    {
        EnbTextureBank *tex_slots = bank->tex_storage.data;
        for (i = 0; i < bank->tex_storage.capacity; i++) {
            EnbPathStatic_Format(path_buf, 3, kEnbStr_sfx_sprite_sfx_s_03d_sfx, i, i);
            if (fs_vt->file_exists(fs, path_buf) != 0) {
                EnbTextureBank_LoadFromBnd(&tex_slots[i], path_buf);
            }
        }
    }
    EnbMemTracker_DetachScope(&mem_scope_tex, -1);

    EnbMemTracker_TagPtr(&mem_scope_cfg, tag_cfg);
    EnbSoundParamArray_Alloc(&bank->cfg_storage, 0x100, kEnbStr_TMemory_d_10, 0x100);
    {
        EnbOwnedMemBuf *configs = bank->cfg_storage.data;
        for (i = 0; i < bank->cfg_storage.capacity; i++) {
            EnbPathStatic_Format(path_buf, 3, kEnbStr_sfx_sfx_03d_bin, i);
            if (fs_vt->file_exists(fs, path_buf) != 0) {
                if (fs_vt->load_file(fs, &configs[i], path_buf, 1) != 0) {
                    EnbSfxBank_Relocate(configs[i].data, (u32)(i));
                }
            }
        }
    }
    EnbMemTracker_DetachScope(&mem_scope_cfg, -1);

    EnbHeapScopeGuard_Destroy(&guard, -1);
}

/* 0x001CE750 */
s32 EnbSfxDataBank_AllocTexArray(EnbArrayStorage *storage, s32 count, const char *fmt, ...) {
    va_list args;

    va_start(args, fmt);
    if (storage->owned != 0U) {
        CRT____destroy_new_array(storage->data, EnbSceneTable7c_Destroy);
        storage->owned = 0U;
    }
    storage->data = NULL;
    storage->capacity = 0;

    if (count > 0) {
        char tag_buf[64];
        void *raw_mem;

        enb_sfx_bank_format_tag(tag_buf, fmt, args);
        raw_mem = EnbMemoryArena_OpNew((u32)((count << 6) + 0x10), tag_buf);
        storage->data = CRT____construct_new_array(
            raw_mem,
            EnbGhostRenderSub78_Construct,
            EnbSceneTable7c_Destroy,
            0x40U,
            count);
        storage->capacity = count;
        storage->owned = 1U;
    }
    va_end(args);
    return (storage->data != NULL) ? 1 : 0;
}

/* 0x001CE8B0 */
s32 EnbSfxDataBank_AllocModelArray(EnbArrayStorage *storage, s32 count, const char *fmt, ...) {
    va_list args;

    va_start(args, fmt);
    if (storage->owned != 0U) {
        CRT____destroy_new_array3(
            storage->data,
            EnbSceneVmdModelSlot_Destroy,
            EnbMi3Obj_DeleteThunk,
            0);
        storage->owned = 0U;
    }
    storage->data = NULL;
    storage->capacity = 0;

    if (count > 0) {
        char tag_buf[64];
        void *raw_mem;

        enb_sfx_bank_format_tag(tag_buf, fmt, args);
        if (gEnbMemoryArena_Initialized == 0U) {
            EnbMemoryArena_Construct(&gEnbMemoryArena);
            Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbBss_Buffer_318);
            gEnbMemoryArena_Initialized = 1U;
        }
        raw_mem = EnbMemoryArena_AllocInSlotTagged(
            &gEnbMemoryArena,
            0U,
            (count * 0xAF8) + 0x10,
            tag_buf);
        storage->data = CRT____construct_new_array(
            raw_mem,
            EnbSfxVmdModelSlot_Construct,
            EnbSceneVmdModelSlot_Destroy,
            0xAF8U,
            count);
        storage->capacity = count;
        storage->owned = 1U;
    }
    va_end(args);
    return (storage->data != NULL) ? 1 : 0;
}

/* 0x001CEA80 */
void *EnbSfxVmdModelSlot_Construct(void *slot_raw) {
    u8 *slot = slot_raw;
    const void **vt_00 = slot_raw;
    void *prefix_raw = slot + 0x970;
    const void **vt_970 = prefix_raw;
    u32 *flag_e8 = NULL;
    void *flag_e8_raw = slot + 0xE8;

    EnbApp_SetMiBaseVtable(slot_raw);
    *vt_00 = &kEnbSceneDataLoader_BaseVtable;

    EnbSceneLinkCursor_Init(slot + 0x04);
    EnbSceneLinkCursor_Init(slot + 0x14);
    EnbSceneLinkCursor_Init(slot + 0x24);
    EnbSceneLinkCursor_Init(slot + 0x34);
    EnbHitEmptyHeaderRef_Init(slot + 0x44);
    EnbSceneArchiveSlot_Construct(slot + 0x48);
    EnbGhostRenderSub78_Construct(slot + 0x78);

    EnbModelEmptyResSlot_Construct(slot + 0xB8);
    EnbModelEmptyResSlot_Construct(slot + 0xC4);
    EnbModelEmptyResSlot_Construct(slot + 0xD0);
    EnbModelEmptyResSlot_Construct(slot + 0xDC);

    EnbVmdCtrlTemp_Construct(slot + 0xEC);
    EnbVmdCtrlAltObj_Construct(slot + 0x1FC);
    EnbVmdCtrlTemp_Construct(slot + 0x30C);
    EnbVmdCtrlAlt3_Construct(slot + 0x41C);
    EnbVmdCtrlMapObj_Construct(slot + 0x52C);
    EnbVmdCtrlAltMesh_Construct(slot + 0x63C);
    EnbVmdCtrlObj_Construct(slot + 0x74C);
    EnbVmdCtrlMain_Construct(slot + 0x85C);

    flag_e8 = flag_e8_raw;
    *flag_e8 = 0U;
    *vt_00 = kEnbSceneVmdModelSlot_Vtable;

    EnbVmdEffectPrefix_Init(prefix_raw);
    *vt_970 = kEnbSceneVmdModelBase_Vtable;
    return slot_raw;
}

/* 0x001CEB80 */
void *EnbSceneVmdModelBase_Construct(void *slot_raw, s16 arena_reg) {
    if (slot_raw != NULL) {
        u8 *slot = slot_raw;
        const void **vt_00 = slot_raw;

        *vt_00 = kEnbSceneVmdModelBase_Vtable;
        *vt_00 = kEnbSceneVmdEffectObj_Vtable;
        EnbSceneResourceEntry_Destroy(slot + 0x110, -1);
        EnbVmdObject_Destroy(slot_raw, 0);

        if (arena_reg > 0) {
            if (gEnbMemoryArena_Initialized == 0U) {
                EnbMemoryArena_Construct(&gEnbMemoryArena);
                Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbBss_Buffer_318);
                gEnbMemoryArena_Initialized = 1U;
            }
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, slot_raw);
        }
    }
    return slot_raw;
}

/* 0x001CEC50 */
void *EnbSfxDataBank_GetConfigPtr(void *bank_raw, u32 index) {
    EnbSfxDataBank *bank = bank_raw;

    if (index < (u32)bank->cfg_storage.capacity) {
        EnbOwnedMemBuf *configs = bank->cfg_storage.data;
        if ((s32)configs[index].size > 0) {
            return configs[index].data;
        }
    }
    return NULL;
}

/* 0x001CEC90 */
EnbTextureBank *EnbSfxDataBank_GetTexPtr(void *bank_raw, u32 index) {
    EnbSfxDataBank *bank = bank_raw;

    if (index < (u32)bank->tex_storage.capacity) {
        EnbTextureBank *tex_slots = bank->tex_storage.data;
        return &tex_slots[index];
    }
    return NULL;
}

/* 0x001CECC0 */
void *EnbSfxDataBank_GetModelPtr(void *bank_raw, u32 index) {
    EnbSfxDataBank *bank = bank_raw;

    if (index < (u32)bank->mdl_storage.capacity) {
        u8 *mdl_bytes = bank->mdl_storage.data;
        return mdl_bytes + (index * 0xAF8U);
    }
    return NULL;
}

/* 0x001CECF0 */
void EnbGhostActiveSlot_Cleanup(void *slot) {
    EnbSfxDataBank *bank = slot;
    EnbOwnedMemBuf *configs = bank->cfg_storage.data;
    u8 *mdl_bytes = bank->mdl_storage.data;
    EnbTextureBank *tex_slots = bank->tex_storage.data;
    s32 i;

    for (i = 0; i < bank->cfg_storage.capacity; i++) {
        EnbOwnedMemBuf_Clear(&configs[i]);
    }
    for (i = 0; i < bank->mdl_storage.capacity; i++) {
        void *mdl_raw = mdl_bytes + (i * 0xAF8);
        EnbSfxVmdSlotObj *mdl_obj = mdl_raw;
        mdl_obj->vtable->cleanup(mdl_obj);
    }
    for (i = 0; i < bank->tex_storage.capacity; i++) {
        EnbTextureBank_Clear(&tex_slots[i]);
    }
}
