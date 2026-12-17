#include "actor/ghost_matrix_nodes.h"

/* Upstream ee_sdk.h declares SDK/CRT helpers with empty () parameter lists. */
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

static void sync_world_from_local_with_parent(EnbGhostMatrixNode *node) {
    if (node->parent != NULL) {
        EnbMat44 inv_parent;
        EnbMat44 out_world;
        sceVu0InversMatrix(&inv_parent, &node->parent->world_mat);
        EnbVu0_MulMatrices(&out_world, &inv_parent, &node->local_mat);
        sceVu0CopyMatrix(&node->world_mat, &out_world);
    } else {
        sceVu0CopyMatrix(&node->world_mat, &node->local_mat);
    }
}

/* 0x001B2B00 */
const char *EnbGhostMatrix_GetTypeLabel(void) {
    return kEnbStr_Text_24;
}

/* 0x001B2B10 */
void EnbGhostMatrixNode_SyncWorld(EnbGhostMatrixNode *node) {
    if (node->parent != NULL) {
        sceVu0CopyMatrix(&node->world_mat, &node->local_mat);
        node->parent = NULL;
    }
}

/* 0x001B2B50 */
void EnbGhostMatrixNode_AttachParent(EnbGhostMatrixNode *node, EnbGhostMatrixNode *parent) {
    if (node->parent != NULL) {
        sceVu0CopyMatrix(&node->world_mat, &node->local_mat);
        node->parent = NULL;
    } else {
        sceVu0CopyMatrix(&node->local_mat, &node->world_mat);
    }

    node->parent = parent;
    if (parent != NULL) {
        sync_world_from_local_with_parent(node);
    }
}

/* 0x001B2D00 */
void EnbGhostMatrixNode_RotateY(EnbGhostMatrixNode *node, const f32 *angle_ptr) {
    EnbMat44 ident;
    EnbMat44 rot_mat;
    EnbMat44 tmp_world;

    sceVu0UnitMatrix(&ident);
    sceVu0RotMatrixY(&rot_mat, &ident, *angle_ptr);
    EnbVu0_MulMatrices(&tmp_world, &node->world_mat, &rot_mat);
    sceVu0CopyMatrix(&node->world_mat, &tmp_world);

    if (node->parent != NULL) {
        EnbMat44 tmp_local;
        EnbVu0_MulMatrices(&tmp_local, &node->parent->world_mat, &node->world_mat);
        sceVu0CopyMatrix(&node->local_mat, &tmp_local);
    } else {
        sceVu0CopyMatrix(&node->local_mat, &node->world_mat);
    }
}

/* 0x001B2E70 */
void EnbGhostMatrixNode_TranslateLocal(EnbGhostMatrixNode *node, const EnbVec3f *delta) {
    EnbVec4f local_dir;
    EnbVec4f world_delta;

    local_dir.x = delta->x;
    local_dir.y = delta->y;
    local_dir.z = delta->z;
    local_dir.w = 0.0f;

    world_delta.x = node->local_mat.m[0][0] * local_dir.x + node->local_mat.m[1][0] * local_dir.y + node->local_mat.m[2][0] * local_dir.z;
    world_delta.y = node->local_mat.m[0][1] * local_dir.x + node->local_mat.m[1][1] * local_dir.y + node->local_mat.m[2][1] * local_dir.z;
    world_delta.z = node->local_mat.m[0][2] * local_dir.x + node->local_mat.m[1][2] * local_dir.y + node->local_mat.m[2][2] * local_dir.z;
    world_delta.w = 0.0f;

    node->local_mat.m[3][0] += world_delta.x;
    node->local_mat.m[3][1] += world_delta.y;
    node->local_mat.m[3][2] += world_delta.z;
    sync_world_from_local_with_parent(node);
}

/* 0x001B2FD0 */
void EnbGhostMatrixNode_TranslateWorld(EnbGhostMatrixNode *node, const EnbVec3f *delta) {
    node->local_mat.m[3][0] += delta->x;
    node->local_mat.m[3][1] += delta->y;
    node->local_mat.m[3][2] += delta->z;
    sync_world_from_local_with_parent(node);
}

/* 0x001B30E0 */
void *EnbGhostMatrixNode_Destroy(void *node_raw, s16 delete_flag) {
    EnbBaseSceneObject *obj = node_raw;
    if (obj != NULL) {
        obj->vtable_address = kEnbAudioChannelAdapter_Vtable;
        obj->vtable_address = gEnbData_Table_293;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(obj);
        }
    }
    return obj;
}

/* 0x001B3140 */
void EnbGhostActor_SetSlotFlagBit3(void *actor_raw, s32 enabled) {
    EnbGhostActorFlagHolder *holder = actor_raw;
    EnbGhostActorSlotFlags *flags = holder->flags_obj;
    u8 bit = (u8)((enabled & 1) << 3);
    flags->flags_08 = (u8)((flags->flags_08 & 0xF7U) | bit);
}

/* 0x001B3170 */
void EnbGhostActor_NoOpA(void) {
}

/* 0x001B3180 */
s32 EnbGhostActor_ReturnZero(void) {
    return 0;
}

/* 0x001B3190 */
void EnbGhostActor_NoOpB(void) {
}

/* 0x001B31A0 */
void EnbGhostActor_NoOpC(void) {
}

/* 0x001B31B0 */
void *EnbGhostStride_AddWordIndex(void *base_raw, s32 index) {
    u32 *base = base_raw;
    return base + index;
}

/* 0x001B31C0 */
void *EnbGhostStride_AddByteOffsetA(void *base_raw, s32 offset) {
    u8 *base = base_raw;
    return base + offset;
}

/* 0x001B31D0 */
const void *EnbGhostStride_AddByteOffsetB(const void *base_raw, s32 offset) {
    const u8 *base = base_raw;
    return base + offset;
}

/* 0x001B31E0 */
void *EnbGhostStride_AddWordIndexB(void *base_raw, s32 index) {
    u32 *base = base_raw;
    return base + index;
}

/* 0x001B31F0 */
const void *EnbGhostStride_AddWordIndexC(const void *base_raw, s32 index) {
    const u32 *base = base_raw;
    return base + index;
}

/* 0x001B3200 */
void EnbGhostWorldTrackSub_AdjustNoOp(void *sub_raw) {
    u8 *bytes = sub_raw;
    (void)(bytes - 4);
    EnbGhostActor_NoOpC();
}

/* 0x001B3210 */
void *EnbGhostWorldTrackSub_DestroyThunk(void *sub_raw, s16 delete_flag) {
    u8 *bytes = sub_raw;
    return EnbWorldTrackSub_Destroy(bytes - 4, delete_flag);
}

/* 0x001B3220 */
void *EnbGhostMapGroupSub_Thunk(void *sub_raw, s16 delete_flag) {
    u8 *bytes = sub_raw;
    (void)delete_flag;
    EnbMemTrackerEntry_OnSelectNoop(bytes - 4);
    return bytes - 4;
}

/* 0x001B3230 */
void *EnbGhostMapGroupNode_DestroyThunk(void *sub_raw, s16 delete_flag) {
    u8 *bytes = sub_raw;
    return EnbMapObjGroupNode_Destroy(bytes - 4, delete_flag);
}
