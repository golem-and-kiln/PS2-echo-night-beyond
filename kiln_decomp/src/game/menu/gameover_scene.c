#include "menu/gameover_scene.h"
#include "game_protos.h"
#include "globals.h"

static const char *EnbGameOver_ReadRoStrPtr(const u32 *word_ptr) {
    return (const char *)(uptr)(*word_ptr);
}

/* 0x00236280 */
void EnbGameOverScene_EnqueueRender(void *scene_raw) {
    EnbGameOverSceneObj *scene = (EnbGameOverSceneObj *)scene_raw;
    EnbDrawCore_EnqueueOrderNode(gEnbScene_MapEnvSystemPtr, 3U, &scene->sub_vtable_04);
}

/* 0x002362A0 */
void EnbSceneLoadSlot_Cleanup(void *slot_raw) {
    EnbGameOverSceneObj *scene = (EnbGameOverSceneObj *)slot_raw;

    EnbSceneResList_Cleanup(&scene->res_vtable_34);
    if (scene->load_slot_10.active_00 != 0U) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        scene->load_slot_10.active_00 = 0U;
    }
    EnbFileBindHandle_Reset(&scene->load_slot_10.file_handle_04);
}

/* 0x002362F0 */
void EnbGameOverScene_DrawQuad(void *scene_raw, void *viewport_raw) {
    EnbGameOverSceneObj *scene = (EnbGameOverSceneObj *)scene_raw;
    EnbDebugQuad_DrawBox(&scene->res_vtable_34, viewport_raw, 1);
}

/* 0x00236300 */
void EnbGameOverScene_StepUpdate(void *scene_raw, f32 dt, void *pad_input_raw) {
    EnbGameOverSceneObj *scene = (EnbGameOverSceneObj *)scene_raw;
    u32 triggered;

    EnbDebugInput_PollPad(&scene->pad_state_544, pad_input_raw, dt);
    scene->timer_584 += dt;
    triggered = scene->pad_state_544.cur_buttons_08 & scene->pad_state_544.pressed_buttons_38;

    if ((triggered & 0x4000U) != 0U || scene->timer_584 >= 15.0f) {
        scene->timer_584 = 0.0f;
        EnbEchoSoundSys_SetStreamMasterVol(gEnbEcho3_AppInstancePtr, 0.5f);
        EnbGhostCamSub_SendCmd(scene, 0);
    } else {
        EnbTitleViewport_StepUpdate(&scene->res_vtable_34, &scene->pad_state_544, dt);
    }
}

/* 0x002363C0 */
void EnbGameOverScene_UnloadSlots(void *scene_raw) {
    EnbGameOverSceneObj *scene = (EnbGameOverSceneObj *)scene_raw;

    EnbSceneResList_Cleanup(&scene->res_vtable_34);
    if (scene->load_slot_10.active_00 != 0U) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        scene->load_slot_10.active_00 = 0U;
    }
    EnbFileBindHandle_Reset(&scene->load_slot_10.file_handle_04);
}

/* 0x00236410 */
void EnbGameOverScene_LoadAndStart(void *scene_raw) {
    EnbGameOverSceneObj *scene = (EnbGameOverSceneObj *)scene_raw;
    u32 scope_token = 0U;
    char path_bnd[0x100];
    char path_res[0x100];
    char path_ini[0x100];
    const char *bnd_path;
    const char *res_path;
    const char *ini_path;

    EnbMemTracker_TagPtr(&scope_token, (const char *)kEnbRoData_Table_2565);

    bnd_path = EnbPathStatic_Format(path_bnd, 2, kEnbStr_gameover_bnd);
    EnbFileBindHandle_LoadFromFs(&scene->load_slot_10.file_handle_04, bnd_path);
    EnbStackVm_PushWord(&gEnbScene_TaskVm, (u32)(uptr)&scene->load_slot_10.task_desc_18);
    scene->load_slot_10.active_00 = 1U;

    res_path = EnbPathStatic_Format(path_res, 1, EnbGameOver_ReadRoStrPtr(kEnbRoData_Table_1064));
    EnbSceneResList_LoadFromPath(&scene->res_vtable_34, res_path, 0);

    ini_path = EnbPathStatic_Format(path_ini, 1, EnbGameOver_ReadRoStrPtr(kEnbRoData_Table_1065));
    EnbDrawViewport_ProjInit(scene->viewport_sub_3f8);
    EnbMenuLayout_LoadIni(scene->viewport_sub_3f8, ini_path);

    if (scene->load_slot_10.active_00 != 0U) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        scene->load_slot_10.active_00 = 0U;
    }

    EnbMenuFade_Start(scene->viewport_sub_3f8, &scene->res_vtable_34, 1U);
    EnbTitlePanel_SetSlotsActive(&scene->res_vtable_34, 1U);
    scene->timer_584 = 0.0f;

    EnbEchoSoundSys_SetStreamMasterVol(gEnbEcho3_AppInstancePtr, 1.5f);
    EnbEchoSoundSys_TriggerStreamSlot(gEnbEcho3_AppInstancePtr, 7, 1);
    EnbMemTracker_DetachScope(&scope_token, -1);
}

/* 0x00236540 */
void *EnbGameOverScene_Construct(void *scene_raw) {
    EnbGameOverSceneObj *scene = (EnbGameOverSceneObj *)scene_raw;
    EnbGameOverLoadSlot *load_slot = &scene->load_slot_10;
    EnbGameOverFileHandle *file_handle = &load_slot->file_handle_04;

    EnbRenderChainBinding_Init((EnbRenderChainBinding *)scene, 0x6012U);
    scene->vtable = gEnbData_Table_525;
    scene->sub_vtable_04 = gEnbData_Table_526;

    EnbFileMgrHandle_Init(file_handle);
    file_handle->vtable_04 = kEnbSceneLinkCursor_Vtable;
    file_handle->buf_data = 0U;
    file_handle->buf_size = 0U;
    file_handle->buf_owned = 0U;
    EnbTaggedTaskDescriptor_Init(&load_slot->task_desc_18, (u32)(uptr)file_handle, 1U);
    load_slot->active_00 = 0U;

    EnbGhostWorldRegionNode_Construct(&scene->res_vtable_34);
    scene->res_vtable_34 = gEnbData_Table_147;
    EnbChannelDescriptor_Init((EnbChannelDescriptor *)scene->channel_desc_a4);
    EnbInlineByteStream_Init((EnbInlineByteStream *)scene->byte_stream_2e0);
    EnbGhostRegionTable7c_Construct(scene->viewport_sub_3f8);
    EnbGhostCamAuxRect_Init(&scene->pad_state_544);
    EnbDrawViewport_Construct(&scene->res_vtable_34);
    scene->timer_584 = 0.0f;

    return scene;
}

/* 0x00236620 */
void EnbGameOverScene_SubDrawQuadThunk(void *sub_raw, void *viewport_raw) {
    EnbGameOverScene_DrawQuad((u8 *)sub_raw - 4, viewport_raw);
}

/* 0x00236630 */
void *EnbGameOverScene_SubDestroyThunk(void *sub_raw, s16 delete_flag) {
    return EnbGameLoadScene_Destroy((u8 *)sub_raw - 4, delete_flag);
}
