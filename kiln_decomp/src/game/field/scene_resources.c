/* Scene resource lists, staydata manifests, scene ID tables, and database lookups. */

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
#include "field/scene_resources.h"

static void enb_format_alloc_tag_va(EnbName32 *tag_out, const char *fmt, va_list args) {
    char *slot;

    EnbName32_InitEmpty(tag_out);
    if (fmt != NULL) {
        SCE__vsnprintf(tag_out->text, 32, fmt, args);
        slot = Crt_InternalHelper_091(tag_out->text, 31);
        *slot = '\0';
    } else {
        slot = Crt_InternalHelper_091(tag_out->text, 0);
        *slot = '\0';
    }
}

static void enb_copy_str16_safe(char *dst, const char *src) {
    char *term;

    if (src != NULL) {
        CRT__strncpy(dst, src, 15);
        term = EnbStr_AdvanceBytes(dst, 15);
        *term = '\0';
    } else {
        term = EnbStr_AdvanceBytes(dst, 0);
        *term = '\0';
    }
}

static EnbMemoryManager *enb_ensure_scene_memory_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, &gEnbMemoryArena_AtexitNode);
        gEnbMemoryArena_Initialized = 1U;
    }
    return &gEnbMemoryArena;
}

static void enb_ini_parser_open(EnbIniTextParser *parser, const char *path) {
    parser->stream.text_stream.vtable_word = (u32)(uptr)kEnbIniParser_StreamVtable;
    EnbTextStreamStorage_Reset(&parser->stream.text_stream);
    parser->stream.text_stream.vtable_word = (u32)(uptr)kEnbIniParser_Vtable;
    parser->tail_buf.vtable = NULL;
    parser->tail_buf.data = NULL;
    parser->tail_buf.size = 0U;
    parser->tail_buf.owned = 0U;
    EnbIniTextParser_ResetCursor(parser);
    EnbIniParser_OpenFile(parser, path, 1);
}

static void enb_ini_parser_close(EnbIniTextParser *parser) {
    parser->stream.text_stream.vtable_word = (u32)(uptr)kEnbIniParser_Vtable;
    EnbOwnedMemBuf_Clear(&parser->tail_buf);
    parser->stream.text_stream.vtable_word = (u32)(uptr)kEnbIniParser_StreamVtable;
    EnbByteQueueStorage_Reset(&parser->stream.byte_queue);
}

/* 0x00160170 */
s32 EnbStayDataEntryArray_Alloc(EnbArrayStorage *storage, s32 count, const char *fmt, ...) {
    va_list args;

    va_start(args, fmt);
    if (storage->owned != 0U) {
        CRT____destroy_new_array(storage->data, EnbStayDataEntry_Destroy);
        storage->owned = 0U;
    }
    storage->data = NULL;
    storage->capacity = 0;

    if (count > 0) {
        EnbName32 tag_buf;
        void *raw_mem;

        enb_format_alloc_tag_va(&tag_buf, fmt, args);
        raw_mem = EnbMemoryArena_OpNew((u32)(count * (s32)sizeof(EnbStayDataEntry) + 16), tag_buf.text);
        storage->data = CRT____construct_new_array(
            raw_mem,
            EnbStayDataEntry_Construct,
            EnbStayDataEntry_Destroy,
            (u32)sizeof(EnbStayDataEntry),
            count);
        storage->owned = 1U;
        storage->capacity = count;
    }
    va_end(args);
    return (storage->data != NULL) ? 1 : 0;
}

/* 0x001602E0 */
EnbStayDataEntry *EnbStayDataEntry_Construct(EnbStayDataEntry *entry) {
    const void *vtable_raw = kEnbSceneLinkCursor_Vtable;

    entry->buffer.vtable = vtable_raw;
    entry->buffer.data = NULL;
    entry->buffer.size = 0U;
    entry->buffer.owned = 0U;
    EnbStayDataEntry_ResetState(entry);
    return entry;
}

/* 0x00160320 */
s32 EnbSceneResourceEntryArray_Alloc(EnbArrayStorage *storage, s32 count, const char *fmt, ...) {
    va_list args;

    va_start(args, fmt);
    if (storage->owned != 0U) {
        CRT____destroy_new_array3(
            storage->data,
            (u32)sizeof(EnbSceneResourceEntry),
            EnbSceneResourceEntry_Destroy,
            0);
        storage->owned = 0U;
    }
    storage->data = NULL;
    storage->capacity = 0;

    if (count > 0) {
        EnbName32 tag_buf;
        EnbMemoryManager *arena;
        void *raw_mem;

        enb_format_alloc_tag_va(&tag_buf, fmt, args);
        arena = enb_ensure_scene_memory_arena();
        raw_mem = EnbMemoryArena_AllocInSlotTagged(
            arena,
            0U,
            count * (s32)sizeof(EnbSceneResourceEntry) + 16,
            tag_buf.text);
        storage->data = CRT____construct_new_array(
            raw_mem,
            EnbSceneResourceEntry_Construct,
            EnbSceneResourceEntry_Destroy,
            (u32)sizeof(EnbSceneResourceEntry),
            count);
        storage->owned = 1U;
        storage->capacity = count;
    }
    va_end(args);
    return (storage->data != NULL) ? 1 : 0;
}

/* 0x00160500 */
EnbSceneResourceEntry *EnbSceneResourceEntry_Construct(EnbSceneResourceEntry *entry) {
    const void *buf_vtable_raw = kEnbSceneLinkCursor_Vtable;
    const char *empty_str = kEnbStr_Empty;
    char *term;

    entry->vtable = kEnbSceneResourceEntry_Vtable;
    entry->width = 0;
    entry->height = 0;
    entry->tbw = 0;
    entry->psm = -1;
    entry->raw_data_ptr = NULL;
    entry->mem_buf.vtable = buf_vtable_raw;
    entry->mem_buf.data = NULL;
    entry->mem_buf.size = 0U;
    entry->mem_buf.owned = 0U;
    if (empty_str != NULL) {
        CRT__strncpy(entry->name, empty_str, 31);
        term = Crt_InternalHelper_091(entry->name, 31);
        *term = '\0';
    } else {
        term = Crt_InternalHelper_091(entry->name, 0);
        *term = '\0';
    }
    return entry;
}

/* 0x001605C0 */
void EnbSceneDataLoader_LoadStayData(EnbSceneDataLoader *loader) {
    char path_buf[272];

    if (gEnbScene_UseStayDataBndFlag != 0U) {
        char static_buf[272];
        EnbTaggedTaskDescriptor task_desc;
        void *archive_slot = EnbPtr_AdvanceBytes(loader, 0x40);
        const char *bnd_path = EnbPathStatic_Format(static_buf, 2, kEnbStr_staydata_bnd);
        const char *res_path;

        EnbFileBindHandle_LoadFromFs(archive_slot, bnd_path);
        EnbTaggedTaskDescriptor_Init(&task_desc, (u32)(uptr)archive_slot, 1U);
        EnbStackVm_PushWord(&gEnbScene_TaskVm, (u32)(uptr)&task_desc);
        res_path = EnbPathStatic_Format(path_buf, 1, kEnbStr_staydata_resource_txt);
        EnbSceneDataLoader_LoadResourceTxt(loader, res_path);
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
    } else {
        const char *res_path = EnbPathStatic_Format(path_buf, 1, kEnbStr_staydata_resource_txt);
        EnbSceneDataLoader_LoadResourceTxt(loader, res_path);
    }
}

/* 0x001606A0 */
void EnbSceneManifest_LoadFromFile(EnbSceneManifest *manifest, const char *path) {
    EnbIniTextParser parser;
    EnbSceneManifestEntry *entries;
    s32 entry_count;
    s32 idx;

    enb_ini_parser_open(&parser, path);
    entry_count = EnbIniParser_GetS32(&parser, "Header", "DataNum");
    EnbSceneManifestEntryArray_Alloc(&manifest->entry_storage, entry_count, "%s", path);
    entries = manifest->entry_storage.data;

    for (idx = 0; idx < manifest->entry_storage.capacity; idx++) {
        EnbSceneManifestEntry *entry = &entries[idx];
        const char *desc_str;

        EnbIniParser_SelectSection(&parser, "%d", idx);
        entry->index = (u8)idx;
        enb_copy_str16_safe(entry->map_name, EnbIniParser_GetString(&parser, NULL, "map"));
        enb_copy_str16_safe(entry->pgb_name, EnbIniParser_GetString(&parser, NULL, "pgb"));
        entry->past_flag = EnbIniParser_GetU8(&parser, NULL, "past");
        desc_str = EnbIniParser_GetString(&parser, NULL, "desc");
        EnbOwnedMemBuf_Realloc(&entry->desc_buf, (s32)strlen(desc_str) + 1);
        CRT__strcpy(entry->desc_buf.data, desc_str);
    }

    enb_ini_parser_close(&parser);
}

/* 0x00160910 */
s32 EnbSceneManifestEntryArray_Alloc(EnbArrayStorage *storage, s32 count, const char *fmt, ...) {
    va_list args;

    va_start(args, fmt);
    if (storage->owned != 0U) {
        CRT____destroy_new_array(storage->data, EnbSceneManifestEntry_Destroy);
        storage->owned = 0U;
    }
    storage->data = NULL;
    storage->capacity = 0;

    if (count > 0) {
        EnbName32 tag_buf;
        void *raw_mem;

        enb_format_alloc_tag_va(&tag_buf, fmt, args);
        raw_mem = EnbMemoryArena_OpNew((u32)(count * (s32)sizeof(EnbSceneManifestEntry) + 16), tag_buf.text);
        storage->data = CRT____construct_new_array(
            raw_mem,
            EnbSceneManifestEntry_Construct,
            EnbSceneManifestEntry_Destroy,
            (u32)sizeof(EnbSceneManifestEntry),
            count);
        storage->owned = 1U;
        storage->capacity = count;
    }
    va_end(args);
    return (storage->data != NULL) ? 1 : 0;
}

/* 0x00160A80 */
EnbSceneManifestEntry *EnbSceneManifestEntry_Construct(EnbSceneManifestEntry *entry) {
    const void *vtable_raw = kEnbSceneManifestEntry_Vtable;

    enb_copy_str16_safe(entry->map_name, kEnbStr_Empty);
    enb_copy_str16_safe(entry->pgb_name, kEnbStr_Empty);
    entry->desc_buf.vtable = vtable_raw;
    entry->desc_buf.data = NULL;
    entry->desc_buf.size = 0U;
    entry->desc_buf.owned = 0U;
    return entry;
}

/* 0x00160B50 */
s32 EnbSceneIdTable_LoadFromFile(EnbArrayStorage *table, const char *path) {
    EnbIniTextParser parser;
    EnbSceneIdEntry *entries;
    s32 scene_count;
    s32 idx;

    if (table->owned != 0U) {
        CRT____destroy_new_array(table->data, EnbSceneIdEntry_Destroy);
        table->owned = 0U;
    }
    table->data = NULL;
    table->capacity = 0;

    enb_ini_parser_open(&parser, path);
    scene_count = EnbIniParser_GetS32(&parser, "SCENE_LIST", "SCENE_NUM");
    EnbSceneIdEntryArray_Alloc(table, scene_count, "%s", path);
    entries = table->data;

    for (idx = 0; idx < scene_count; idx++) {
        char key_buf[16];
        const char *scene_id;

        enb_copy_str16_safe(key_buf, kEnbStr_Empty);
        EnbString_Format(key_buf, "SCENE_%d", idx);
        scene_id = EnbIniParser_GetString(&parser, NULL, key_buf);
        EnbSceneIdEntry_LoadInfo(&entries[idx], scene_id);
    }

    enb_ini_parser_close(&parser);
    return scene_count;
}

/* 0x00160D60 */
s32 EnbSceneIdEntryArray_Alloc(EnbArrayStorage *storage, s32 count, const char *fmt, ...) {
    va_list args;

    va_start(args, fmt);
    if (storage->owned != 0U) {
        CRT____destroy_new_array(storage->data, EnbSceneIdEntry_Destroy);
        storage->owned = 0U;
    }
    storage->data = NULL;
    storage->capacity = 0;

    if (count > 0) {
        EnbName32 tag_buf;
        void *raw_mem;

        enb_format_alloc_tag_va(&tag_buf, fmt, args);
        raw_mem = EnbMemoryArena_OpNew((u32)(count * (s32)sizeof(EnbSceneIdEntry) + 16), tag_buf.text);
        storage->data = CRT____construct_new_array(
            raw_mem,
            EnbSceneIdEntry_Construct,
            EnbSceneIdEntry_Destroy,
            (u32)sizeof(EnbSceneIdEntry),
            count);
        storage->owned = 1U;
        storage->capacity = count;
    }
    va_end(args);
    return (storage->data != NULL) ? 1 : 0;
}

/* 0x00160EC0 */
EnbSceneIdEntry *EnbSceneIdEntry_Construct(EnbSceneIdEntry *entry) {
    const void *vtable_raw = kEnbSceneLinkCursor_Vtable;

    enb_copy_str16_safe(entry->scene_id, kEnbStr_Empty);
    entry->scene_name_buf.vtable = vtable_raw;
    entry->scene_name_buf.data = NULL;
    entry->scene_name_buf.size = 0U;
    entry->scene_name_buf.owned = 0U;
    return entry;
}

/* 0x00160F40 */
s32 EnbSceneIdEntry_LoadInfo(EnbSceneIdEntry *entry, const char *scene_id) {
    EnbIniTextParser parser;
    char path_buf[272];
    const char *res_path;
    const char *scene_name;

    enb_copy_str16_safe(entry->scene_id, scene_id);
    enb_ini_parser_open(&parser, "");
    res_path = EnbPathStatic_Format(path_buf, 1, "scene/%s/resource.txt", scene_id);
    EnbIniParser_OpenFile(&parser, res_path, 1);
    EnbIniParser_SelectSection(&parser, "SCENE_INFO", 0);
    scene_name = EnbIniParser_GetString(&parser, NULL, "SCENENAME");
    EnbOwnedMemBuf_Realloc(&entry->scene_name_buf, (s32)strlen(scene_name) + 1);
    CRT__strcpy(entry->scene_name_buf.data, scene_name);
    enb_ini_parser_close(&parser);
    return 1;
}

/* 0x001610C0 */
void *EnbSceneDataLoader_Destroy(void *self_raw, s16 delete_flag) {
    EnbSceneDataLoader *loader = self_raw;

    if (loader != NULL) {
        loader->vtable = kEnbSceneDataLoader_Vtable;
        EnbSceneDataLoader_PreDestroyHook(loader);
        EnbOwnedMemBuf_Clear(&loader->loader_buf_a28);
        EnbOwnedMemBuf_Clear(&loader->loader_buf_a14);

        if (loader->extra_storage_a08.owned != 0U) {
            EnbMemoryArena_Delete(loader->extra_storage_a08.data);
            loader->extra_storage_a08.owned = 0U;
        }
        loader->extra_storage_a08.data = NULL;
        loader->extra_storage_a08.capacity = 0;

        EnbOwnedMemBuf_Clear(&loader->loader_buf_9d8);
        EnbSceneSubList9bc_Destroy(loader->sub_list_9bc, -1);
        EnbDynArrayPtr_Destroy(&loader->ptr_array_9a0, -1);
        EnbOwnedMemBuf_Clear(&loader->loader_buf_970);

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
        EnbMi3Obj_BaseDestroy(&loader->base_vtable, 0);

        gEnbScene_ActiveDataLoader = NULL;

        if (delete_flag > 0) {
            enb_ensure_scene_memory_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, loader);
        }
    }
    return loader;
}

/* 0x00161320 */
void *EnbSceneResourceDatabase_Destroy(void *self_raw, s16 delete_flag) {
    EnbSceneResourceDatabase *db = self_raw;

    if (db != NULL) {
        db->vtable = kEnbSceneResourceDatabase_Vtable;
        EnbOwnedMemBuf_Clear(&db->aux_buf);
        EnbOwnedMemBuf_Clear(&db->primary_buf);
        gEnbScene_ActiveResourceDbFlag = 0;

        if (db->owned != 0U) {
            CRT____destroy_new_array3(
                db->entries,
                (u32)sizeof(EnbSceneResourceEntry),
                EnbSceneResourceEntry_Destroy,
                0);
            db->owned = 0U;
        }
        db->entries = NULL;
        db->entry_capacity = 0;
        EnbOwnedMemBuf_Clear(&db->aux_buf);
        db->entry_count = 0;
        db->vtable = kEnbSceneResourceEntry_Vtable;
        EnbOwnedMemBuf_Clear(&db->primary_buf);

        if (delete_flag > 0) {
            enb_ensure_scene_memory_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, db);
        }
    }
    return db;
}

/* 0x00161430 */
void EnbSceneManifest_ShutdownBuckets(EnbSceneManifest *manifest) {
    s32 i;

    for (i = 0; i < manifest->bucket_count; i++) {
        EnbManifestHandlerObj *handler = manifest->buckets[i].handler_obj;
        handler->vtable->shutdown(handler);
    }
}

/* 0x001614B0 */
void EnbSceneManifest_InitBuckets(EnbSceneManifest *manifest) {
    s32 i;

    for (i = 0; i < manifest->bucket_count; i++) {
        EnbManifestHandlerObj *handler = manifest->buckets[i].handler_obj;
        handler->vtable->init(handler);
    }
}

/* 0x00161530 */
s32 EnbSceneManifest_InsertBucket(EnbSceneManifest *manifest, s32 key, void *obj) {
    s32 insert_idx = 0;
    s32 i;

    if (manifest->bucket_count >= manifest->bucket_capacity) {
        return 0;
    }

    while (insert_idx < manifest->bucket_count && manifest->buckets[insert_idx].key <= key) {
        insert_idx++;
    }

    for (i = manifest->bucket_count; i > insert_idx; i--) {
        manifest->buckets[i] = manifest->buckets[i - 1];
    }

    manifest->buckets[insert_idx].key = key;
    manifest->buckets[insert_idx].handler_obj = obj;
    manifest->bucket_count++;
    return 1;
}

/* 0x00161640 */
EnbSceneResourceEntry *EnbSceneResourceDatabase_GetEntry(EnbSceneResourceDatabase *db, u32 index) {
    if (index < (u32)db->entry_count) {
        return &db->entries[index];
    }
    return NULL;
}

/* 0x00161670 */
EnbSceneResourceEntry *EnbSceneResourceDatabase_FindByStem(
    EnbSceneResourceDatabase *db,
    const char *filename,
    s32 *out_index) {
    const char *dot;
    s32 stem_len;
    s32 i;

    if (filename == NULL || filename[0] == '\0') {
        return NULL;
    }
    dot = strchr(filename, '.');
    if (dot == NULL) {
        return NULL;
    }
    stem_len = (s32)(dot - filename);

    for (i = 0; i < db->entry_count; i++) {
        if (SCE__strncasecmp(filename, db->entries[i].name, stem_len) == 0) {
            if (out_index != NULL) {
                *out_index = i;
            }
            return &db->entries[i];
        }
    }
    return NULL;
}
