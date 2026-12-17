/* Scene layout/monitor tagged array allocators and entry constructors. */

#include <stdarg.h>

#include "field/map_obj_array_alloc.h"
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

static void enb_map_copy_bounded_str(char *dst, const char *src, s32 max_len) {
    if (src != NULL) {
        CRT__strncpy(dst, src, (size_t)max_len);
        dst[max_len] = '\0';
    } else {
        dst[0] = '\0';
    }
}

static void enb_map_copy_bounded_str_advance(char *dst, const char *src, s32 max_len) {
    if (src != NULL) {
        CRT__strncpy(dst, src, (size_t)max_len);
        *EnbStr_AdvanceBytes(dst, max_len) = '\0';
    } else {
        *EnbStr_AdvanceBytes(dst, 0) = '\0';
    }
}

static void enb_map_format_tag(char *tag_buf, const char *fmt, va_list ap) {
    enb_map_copy_bounded_str(tag_buf, kEnbStr_Empty, 31);
    if (fmt != NULL) {
        SCE__vsnprintf(tag_buf, 32U, fmt, ap);
        tag_buf[31] = '\0';
    } else {
        tag_buf[0] = '\0';
    }
}

static void enb_map_release_raw_array(EnbArrayStorage *arr) {
    if (arr->owned != 0U) {
        if (arr->data != NULL) {
            u8 *raw_bytes = arr->data;

            EnbMemoryArena_Delete(raw_bytes - 16);
        }
        arr->owned = 0U;
    }
    arr->data = NULL;
    arr->capacity = 0;
}

static s32 enb_map_alloc_tagged_array(
    EnbArrayStorage *arr,
    s32 count,
    const char *tag_buf,
    s32 elem_size,
    void *ctor,
    void *dtor) {
    if (count > 0) {
        void *raw_mem = EnbMemoryArena_OpNew((u32)((count * elem_size) + 16), tag_buf);

        arr->data = CRT____construct_new_array(raw_mem, ctor, dtor, elem_size, count);
        arr->capacity = count;
        arr->owned = 1U;
    }
    return arr->data != NULL;
}

/* 0x00182080 */
s32 EnbScene_AllocMonitorArray(EnbArrayStorage *arr, s32 count, const char *fmt, ...) {
    char tag_buf[32];
    va_list ap;

    enb_map_release_raw_array(arr);
    if (count > 0) {
        va_start(ap, fmt);
        enb_map_format_tag(tag_buf, fmt, ap);
        va_end(ap);
    }
    return enb_map_alloc_tagged_array(arr, count, tag_buf, 0x80, EnbBootCfg_InitStr128, NULL);
}

/* 0x001821F0 */
s32 EnbScene_AllocMonitorResNames(EnbArrayStorage *arr, s32 count, const char *fmt, ...) {
    char tag_buf[32];
    va_list ap;

    if (arr->owned != 0U) {
        CRT____destroy_new_array(arr->data, EnbMapObjSlot_Destroy);
        arr->owned = 0U;
    }
    arr->data = NULL;
    arr->capacity = 0;

    if (count > 0) {
        va_start(ap, fmt);
        enb_map_format_tag(tag_buf, fmt, ap);
        va_end(ap);
    }
    return enb_map_alloc_tagged_array(
        arr,
        count,
        tag_buf,
        (s32)sizeof(EnbSceneMonitorLayoutEntry),
        EnbSceneMonitorEntry_Construct,
        EnbMapObjSlot_Destroy);
}

/* 0x00182350 */
void *EnbSceneMonitorEntry_Construct(void *entry_raw) {
    EnbSceneMonitorLayoutEntry *entry = entry_raw;

    entry->res_count = 0x3F800000;
    entry->res_names.data = NULL;
    entry->res_names.capacity = 0;
    entry->res_names.owned = 0U;
    return entry;
}

/* 0x00182370 */
s32 EnbScene_AllocCamLayoutArray(EnbArrayStorage *arr, s32 count, const char *fmt, ...) {
    char tag_buf[32];
    va_list ap;

    enb_map_release_raw_array(arr);
    if (count > 0) {
        va_start(ap, fmt);
        enb_map_format_tag(tag_buf, fmt, ap);
        va_end(ap);
    }
    return enb_map_alloc_tagged_array(
        arr,
        count,
        tag_buf,
        (s32)sizeof(EnbCamLayoutRawEntry),
        EnbCamLayoutRawEntry_Construct,
        NULL);
}

/* 0x001824E0 */
void *EnbCamLayoutRawEntry_Construct(void *entry_raw) {
    EnbCamLayoutRawEntry *entry = entry_raw;

    enb_map_copy_bounded_str(entry->name, kEnbStr_Empty, 31);
    entry->scale_w = 1.0f;
    return entry;
}

/* 0x00182550 */
s32 EnbScene_AllocCharaLayoutArray(EnbArrayStorage *arr, s32 count, const char *fmt, ...) {
    char tag_buf[32];
    va_list ap;

    enb_map_release_raw_array(arr);
    if (count > 0) {
        va_start(ap, fmt);
        enb_map_format_tag(tag_buf, fmt, ap);
        va_end(ap);
    }
    return enb_map_alloc_tagged_array(
        arr,
        count,
        tag_buf,
        (s32)sizeof(EnbCharaLayoutRawEntry),
        EnbCharaLayoutRawEntry_Construct,
        NULL);
}

/* 0x001826C0 */
void *EnbCharaLayoutRawEntry_Construct(void *entry_raw) {
    EnbCharaLayoutRawEntry *entry = entry_raw;

    enb_map_copy_bounded_str(entry->name, kEnbStr_Empty, 31);
    entry->scale_w = 1.0f;
    return entry;
}

/* 0x00182730 */
s32 EnbScene_AllocMapLayoutArray(EnbArrayStorage *arr, s32 count, const char *fmt, ...) {
    char tag_buf[32];
    va_list ap;

    enb_map_release_raw_array(arr);
    if (count > 0) {
        va_start(ap, fmt);
        enb_map_format_tag(tag_buf, fmt, ap);
        va_end(ap);
    }
    return enb_map_alloc_tagged_array(
        arr,
        count,
        tag_buf,
        (s32)sizeof(EnbMapLayoutRawEntry),
        EnbMapLayoutRawEntry_Construct,
        NULL);
}

/* 0x001828A0 */
void *EnbMapLayoutRawEntry_Construct(void *entry_raw) {
    EnbMapLayoutRawEntry *entry = entry_raw;

    enb_map_copy_bounded_str_advance(entry->map_name, kEnbStr_ReverbDefaultEmpty, 15);
    enb_map_copy_bounded_str(entry->name, kEnbStr_Empty, 31);
    entry->pos_w = 1.0f;
    entry->tail_w = 1.0f;
    return entry;
}
