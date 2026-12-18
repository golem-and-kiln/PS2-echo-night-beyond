#include <stdarg.h>
#ifdef __clang__
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#include "field/ghost_obj_group.h"

void EnbGhostObjGroup_Step(void *obj_group_raw) {
    EnbGhostObjGroup *group = obj_group_raw;
    group->targets.count = 0;
}

s32 EnbGhostScene_SubmitTarget(void *target_mgr, const EnbGhostTargetInfo *target_info) {
    EnbGhostObjGroup *group = target_mgr;
    EnbGhostTargetInfo *dst;

    if (target_info->min_dist <= 0.0f || target_info->active_dist <= 0.0f) {
        return 0;
    }
    if (group->targets.count >= group->targets.capacity) {
        return 0;
    }

    dst = &group->targets.items[group->targets.count];
    *dst = *target_info;
    dst->pos.w = 1.0f;
    group->targets.count += 1;
    return 1;
}

void EnbGhostObjGroup_DebugDraw(void *obj_group_raw, void *scene_raw) {
    EnbGhostObjGroup *group = obj_group_raw;
    s32 i;

    if (gEnbDebug_EffectRangeVisible == 0U || group->targets.count <= 0) {
        return;
    }

    for (i = 0; i < group->targets.count; i++) {
        const EnbGhostTargetInfo *info = &group->targets.items[i];
        EnbVec4f center;
        u32 color = ENB_GHOST_TARGET_DEBUG_RGBA;

        center.x = info->pos.x;
        center.y = info->pos.y + info->max_dist;
        center.z = info->pos.z;
        center.w = 1.0f;
        EnbGhostScene_AddEnvLightSlotA(scene_raw, &center, &color, info->min_dist, info->max_dist * 2.0f);
    }
}

void EnbGhostObjGroup_Cleanup(void *obj_group_raw) {
    EnbGhostObjGroup *group = obj_group_raw;
    EnbGhostTargetArray_Reset(&group->target_storage, 0);
    group->targets.count = 0;
}

void EnbGhostTargetSpan_Bind(EnbGhostTargetSpan *span, EnbGhostTargetInfo *items, s32 capacity) {
    span->items = items;
    span->count = 0;
    span->capacity = capacity;
}

EnbGhostTargetInfo *EnbGhostTargetArray_At(EnbGhostTargetArray *arr, s32 index) {
    return &arr->items[index];
}

s32 EnbGhostTargetArray_Reset(EnbGhostTargetArray *arr, s32 capacity) {
    return EnbGhostTargetArray_Init(arr, capacity, kEnbStr_TMemory_d_22, capacity);
}

s32 EnbGhostTargetArray_Init(EnbGhostTargetArray *arr, s32 capacity, const char *fmt, ...) {
    char tag[64];

    if (arr->owned != 0U) {
        if (arr->items != NULL) {
            void *raw_items = arr->items;
            EnbNewArrayHeader *hdr = raw_items;
            EnbMemoryArena_Delete(hdr - 1);
        }
        arr->owned = 0U;
    }
    arr->items = NULL;
    arr->capacity = 0;

    if (capacity > 0) {
        va_list args;
        void *raw_mem;

        strncpy(tag, kEnbStr_Empty, 0x1F);
        tag[0x1F] = '\0';

        va_start(args, fmt);
        if (fmt != NULL) {
            vsnprintf(tag, 0x20, fmt, args);
            tag[0x1F] = '\0';
        } else {
            tag[0] = '\0';
        }
        va_end(args);

        raw_mem = EnbMemoryArena_OpNewArray((u32)capacity * 0x20U + 0x10U, tag);
        arr->items = CRT____construct_new_array(raw_mem, EnbGhostTargetInfo_Construct, NULL, 0x20, capacity);
        arr->capacity = capacity;
        arr->owned = 1U;
    }
    return arr->items != NULL;
}

EnbGhostTargetInfo *EnbGhostTargetInfo_Construct(EnbGhostTargetInfo *info) {
    info->pos.w = 1.0f;
    info->active = 0U;
    info->active_dist = 0.0f;
    return info;
}

void EnbGhostObjGroup_Setup(void *obj_group_raw, s32 capacity) {
    EnbGhostObjGroup *group = obj_group_raw;
    EnbGhostObjGroup_Cleanup(group);
    EnbGhostTargetArray_Reset(&group->target_storage, capacity);
    if (capacity > 0) {
        EnbGhostTargetSpan_Bind(&group->targets, EnbGhostTargetArray_At(&group->target_storage, 0), capacity);
    }
}
