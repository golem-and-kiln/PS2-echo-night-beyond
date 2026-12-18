/* Ghost shadow cylinder groups and line/quad render channels. */

#include <stdarg.h>
#include "common.h"
#include "types/all_types.h"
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
#include "field/ghost_light_list.h"
#include "field/ghost_shadow_render.h"

static void enb_ghost_shadow_ensure_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, &EnbMemoryArena_Destroy, &gEnbGhostLight_ArenaAtexitNode);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void *enb_ghost_shadow_adjust_sub(void *sub_raw) {
    u8 *bytes = sub_raw;
    return bytes - 4;
}

static void enb_ghost_shadow_release_slot(EnbGhostShadowAllocSlot *slot) {
    if (slot->owned != 0U) {
        CRT____destroy_new_array3(slot->data, EnbGhostShadowItem_Destroy, EnbGhostLightEntry_DeleteThunk, 0);
        slot->owned = 0U;
    }
    slot->data = NULL;
    slot->capacity = 0;
}

static void enb_ghost_project_vertex(const EnbMat44 *proj, const EnbVec3f *pt, s32 out_xyz[3]) {
    f32 vx = (proj->m[0][0] * pt->x) + (proj->m[1][0] * pt->y) + (proj->m[2][0] * pt->z) + proj->m[3][0];
    f32 vy = (proj->m[0][1] * pt->x) + (proj->m[1][1] * pt->y) + (proj->m[2][1] * pt->z) + proj->m[3][1];
    f32 vz = (proj->m[0][2] * pt->x) + (proj->m[1][2] * pt->y) + (proj->m[2][2] * pt->z) + proj->m[3][2];
    f32 vw = (proj->m[0][3] * pt->x) + (proj->m[1][3] * pt->y) + (proj->m[2][3] * pt->z) + proj->m[3][3];
    f32 q = 1.0f / vw;

    out_xyz[0] = (s32)((vx * q) * 16.0f);
    out_xyz[1] = (s32)((vy * q) * 16.0f);
    out_xyz[2] = (s32)((vz * q) * 16.0f);
}

/* 0x0013DA00 */
void EnbGhostShadowGroup_DrawCylinders(void *self_raw, void *viewport_raw) {
    EnbGhostShadowGroupObj *group = self_raw;
    EnbDrawViewport *viewport = viewport_raw;
    s32 i;

    for (i = 0; i < group->array_sub.count; i++) {
        EnbGhostShadowItem *item = &group->array_sub.items[i];
        f32 start_angle = item->start_angle;
        f32 end_angle = item->end_angle;
        u32 rgba = item->rgba;

        EnbDrawViewport_DrawCylinder(viewport, &item->mat, &start_angle, &end_angle, &rgba,
                                     item->radius, item->half_height);
    }
}

/* 0x0013DAB0 */
s32 EnbGhostShadowGroup_AddCylinder(void *group_raw, const void *mat_raw, const f32 *start_angle_ptr,
                                    const f32 *end_angle_ptr, const void *rgba_raw, f32 radius, f32 half_height) {
    const EnbMat44 *mat = mat_raw;
    const u32 *rgba_ptr = rgba_raw;
    EnbGhostShadowGroupObj *group = group_raw;
    EnbGhostShadowItem tmp;
    s32 idx;

    if (group->array_sub.count >= group->array_sub.capacity) {
        return 1;
    }

    tmp.vtable = kEnbGhostShadowItem_Vtable;
    sceVu0CopyMatrix(&tmp.mat, mat);
    tmp.start_angle = *start_angle_ptr;
    tmp.end_angle = *end_angle_ptr;
    tmp.radius = radius;
    tmp.half_height = half_height;
    tmp.rgba = (u32)(f32)(*rgba_ptr);

    idx = group->array_sub.count;
    sceVu0CopyMatrix(&group->array_sub.items[idx].mat, &tmp.mat);
    group->array_sub.items[idx].start_angle = tmp.start_angle;
    group->array_sub.items[idx].end_angle = tmp.end_angle;
    group->array_sub.items[idx].radius = tmp.radius;
    group->array_sub.items[idx].half_height = tmp.half_height;
    group->array_sub.items[idx].rgba = tmp.rgba;
    group->array_sub.count = idx + 1;
    return 1;
}

/* 0x0013DC30 */
void *EnbGhostShadowItem_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostShadowItem *item = self_raw;

    if (item != NULL) {
        item->vtable = kEnbGhostShadowItem_Vtable;
        item->vtable = &kEnbDebugMenuItem_Vtable;
        if (delete_flag > 0) {
            enb_ghost_shadow_ensure_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 3U, item);
        }
    }
    return item;
}

/* 0x0013DCE0 */
void EnbGhostShadowGroup_ResetCount(void *group_raw) {
    EnbGhostShadowGroupObj *group = group_raw;
    group->array_sub.count = 0;
}

/* 0x0013DCF0 */
void EnbGhostShadowGroup_Clear(void *group_raw) {
    EnbGhostShadowGroupObj *group = group_raw;

    EnbGhostShadowArray_Alloc(&group->array_sub.alloc, 0);
    group->array_sub.count = 0;
}

/* 0x0013DD20 */
s32 EnbGhostShadowArray_Alloc(void *slot_raw, s32 count) {
    return EnbGhostShadowArray_AllocFormatted(slot_raw, count, kEnbStr_TMemory_d_4);
}

/* 0x0013DD30 */
s32 EnbGhostShadowArray_AllocFormatted(void *slot_raw, s32 count, const char *fmt, ...) {
    EnbGhostShadowAllocSlot *slot = slot_raw;
    va_list args;

    va_start(args, fmt);
    enb_ghost_shadow_release_slot(slot);
    if (count > 0) {
        char tag_buf[0x20];
        char *nul_slot;
        void *raw_mem;

        CRT__strncpy(tag_buf, kEnbStr_Empty, 0x1F);
        nul_slot = Crt_InternalHelper_091(tag_buf, 0x1F);
        *nul_slot = '\0';

        if (fmt != NULL) {
            SCE__vsnprintf(tag_buf, 0x20, fmt, args);
            nul_slot = Crt_InternalHelper_091(tag_buf, 0x1F);
            *nul_slot = '\0';
        } else {
            nul_slot = Crt_InternalHelper_091(tag_buf, 0);
            *nul_slot = '\0';
        }

        enb_ghost_shadow_ensure_arena();
        raw_mem = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, (count * 0x70) + 0x10, tag_buf);
        slot->data = CRT____construct_new_array(raw_mem, EnbGhostShadowItem_Construct,
                                                EnbGhostShadowItem_Destroy, 0x70, count);
        slot->capacity = count;
        slot->owned = 1U;
    }
    va_end(args);
    return (slot->data != NULL) ? 1 : 0;
}

/* 0x0013DF10 */
void *EnbGhostShadowItem_Construct(void *item_raw) {
    EnbGhostShadowItem *item = item_raw;

    item->vtable = &kEnbDebugMenuItem_Vtable;
    item->vtable = kEnbGhostShadowItem_Vtable;
    return item;
}

/* 0x0013DF30 */
void EnbGhostRenderChannel_SubmitPass(void *chan_raw, void *viewport_raw) {
    EnbGhostRenderChannelObj *chan = chan_raw;
    EnbDrawViewport *viewport = viewport_raw;
    EnbGifStreamCursor *cursor;
    EnbMat44 mul_mat;
    EnbMat44 xform_mat;
    EnbMat44 light_mat;
    EnbMat44 out_light_mat;
    const void *zero_mat_raw = kEnbStr_EmptySceneName;
    void *light_dirs_raw;
    u32 nquads;
    s32 i;

    if (chan->count <= 0) {
        return;
    }

    cursor = viewport->gif_cursor;
    nquads = (u32)((chan->count * 3) + 1);
    cursor->write_ptr[0] = (u64)(0x10000000U | nquads);
    cursor->write_ptr[1] = (u64)(0x50000000U | (nquads & 0xFFFFU)) << 32;
    cursor->write_ptr += 2;

    cursor->write_ptr[0] = 0x3000C00000008000ULL | (u64)(u32)chan->count;
    cursor->write_ptr[1] = 0x551ULL;
    cursor->write_ptr += 2;

    EnbVu0_CopyMat44(&viewport->work_mat_120, &viewport->view_mat);
    EnbVu0_MulMatrices(&mul_mat, &viewport->view_mat, EnbDrawViewport_GetWorkMatrixPtr(viewport));
    EnbVu0_CopyMat44(&viewport->work_mat_160, &mul_mat);
    EnbVu0_LoadWorkMatrix(EnbVu0_IdentityMatPtr(&viewport->work_mat_160));
    EnbVu0_ApplyTransformToMat(&xform_mat, zero_mat_raw);
    EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&xform_mat, 0));
    EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&xform_mat, 1));
    EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&xform_mat, 2));
    EnbVec4_Set(EnbVu0_GetMatRow(&xform_mat, 3), 0.0f, 0.0f, 0.0f, 1.0f);

    light_dirs_raw = viewport->light_dirs;
    EnbVu0_CopyMat3x3Rows(&light_mat, light_dirs_raw);
    EnbVu0_MulMatrices(&out_light_mat, &xform_mat, &light_mat);
    EnbVu0_CopyMat44(&viewport->work_mat_1a0, &out_light_mat);

    for (i = 0; i < chan->count; i++) {
        const EnbGhostRenderQuad *item = &chan->entries[i];
        s32 verts[2][3];
        s32 clip_flag = 0;
        u32 adc;
        s32 k;

        enb_ghost_project_vertex(&viewport->work_mat_160, &item->p0, verts[0]);
        enb_ghost_project_vertex(&viewport->work_mat_160, &item->p1, verts[1]);

        for (k = 0; k < 2; k++) {
            s32 vz = verts[k][2];
            u32 xy_hi = (u32)(verts[k][0] | verts[k][1]) & 0xFFFF0000U;

            if (vz < 0 || vz >= 0x01000000 || xy_hi != 0U) {
                clip_flag = 1;
                break;
            }
        }

        adc = (u32)(clip_flag & 0xFF) << 15;

        cursor->write_ptr[0] = (u64)item->color.ch.r | ((u64)item->color.ch.g << 32);
        cursor->write_ptr[1] = (u64)item->color.ch.b | ((u64)item->color.ch.a << 32);
        cursor->write_ptr += 2;

        cursor->write_ptr[0] = (u64)(u32)verts[0][0] | ((u64)(u32)verts[0][1] << 32);
        cursor->write_ptr[1] = (u64)(u32)(verts[0][2] >> 4) | ((u64)adc << 32);
        cursor->write_ptr += 2;

        cursor->write_ptr[0] = (u64)(u32)verts[1][0] | ((u64)(u32)verts[1][1] << 32);
        cursor->write_ptr[1] = (u64)(u32)(verts[1][2] >> 4) | ((u64)adc << 32);
        cursor->write_ptr += 2;
    }
}

/* 0x0013E3D0 */
s32 EnbGhostRenderChannel_AddQuad(void *chan_raw, const void *p0_raw, const void *p1_raw, const void *rgba_raw) {
    const EnbVec3f *p0 = p0_raw;
    const EnbVec3f *p1 = p1_raw;
    const u32 *rgba_ptr = rgba_raw;
    EnbGhostRenderChannelObj *chan = chan_raw;
    EnbGhostRenderQuad *entry;

    if (chan->count >= chan->capacity) {
        return 0;
    }

    entry = &chan->entries[chan->count];
    entry->p0.x = p0->x;
    entry->p0.y = p0->y;
    entry->p0.z = p0->z;
    entry->p1.x = p1->x;
    entry->p1.y = p1->y;
    entry->p1.z = p1->z;
    entry->color.rgba = *rgba_ptr;
    chan->count += 1;
    return 1;
}

/* 0x0013E450 */
void EnbGhostRenderChannel_ResetCount(void *chan_raw) {
    EnbGhostRenderChannelObj *chan = chan_raw;
    chan->count = 0;
}

/* 0x0013E460 */
void EnbGhostRenderChannel_Clear(void *chan_raw) {
    EnbGhostRenderChannelObj *chan = chan_raw;

    if (chan->owned != 0U) {
        CRT____destroy_new_array3(chan->entries, EnbGhostRenderQuad_Destroy, EnbGhostLightEntry_DeleteThunk, 0);
        chan->owned = 0U;
    }
    chan->entries = NULL;
    chan->capacity = 0;
    chan->count = 0;
}

/* 0x0013E4C0 */
void *EnbGhostRenderQuad_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostRenderQuad *quad = self_raw;

    if (quad != NULL) {
        quad->vtable = kEnbGhostRenderQuad_Vtable;
        quad->vtable = &kEnbDebugMenuItem_Vtable;
        if (delete_flag > 0) {
            enb_ghost_shadow_ensure_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 3U, quad);
        }
    }
    return quad;
}

/* 0x0013E6C0 */
void *EnbGhostShadowGroup_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostShadowGroupObj *group = self_raw;

    if (group != NULL) {
        group->vtable = kEnbGhostLightUnitC_Vtable;
        group->sub_vtable = kEnbGhostLightUnitD_Vtable;

        group->array_sub.vtable = kEnbGhostLightUnitF_Vtable;
        enb_ghost_shadow_release_slot(&group->array_sub.alloc);
        group->array_sub.vtable = kEnbGhostLightUnitE_Vtable;

        group->vtable = kEnbGhostLightUnitA_Vtable;
        group->sub_vtable = kEnbGhostLightUnitB_Vtable;
        group->sub_vtable = kEnbDrawBase_Vtable;
        group->vtable = &kEnbDebugMenuItem_Vtable;
        if (delete_flag > 0) {
            enb_ghost_shadow_ensure_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 3U, group);
        }
    }
    return group;
}

/* 0x0013E860 */
void *EnbGhostShadowArrayBase_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostShadowArraySub *arr = self_raw;

    if (arr != NULL) {
        arr->vtable = kEnbGhostLightUnitE_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(arr);
        }
    }
    return arr;
}

/* 0x0013E8B0 */
void *EnbGhostShadowArray_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostShadowArraySub *arr = self_raw;

    if (arr != NULL) {
        arr->vtable = kEnbGhostLightUnitF_Vtable;
        enb_ghost_shadow_release_slot(&arr->alloc);
        arr->vtable = kEnbGhostLightUnitE_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(arr);
        }
    }
    return arr;
}

/* 0x0013E990 */
void *EnbGhostRenderChannel_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostRenderChannelObj *chan = self_raw;

    if (chan != NULL) {
        chan->vtable = kEnbGhostLightUnitG_Vtable;
        chan->sub_vtable = kEnbGhostLightUnitH_Vtable;
        if (chan->owned != 0U) {
            CRT____destroy_new_array3(chan->entries, EnbGhostRenderQuad_Destroy, EnbGhostLightEntry_DeleteThunk, 0);
            chan->owned = 0U;
        }
        chan->entries = NULL;
        chan->capacity = 0;

        chan->vtable = kEnbGhostLightUnitA_Vtable;
        chan->sub_vtable = kEnbGhostLightUnitB_Vtable;
        chan->sub_vtable = kEnbDrawBase_Vtable;
        chan->vtable = &kEnbDebugMenuItem_Vtable;
        if (delete_flag > 0) {
            enb_ghost_shadow_ensure_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 3U, chan);
        }
    }
    return chan;
}

/* 0x0013EAC0 */
void EnbGhostRenderChannel_SubmitPassThunk(void *sub_raw, void *viewport_raw) {
    EnbGhostRenderChannel_SubmitPass(enb_ghost_shadow_adjust_sub(sub_raw), viewport_raw);
}

/* 0x0013EAD0 */
void *EnbGhostRenderChannel_DestroyThunk(void *sub_raw, s16 delete_flag) {
    return EnbGhostRenderChannel_Destroy(enb_ghost_shadow_adjust_sub(sub_raw), delete_flag);
}

/* 0x0013EAE0 */
void EnbGhostShadowGroup_DrawCylindersThunk(void *sub_raw, void *viewport_raw) {
    EnbGhostShadowGroup_DrawCylinders(enb_ghost_shadow_adjust_sub(sub_raw), viewport_raw);
}

/* 0x0013EAF0 */
void *EnbGhostShadowGroup_DestroyThunk(void *sub_raw, s16 delete_flag) {
    return EnbGhostShadowGroup_Destroy(enb_ghost_shadow_adjust_sub(sub_raw), delete_flag);
}
