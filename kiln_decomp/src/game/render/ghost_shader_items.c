#include "render/ghost_shader_items.h"

#include "game_protos.h"
#include "globals.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

/* 0x00267580 */
void EnbGhostShaderItem_DrawOverlay(void *scene_raw, void *viewport_raw) {
    EnbGhostShaderItemScene *scene = (EnbGhostShaderItemScene *)scene_raw;

    EnbDebugOverlay_BuildFrameList(viewport_raw);
    EnbItemModelScene_SetupCameraAndDraw(&scene->model_vt_1b0, viewport_raw);
}

/* 0x002675C0 */
void EnbGhostShaderItem_EnqueueDraw(void *scene_raw) {
    EnbGhostShaderItemScene *scene = (EnbGhostShaderItemScene *)scene_raw;

    EnbDrawCore_EnqueueOrderNode(gEnbScene_MapEnvSystemPtr, 1U, &scene->sub_vtable_04);
    EnbSceneMgr_DrawStack(scene_raw);
}

/* 0x00267600 */
void EnbGhostShaderItem_StepRotate(void *scene_raw, void *input_raw, f32 dt) {
    EnbGhostShaderItemScene *scene = (EnbGhostShaderItemScene *)scene_raw;
    f32 angle;
    f32 mat[4][4];
    s32 row;

    EnbGhostScene_StepCam(scene_raw, input_raw, dt);

    angle = scene->rot_y_1b90 + 3.14f * dt;
    scene->rot_y_1b90 = angle;
    angle -= kEnbMath_TwoPiF32 * (f32)(s32)(angle / kEnbMath_TwoPiF32);
    if (angle > kEnbMath_PiF32) {
        angle -= kEnbMath_TwoPiF32;
    } else if (angle < -kEnbMath_PiF32) {
        angle += kEnbMath_TwoPiF32;
    }
    scene->rot_y_1b90 = angle;

    sceVu0UnitMatrix(mat);
    for (row = 0; row < 3; row++) {
        mat[row][0] *= scene->scale_1b8c;
        mat[row][1] *= scene->scale_1b8c;
        mat[row][2] *= scene->scale_1b8c;
    }
    sceVu0RotMatrixY(mat, mat, scene->rot_y_1b90);
    (void)mat;
    EnbItemModelScene_UpdatePose(&scene->model_vt_1b0);
}

/* 0x00267740 */
void EnbGhostShaderItem_UnloadModel(void *scene_raw) {
    EnbGhostShaderItemScene *scene = (EnbGhostShaderItemScene *)scene_raw;

    EnbItemModelScene_UnloadModel(&scene->model_vt_1b0);
}

/* 0x00267750 */
void EnbGhostShaderItem_CloseScene(void *scene_raw) {
    EnbGhostShaderItemScene *scene = (EnbGhostShaderItemScene *)scene_raw;

    EnbGhostScene_ClearAndReset(scene_raw);
    EnbItemModelScene_UnloadModel(&scene->model_vt_1b0);
}

/* 0x00267780 */
void EnbGhostShaderItem_OpenScene(void *scene_raw) {
    EnbGhostShaderItemScene *scene = (EnbGhostShaderItemScene *)scene_raw;
    u32 mem_scope;
    u8 key_byte = 0x20U;
    const EnbPaletteSlotEntry *slot;

    EnbMemTracker_TagPtr(&mem_scope, (const char *)(const void *)kEnbRoData_Table_2820);
    EnbSceneMgrA_InitSubChannels(scene_raw);
    EnbItemModelScene_LoadItemModel(&scene->model_vt_1b0, 0x20);
    EnbAnimCtrl_PlayClip((EnbAnimCtrl *)(void *)scene->anim_ctrl_b38, 0x14, 0.0f);

    slot = EnbPaletteLookupBank_GetByByteKey(
        (const EnbPaletteLookupBank *)(const void *)gEnbScene_ActiveDataLoader,
        &key_byte);
    CRT__memcpy(&scene->scale_1b8c, &slot->slot_bytes[8], sizeof(f32));

    scene->rot_y_1b90 = 0.0f * kEnbMath_DegToRadF32;
    EnbTitleSceneMgr_OpenConfirmPrompt(scene->title_mgr_1390, 5);
    EnbSceneMgrA_InitSubsystems(
        (EnbSceneMgrA *)scene_raw,
        (EnbSceneController *)(void *)scene->title_mgr_1390,
        0);
    EnbMemTracker_DetachScope(&mem_scope, -1);
}

/* 0x00267850 */
void *EnbGhostShaderItem_Construct(void *scene_raw) {
    EnbGhostShaderItemScene *scene = (EnbGhostShaderItemScene *)scene_raw;
    u32 i;

    EnbRenderChainBinding_Init((EnbRenderChainBinding *)scene_raw, 0x6026U);
    scene->vtable_00 = kEnbSceneMgrA_Vtable;
    scene->sub_vtable_04 = kEnbSceneMgrA_ExtVtable;
    scene->vtable_00 = kEnbSceneMgrA_BaseVtable;
    scene->sub_vtable_04 = kEnbSceneMgrA_SubVtable;

    scene->entry_vt_10 = kEnbStayEntryBase_Vtable;
    scene->entry_ptr_14 = scene->entry_slots_20;
    scene->entry_count_18 = 0U;
    scene->entry_cap_1c = 8U;
    scene->entry_vt_10 = kEnbStayEntrySub_Vtable;
    for (i = 0U; i < 8U; i++) {
        scene->entry_slots_20[i] = 0ULL;
    }

    scene->node_vt_60 = kEnbStayNodeBase_Vtable;
    scene->node_ptr_64 = &scene->reserved_70[0];
    scene->node_count_68 = 0U;
    scene->node_cap_6c = 0x10U;
    scene->node_vt_60 = kEnbStayNodeSub_Vtable;

    EnbSceneMgrA_InitSubChannels(scene_raw);
    scene->vtable_00 = gEnbData_Table_603;
    scene->sub_vtable_04 = gEnbData_Table_604;
    scene->model_vt_1b0 = gEnbData_Table_398;

    EnbSceneArchive_Construct(scene->item_archive_1b4);
    EnbDebugShaderEntry_Construct(scene->dbg_entry_b20);
    EnbItemModelUnit_Construct(scene->anim_ctrl_b38);
    EnbDrawTargetPool_Construct(scene->draw_target_b70);
    EnbGhostMi3Array_ResetZero(scene->mi3_array_1380);
    EnbTitleSceneMgr_ConstructDefault(scene->title_mgr_1390);
    return scene_raw;
}

/* 0x002679A0 */
const void *EnbGhostShaderItem_GetTypeName(void) {
    return kEnbRoData_Table_2816;
}

/* 0x002679B0 */
void EnbGhostShaderItem_DrawOverlayThunk04(void *sub_raw, void *viewport_raw) {
    u8 *base = (u8 *)sub_raw - 4;
    EnbGhostShaderItem_DrawOverlay(base, viewport_raw);
}

/* 0x002679C0 */
void *EnbGhostShaderItem_DestroyThunk04(void *sub_raw, s16 delete_flag) {
    u8 *base = (u8 *)sub_raw - 4;
    return EnbStayShaderItemScene_Destroy(base, delete_flag);
}
