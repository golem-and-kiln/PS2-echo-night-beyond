/* Scene reverb region INI loader, region table allocator, and SFX reverb dispatch. */

#include <stdarg.h>
#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif
#include "game_protos.h"
#include "audio/reverb_region.h"

static void enb_copy_bounded_str(char *dst, const char *src, s32 max_len) {
    char *nul_slot;

    if (src != NULL) {
        CRT__strncpy(dst, src, max_len);
        nul_slot = Crt_InternalHelper_091(dst, max_len);
        *nul_slot = '\0';
    } else {
        nul_slot = Crt_InternalHelper_091(dst, 0);
        *nul_slot = '\0';
    }
}

static void enb_reverb_parser_teardown(EnbIniTextParser *parser) {
    const void *vt_buf = kEnbReverbIniBuf_Vtable;
    const void *vt_link = kEnbSceneLinkCursor_Vtable;

    parser->stream.text_stream.vtable_word = (u32)(uptr)kEnbIniParser_Vtable;
    parser->tail_buf.vtable = vt_buf;
    EnbOwnedMemBuf_Clear(&parser->tail_buf);
    parser->tail_buf.vtable = vt_link;
    EnbOwnedMemBuf_Clear(&parser->tail_buf);
    parser->stream.byte_queue.vtable_word = (u32)(uptr)kEnbIniParser_StreamVtable;
    EnbByteQueueStorage_Reset(&parser->stream.byte_queue);
}

/* 0x00175790 */
s32 EnbReverbRegionTable_LoadIni(EnbReverbRegionTable *table, const char *ini_path) {
    EnbIniTextParser parser;
    const void *raw_fs_vt = (*gEnbFileSystem_ActivePtr)->vtable;
    const EnbFileSystemExVtable *fs_vt = raw_fs_vt;
    const void *vt_link = kEnbSceneLinkCursor_Vtable;
    const void *vt_buf = kEnbReverbIniBuf_Vtable;
    s32 region_count;
    s32 idx;

    parser.stream.text_stream.vtable_word = (u32)(uptr)kEnbIniParser_StreamVtable;
    EnbTextStreamStorage_Reset(&parser.stream.text_stream);
    parser.stream.text_stream.vtable_word = (u32)(uptr)kEnbIniParser_Vtable;
    parser.tail_buf.vtable = vt_link;
    parser.tail_buf.data = NULL;
    parser.tail_buf.size = 0U;
    parser.tail_buf.owned = 0U;
    parser.tail_buf.vtable = vt_buf;
    EnbIniTextParser_ResetCursor(&parser);

    if (fs_vt->file_exists(*gEnbFileSystem_ActivePtr, ini_path) == 0) {
        enb_reverb_parser_teardown(&parser);
        return 0;
    }

    if ((u8)EnbIniParser_OpenFile(&parser, ini_path, 1) == 0U) {
        enb_reverb_parser_teardown(&parser);
        return 0;
    }

    EnbIniParser_SelectSection(&parser, kEnbStr_REVERB_REGION, 0);
    region_count = (s32)EnbIniParser_GetU8(&parser, NULL, kEnbStr_REGION_NUM);
    EnbReverbRegionTable_AllocRegions(&table->storage, region_count, kEnbStr_m_aReverb);

    for (idx = 0; idx < region_count; idx++) {
        char scene_key[16];
        EnbReverbRegion *region = &table->storage.regions[idx];
        const char *name_val;
        f32 x_min;
        f32 x_max;
        f32 z_min;
        f32 z_max;

        CRT__strncpy(scene_key, kEnbStr_ReverbDefaultEmpty, 15);
        *EnbStr_AdvanceBytes(scene_key, 15) = '\0';
        EnbString_Format(scene_key, kEnbStr_SCENE_d_2, idx);
        EnbIniParser_SelectSection(&parser, kEnbStr_REVERB_REGION_d, idx);

        region->reverb_id = (s32)EnbIniParser_GetU8(&parser, NULL, kEnbStr_REVERB_ID);
        x_min = EnbIniParser_GetF32(&parser, NULL, kEnbStr_X_MIN, 0.0f);
        x_max = EnbIniParser_GetF32(&parser, NULL, kEnbStr_X_MAX, 0.0f);
        z_min = EnbIniParser_GetF32(&parser, NULL, kEnbStr_Z_MIN, 0.0f);
        z_max = EnbIniParser_GetF32(&parser, NULL, kEnbStr_Z_MAX, 0.0f);

        region->x_min = x_min;
        region->z_min = z_min;
        region->x_max = x_max;
        region->z_max = z_max;

        name_val = EnbIniParser_GetString(&parser, kEnbStr_reverb, kEnbStr_NAME);
        enb_copy_bounded_str(region->name, name_val, 31);
    }

    enb_reverb_parser_teardown(&parser);
    return table->storage.count;
}

/* 0x00175B40 */
s32 EnbReverbRegionTable_AllocRegions(
    EnbReverbRegionArray *storage,
    s32 region_count,
    const char *tag_fmt,
    ...) {
    va_list args;

    va_start(args, tag_fmt);
    if (storage->owned != 0U) {
        if (storage->regions != NULL) {
            void *raw_regions = storage->regions;
            EnbNewArrayHeader *hdr = raw_regions;
            EnbMemoryArena_Delete(hdr - 1);
        }
        storage->owned = 0U;
    }
    storage->regions = NULL;
    storage->count = 0;

    if (region_count > 0) {
        char tag_buf[64];
        void *raw_mem;

        enb_copy_bounded_str(tag_buf, kEnbStr_Empty, 31);
        if (tag_fmt != NULL) {
            char *nul_slot;
            SCE__vsnprintf(tag_buf, 32, tag_fmt, args);
            nul_slot = Crt_InternalHelper_091(tag_buf, 31);
            *nul_slot = '\0';
        } else {
            char *nul_slot = Crt_InternalHelper_091(tag_buf, 0);
            *nul_slot = '\0';
        }

        raw_mem = EnbMemoryArena_OpNew(
            (u32)(region_count * (s32)sizeof(EnbReverbRegion) + 16),
            tag_buf);
        storage->regions = CRT____construct_new_array(
            raw_mem,
            EnbReverbRegion_InitDefaults,
            NULL,
            (u32)sizeof(EnbReverbRegion),
            region_count);
        storage->count = region_count;
        storage->owned = 1U;
    }
    va_end(args);
    return (storage->regions != NULL) ? 1 : 0;
}

/* 0x00175CC0 */
EnbReverbRegion *EnbReverbRegion_InitDefaults(EnbReverbRegion *region) {
    enb_copy_bounded_str(region->name, kEnbStr_Empty, 31);
    return region;
}

/* 0x00175D20 */
void EnbReverbController_ClearSceneSfx(EnbReverbController *reverb_ctrl) {
    if (reverb_ctrl->active_scene != NULL) {
        EnbSceneAudioPool_Clear(reverb_ctrl->active_scene->audio_pool);
    }
}

/* 0x00175D50 */
void EnbReverbController_PlaySfx(EnbReverbController *reverb_ctrl, s32 mode) {
    EnbRefCountedTarget *handle = NULL;

    if (mode == 24 || mode == 25) {
        EnbVec4f pos_vec;

        pos_vec.x = 0.0f;
        pos_vec.y = 0.0f;
        pos_vec.z = 1.0f;
        pos_vec.w = 1.0f;
        EnbSfxHandle_PlayAt(&handle, &reverb_ctrl->bank_emitter, mode, &pos_vec, 0.0f);
        EnbRefCountedTarget_Release(&handle);
    } else if (reverb_ctrl->active_scene != NULL) {
        EnbSfxHandle_Acquire(
            &handle,
            reverb_ctrl->active_scene->audio_pool,
            mode,
            &reverb_ctrl->reverb_emitter);
        EnbRefCountedTarget_Release(&handle);
    }
}
