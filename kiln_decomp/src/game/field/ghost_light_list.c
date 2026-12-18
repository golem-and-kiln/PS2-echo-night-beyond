/* Ghost light list, unit destructors, and light-rig matrix submission. */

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

static void enb_ghost_light_ensure_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, &EnbMemoryArena_Destroy, &gEnbGhostLight_ArenaAtexitNode);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void *enb_ghost_adjust_sub_vtable(void *sub_raw) {
    u8 *bytes = sub_raw;
    return bytes - 4;
}

static void enb_ghost_build_scaled_mat(EnbMat44 *out_mat, const EnbVec3f *pos, f32 sx, f32 sy, f32 sz) {
    s32 col;

    sceVu0UnitMatrix(out_mat);
    out_mat->m[3][0] = pos->x;
    out_mat->m[3][1] = pos->y;
    out_mat->m[3][2] = pos->z;
    out_mat->m[3][3] = 1.0f;

    for (col = 0; col < 3; col++) {
        out_mat->m[0][col] *= sx;
        out_mat->m[1][col] *= sy;
        out_mat->m[2][col] *= sz;
    }
}

/* 0x0013CD40 */
void *EnbGhostLightList_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostLightListObj *list = self_raw;

    if (list != NULL) {
        list->vtable = kEnbGhostLightList_Vtable;
        list->sub_vtable = kEnbGhostLightList_SubVtable;
        if (list->owned != 0U) {
            CRT____destroy_new_array3(list->entries, EnbGhostLightEntry_Destroy, EnbGhostLightEntry_DeleteThunk, 0);
            list->owned = 0U;
        }
        list->entries = NULL;
        list->capacity = 0;

        list->vtable = kEnbGhostLightUnitA_Vtable;
        list->sub_vtable = kEnbGhostLightUnitB_Vtable;
        list->sub_vtable = kEnbDrawBase_Vtable;
        list->vtable = &kEnbDebugMenuItem_Vtable;
        if (delete_flag > 0) {
            enb_ghost_light_ensure_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 3U, list);
        }
    }
    return list;
}

/* 0x0013CE70 */
void EnbGhostLightEntry_DeleteThunk(void *entry_raw) {
    enb_ghost_light_ensure_arena();
    EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 3U, entry_raw);
}

/* 0x0013CEF0 */
void *EnbGhostLightEntry_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostLightEntry *entry = self_raw;

    if (entry != NULL) {
        entry->vtable = kEnbGhostLightEntry_Vtable;
        entry->vtable = &kEnbDebugMenuItem_Vtable;
        if (delete_flag > 0) {
            enb_ghost_light_ensure_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 3U, entry);
        }
    }
    return entry;
}

/* 0x0013CFA0 */
void EnbGhostLightList_SubmitPass(void *self_raw, void *viewport_raw) {
    EnbGhostLightListObj *list = self_raw;
    EnbDrawViewport *viewport = viewport_raw;
    EnbDrawLightRig light_rig;
    s32 i;
    s32 r;
    s32 c;

    if (list->count <= 0) {
        return;
    }

    for (i = 0; i < 3; i++) {
        light_rig.dirs[i].w = 1.0f;
    }
    for (r = 0; r < 3; r++) {
        for (c = 0; c < 4; c++) {
            light_rig.colors.m[r][c] = 0.0f;
        }
    }

    for (i = 0; i < list->count; i++) {
        EnbGhostLightEntry *entry = &list->entries[i];
        void *slot_obj = EnbDebugDrawList_GetSlot(&gEnbDraw_DebugListStorage, entry->slot_id);
        EnbMat44 mul_mat;
        EnbMat44 xform_mat;
        EnbMat44 light_mat;
        EnbMat44 out_light_mat;
        void *light_dirs_raw;

        light_rig.colors.m[3][0] = (f32)entry->color.ch.r / 255.0f;
        light_rig.colors.m[3][1] = (f32)entry->color.ch.g / 255.0f;
        light_rig.colors.m[3][2] = (f32)entry->color.ch.b / 255.0f;
        light_rig.colors.m[3][3] = 0.5f;

        EnbDrawViewport_SetLightRig(viewport, &light_rig);
        EnbVu0_CopyMat44(&viewport->work_mat_120, &entry->mat);
        EnbVu0_MulMatrices(&mul_mat, &viewport->work_mat_120, EnbDrawViewport_GetWorkMatrixPtr(viewport));
        EnbVu0_CopyMat44(&viewport->work_mat_160, &mul_mat);
        EnbVu0_LoadWorkMatrix(EnbVu0_IdentityMatPtr(&viewport->work_mat_160));
        EnbVu0_ApplyTransformToMat(&xform_mat, &entry->mat);
        EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&xform_mat, 0));
        EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&xform_mat, 1));
        EnbVu0_NormalizeVec3(EnbVu0_GetMatRow(&xform_mat, 2));
        EnbVec4_Set(EnbVu0_GetMatRow(&xform_mat, 3), 0.0f, 0.0f, 0.0f, 1.0f);

        light_dirs_raw = viewport->light_dirs;
        EnbVu0_CopyMat3x3Rows(&light_mat, light_dirs_raw);
        EnbVu0_MulMatrices(&out_light_mat, &xform_mat, &light_mat);
        EnbVu0_CopyMat44(&viewport->work_mat_1a0, &out_light_mat);
        EnbDrawRenderTarget_SubmitSlot(slot_obj, 0, viewport, &entry->mat, 1);
    }
}

/* 0x0013D4D0 */
s32 EnbGhostLightList_AddDualScale(void *list_raw, const void *pos_raw, const void *rgba_raw, f32 scale_xz, f32 scale_y) {
    const EnbVec3f *pos = pos_raw;
    const u32 *rgba_ptr = rgba_raw;
    EnbGhostLightListObj *list = list_raw;
    EnbMat44 scaled_mat;
    u32 rgba = *rgba_ptr;
    s32 idx = list->count;

    enb_ghost_build_scaled_mat(&scaled_mat, pos, scale_xz, scale_y, scale_xz);
    if (idx >= list->capacity) {
        return 0;
    }

    sceVu0CopyMatrix(&list->entries[idx].mat, &scaled_mat);
    list->entries[idx].slot_id = 2;
    list->entries[idx].color.rgba = rgba;
    list->count = idx + 1;
    return 1;
}

/* 0x0013D650 */
s32 EnbGhostLightList_AddUniformScale(void *list_raw, const void *pos_raw, const void *rgba_raw, f32 scale) {
    const EnbVec3f *pos = pos_raw;
    const u32 *rgba_ptr = rgba_raw;
    EnbGhostLightListObj *list = list_raw;
    EnbMat44 scaled_mat;
    u32 rgba = *rgba_ptr;
    s32 idx = list->count;

    enb_ghost_build_scaled_mat(&scaled_mat, pos, scale, scale, scale);
    if (idx >= list->capacity) {
        return 0;
    }

    sceVu0CopyMatrix(&list->entries[idx].mat, &scaled_mat);
    list->entries[idx].slot_id = 1;
    list->entries[idx].color.rgba = rgba;
    list->count = idx + 1;
    return 1;
}

/* 0x0013D7B0 */
s32 EnbGhostLightList_AddMatrixEntry(void *list_raw, const void *mat_raw, const void *rgba_raw) {
    const EnbMat44 *mat = mat_raw;
    const u32 *rgba_ptr = rgba_raw;
    EnbGhostLightListObj *list = list_raw;
    u32 rgba = *rgba_ptr;
    s32 idx = list->count;

    if (idx >= list->capacity) {
        return 0;
    }

    sceVu0CopyMatrix(&list->entries[idx].mat, mat);
    list->entries[idx].slot_id = 0;
    list->entries[idx].color.rgba = rgba;
    list->count = idx + 1;
    return 1;
}

/* 0x0013D860 */
void EnbGhostLightList_ResetCount(void *list_raw) {
    EnbGhostLightListObj *list = list_raw;
    list->count = 0;
}

/* 0x0013D870 */
void EnbGhostLightList_Clear(void *list_raw) {
    EnbGhostLightListObj *list = list_raw;

    if (list->owned != 0U) {
        CRT____destroy_new_array3(list->entries, EnbGhostLightEntry_Destroy, EnbGhostLightEntry_DeleteThunk, 0);
        list->owned = 0U;
    }
    list->entries = NULL;
    list->capacity = 0;
    list->count = 0;
}

/* 0x0013D8D0 */
void *EnbDrawLightRig_Construct(void *rig_obj) {
    EnbGhostLightListObj *list = rig_obj;

    list->vtable = &kEnbDebugMenuItem_Vtable;
    list->sub_vtable = kEnbDrawBase_Vtable;
    list->vtable = kEnbGhostLightUnitA_Vtable;
    list->sub_vtable = kEnbGhostLightUnitB_Vtable;
    list->vtable = kEnbGhostLightList_Vtable;
    list->sub_vtable = kEnbGhostLightList_SubVtable;
    list->entries = NULL;
    list->capacity = 0;
    list->owned = 0U;
    list->count = 0;
    return list;
}

/* 0x0013D930 */
void *EnbGhostLightUnit_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostLightListObj *unit = self_raw;

    if (unit != NULL) {
        unit->vtable = kEnbGhostLightUnitA_Vtable;
        unit->sub_vtable = kEnbGhostLightUnitB_Vtable;
        unit->sub_vtable = kEnbDrawBase_Vtable;
        unit->vtable = &kEnbDebugMenuItem_Vtable;
        if (delete_flag > 0) {
            enb_ghost_light_ensure_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 3U, unit);
        }
    }
    return unit;
}

/* 0x0013EB00 */
void *EnbGhostLightUnit_DestroyThunk(void *sub_raw, s16 delete_flag) {
    return EnbGhostLightUnit_Destroy(enb_ghost_adjust_sub_vtable(sub_raw), delete_flag);
}

/* 0x0013EB10 */
void EnbGhostLightList_SubmitPassThunk(void *sub_raw, void *viewport_raw) {
    EnbGhostLightList_SubmitPass(enb_ghost_adjust_sub_vtable(sub_raw), viewport_raw);
}

/* 0x0013EB20 */
void *EnbGhostLightList_DestroyThunk(void *sub_raw, s16 delete_flag) {
    return EnbGhostLightList_Destroy(enb_ghost_adjust_sub_vtable(sub_raw), delete_flag);
}
