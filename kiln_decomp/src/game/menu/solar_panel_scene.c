#include "menu/solar_panel_scene.h"

#include <math.h>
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

extern void EnbGhostEventSource_RemoveListener(void *src_raw, void *listener_raw);
extern void *EnbGhostStrategyStates_CreateByKind(s32 kind, void *holder_raw);

static void EnbSolarPanelScene_ResetSubResources(EnbSolarPanelSceneView *scene) {
    EnbSceneResList_Cleanup(scene->res_list);
    if (scene->task_pushed != 0U) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        scene->task_pushed = 0;
    }
    EnbFileBindHandle_Reset(scene->file_bind);
    scene->owner_scene = NULL;
    scene->world_scene = NULL;
    scene->exit_flag = 0;
}

static void EnbSolarPanelScene_AssignWidgetSlotPos(EnbSolarPanelSceneView *scene, s32 slot_idx, const void *pos_raw) {
    void **slot_ptr = (void **)EnbPtrArray_IndexU32(scene->widget_ptrs, slot_idx);
    u8 *target = (*slot_ptr != NULL) ? (u8 *)(*slot_ptr) : gEnbBss_Buffer_451;
    EnbVec3f *dst_pos = (EnbVec3f *)(void *)(target + 0x48);
    const EnbVec3f *src_pos = (const EnbVec3f *)pos_raw;
    *dst_pos = *src_pos;
}

static void EnbSolarPanelMi2_SubmitAnimCmd(
    EnbSolarPanelMi2CtrlView *ctrl,
    s32 anim_id,
    EnbSolarGhostAnimCommand *cmd
) {
    ctrl->pending_anim_id = anim_id;
    EnbMi2TrackPlayer_Copy(&ctrl->track_13c, &cmd->track);
    ctrl->reserved_164 = cmd->reserved_28;
    ctrl->reserved_168 = cmd->reserved_2c;
    ctrl->pos_16c = cmd->pos_30;
    ctrl->rot_178 = cmd->rot_3c;
    ctrl->track_copy_184 = cmd->copy_48;
    ctrl->anim_pending = 1;
}

/* 0x0022E610 */
void *EnbSolarPanelScene_Destroy(void *scene_raw, s16 delete_flag) {
    EnbSolarPanelSceneView *scene = (EnbSolarPanelSceneView *)scene_raw;

    if (scene == NULL) {
        return NULL;
    }

    scene->vtable = gEnbData_Table_500;
    scene->sub_vtable_04 = gEnbData_Table_501;
    EnbSolarPanelScene_ResetSubResources(scene);

    scene->sub_648.vtable = (const EnbSolarPanelSubObjVtable *)(const void *)&kEnbMiBase_Vtable;
    scene->sub_5bc.vtable = (const EnbSolarPanelSubObjVtable *)(const void *)&kEnbMiBase_Vtable;
    *(const void **)scene->res_list = gEnbData_Table_147;

    EnbGhostRegionTable7c_Destroy(scene->pad_430, -1);
    EnbGhostRegionStream_Destroy(scene->stream_2f8, -1);
    EnbGhostRegionEntryAList_Destroy(scene->res_list + 0x70, -1);
    EnbGhostZoneNode_Destroy(scene->res_list, 0);

    EnbFromLogoBindSlot_Cleanup(&scene->task_pushed);
    EnbFileSystemHandle_Destroy(scene->fs_handle, -1);
    EnbStayDataEntry_Destroy(scene->file_bind, -1);
    EnbSceneMgrA_ShutdownSubsystems((EnbSceneMgrA *)scene, 0);

    if (delete_flag > 0) {
        if (gEnbMemoryArena_Initialized == 0U) {
            EnbMemoryArena_Construct(&gEnbMemoryArena);
            Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbBss_Buffer_626);
            gEnbMemoryArena_Initialized = 1;
        }
        EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0, scene);
    }

    return scene_raw;
}

/* 0x0022E810 */
void EnbSolarPanelScene_OnReset(void *scene_raw) {
    EnbSolarPanelScene_ResetSubResources((EnbSolarPanelSceneView *)scene_raw);
}

/* 0x0022E870 */
void EnbSolarPanelScene_Render(void *scene_raw, void *viewport_raw) {
    EnbSolarPanelSceneView *scene = (EnbSolarPanelSceneView *)scene_raw;

    if (scene->world_scene != NULL) {
        EnbDrawCamera cam;
        f32 rot_mat[4][4];
        f32 rot_x;
        f32 trans_x;
        f32 trans_y;
        f32 trans_z;

        EnbDrawCamera_Construct(&cam);
        CRT__memcpy(&rot_x, &gEnbBss_Buffer_618, sizeof(f32));
        CRT__memcpy(&trans_x, &gEnbBss_Buffer_620, sizeof(f32));
        CRT__memcpy(&trans_y, &gEnbBss_Buffer_621, sizeof(f32));
        CRT__memcpy(&trans_z, &gEnbBss_Buffer_622, sizeof(f32));

        sceVu0RotMatrixZ(rot_mat, kEnbStr_EmptySceneName, 0.0f);
        sceVu0RotMatrixX(rot_mat, rot_mat, rot_x);
        sceVu0RotMatrixY(rot_mat, rot_mat, gEnbBss_Buffer_619);

        rot_mat[3][0] = trans_x;
        rot_mat[3][1] = trans_y;
        rot_mat[3][2] = trans_z;
        rot_mat[3][3] = 1.0f;

        sceVu0CopyMatrix(&cam.view_mat, rot_mat);
        EnbDrawCamera_BuildMatrix(&cam);
        EnbDrawViewport_ApplyCamera((EnbDrawViewport *)viewport_raw, &cam);
        scene->world_scene->vtable->render(scene->world_scene, viewport_raw);
    }

    EnbDebugQuad_DrawBox(scene->res_list, viewport_raw, 1);
}

/* 0x0022E980 */
void EnbSolarPanelScene_ClearExitFlag(void *scene_raw) {
    EnbSolarPanelSceneView *scene = (EnbSolarPanelSceneView *)scene_raw;
    scene->exit_flag = 0;
}

/* 0x0022E990 */
void EnbSolarPanelScene_ClearSuccessFlag(void *scene_raw) {
    EnbSolarPanelSceneView *scene = (EnbSolarPanelSceneView *)scene_raw;
    scene->success_flag = 0;
}

/* 0x0022E9A0 */
void EnbSolarPanelScene_Step(void *scene_raw, void *pad_raw, f32 dt) {
    EnbSolarPanelSceneView *scene = (EnbSolarPanelSceneView *)scene_raw;
    const s32 *days_in_month = (const s32 *)(const void *)kEnbRoData_Table_1037;
    const s32 *month_days = (const s32 *)(const void *)kEnbRoData_Table_1038;

    if (EnbMenuFade_StepTimer(scene->res_list + 0x3C4, dt) != 0) {
        if (gEnbGp_State_110 == 0) {
            EnbDebugRect_Reset(gEnbGp_State_111);
            gEnbGp_State_110 = 1;
        }
        EnbTitleViewport_StepUpdate(scene->res_list, gEnbGp_State_111, dt);
        return;
    }

    EnbDebugInput_PollPad(&scene->pad_state, pad_raw, dt);
    if (scene->world_scene != NULL) {
        EnbWorld_StepScene(gEnbWorld_ActiveInstance, scene->world_scene, dt);
    }

    if (scene->success_flag != 0U || scene->exit_flag != 0U) {
        CRT__strcpy((char *)gEnbBss_Buffer_624, (const char *)(const void *)kEnbRoData_Table_2540);
        return;
    }

    if (gEnbBss_Buffer_624[0] != 0U) {
        if (scene->date_matched != 0U) {
            gEnbBss_Buffer_625 += 1;
            if (gEnbBss_Buffer_625 == 100) {
                EnbSolarPanelOwnerSceneView *owner = (EnbSolarPanelOwnerSceneView *)scene->owner_scene;
                gEnbBss_Buffer_625 = 0;
                gEnbBss_Buffer_624[0] = 0;
                EnbGhostScene_DispatchEvent(owner->dispatch_target, 0x153D, 0);
                EnbGhostCamSub_SendCmd(scene, 0);
            } else if (gEnbBss_Buffer_625 == 1) {
                EnbGhostScene_DispatchEvent(scene->world_scene, 0x153F, 0);
            } else if (gEnbBss_Buffer_625 == 20) {
                void **slot_62 = (void **)EnbPtrArray_IndexU32(scene->widget_ptrs, 0x3E);
                void *widget_obj;

                EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x195, 1.0f);
                EnbSolarPanelScene_AssignWidgetSlotPos(scene, 0x3E, kEnbRoData_Table_1032);
                widget_obj = (*slot_62 != NULL) ? *slot_62 : (void *)gEnbBss_Buffer_451;
                EnbMenuWidget_SetPtmf48Mode(widget_obj, 2);
                EnbMenuFade_Start(scene->res_list + 0x3C4, scene->res_list, (1U << 31) | 1U);
                EnbTitlePanel_SetSlotsActive(scene->res_list, 1);
            }
        } else {
            if (scene->mismatch_se_pending != 0U) {
                EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x19B, 1.0f);
                scene->mismatch_se_pending = 0;
            }
            gEnbBss_Buffer_624[0] = 0;
        }
        return;
    }

    {
        u32 btns = scene->pad_state.pressed_08 & scene->pad_state.mask_38;
        if ((btns & 0x2000U) != 0U) {
            EnbGhostCamSub_SendCmd(scene, 0);
        } else if ((btns & 0x4000U) != 0U) {
            EnbSolarPanelBtnSlotView *btn_slot =
                *(EnbSolarPanelBtnSlotView **)EnbTitleViewport_IndexPtrSlot(scene->slot_array_1c8, 1);
            s32 cmd_val = btn_slot->parent->base_id + btn_slot->offset_val;

            EnbMenuFade_Start(scene->res_list + 0x3C4, scene->res_list, (1U << 31));
            scene->focus_owner_42c->target->selected_cmd = cmd_val;
            EnbTitlePanel_SetSlotsActive(scene->res_list, 1);

            if (cmd_val == 20) {
                s32 month = scene->digits[4] * 10 + scene->digits[5];
                s32 day = scene->digits[6] * 10 + scene->digits[7];
                s32 valid_date = 0;

                if (month > 0 && month < 13 && day > 0 && day <= days_in_month[month]) {
                    valid_date = 1;
                }

                if (valid_date == 0) {
                    EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x196, 1.0f);
                } else {
                    s32 total_days = scene->year * 365;
                    s32 i;
                    EnbSolarPanelWorldView *world = (EnbSolarPanelWorldView *)gEnbWorld_ActiveInstance;
                    u32 packed_key;

                    EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x19A, 1.0f);
                    for (i = 0; i < scene->month - 1; i++) {
                        total_days += month_days[i];
                    }
                    total_days += scene->day - 1;

                    if ((total_days + 8) % 30 == 12) {
                        EnbGhostScene_DispatchEvent(scene->world_scene, 0x153D, 0);
                        EnbGhostScene_DispatchEvent(scene->world_scene, 0x16F4, 0);
                        scene->date_matched = 1;
                    } else {
                        scene->mismatch_se_pending = 1;
                    }

                    packed_key = EnbMath_PackU16Pair(0x29CC, 0);
                    EnbDocCore_SetKeyValueFlag(&world->doc_holder_22f0->doc_core, packed_key, total_days);
                    scene->success_flag = 1;
                    EnbGhostScene_DispatchEvent(scene->world_scene, 0x1543, 0);
                }
            } else {
                void **slot_0 = (void **)EnbPtrArray_IndexU32(scene->slot_array_1c8, 0);
                void *cursor_obj = *slot_0;
                s32 digit_idx = *(const s32 *)((const u8 *)cursor_obj + 8);
                s32 digit_val = cmd_val - 10;

                scene->digits[digit_idx] = digit_val;
                EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x194, 1.0f);
                EnbMenuWidget_SetTextId(EnbCursorGrid_GetCurrentSlot(cursor_obj), digit_val + 2000);
                EnbScrollCursor_CycleNext(cursor_obj);

                scene->year =
                    scene->digits[0] * 1000 +
                    scene->digits[1] * 100 +
                    scene->digits[2] * 10 +
                    scene->digits[3];
                scene->month = scene->digits[4] * 10 + scene->digits[5];
                scene->day = scene->digits[6] * 10 + scene->digits[7];
            }
        }
    }

    scene->sub_648.vtable->step(&scene->sub_648, &scene->pad_state, 1, dt);
    scene->sub_5bc.vtable->step(&scene->sub_5bc, &scene->pad_state, 1, dt);
}

/* 0x0022F080 */
void EnbSolarPanelScene_OnEnter(void *scene_raw) {
    EnbSolarPanelSceneView *scene = (EnbSolarPanelSceneView *)scene_raw;
    EnbSolarPanelWorldView *world = (EnbSolarPanelWorldView *)gEnbWorld_ActiveInstance;
    const s32 *month_days = (const s32 *)(const void *)kEnbRoData_Table_1038;
    u32 mem_scope = 0;
    s32 days_total;
    s32 rem;
    s32 m_idx = 0;
    s32 y_rem;
    s32 i;
    char path_buf[0x110];
    char ini_buf[0x110];
    char res_buf[0x110];
    EnbVec3f layout_pos;
    f32 local_mat[4][4];
    f32 work_mat[4][4];
    f32 cam_mat[4][4];
    s32 saved_slot;

    EnbMemTracker_TagPtr(&mem_scope, (const char *)(const void *)kEnbRoData_Table_2541);
    days_total = EnbDocCore_GetKeyValueFlagAlt(&world->doc_holder_22f0->doc_core, 0x29CC0000U, 0);

    scene->year = days_total / 365;
    rem = days_total % 365;
    while (month_days[m_idx] < rem) {
        rem -= month_days[m_idx];
        m_idx += 1;
    }
    scene->month = m_idx + 1;
    scene->day = rem + 1;
    scene->date_matched = 0;
    scene->success_flag = 0;
    scene->mismatch_se_pending = 0;

    scene->digits[0] = scene->year / 1000;
    y_rem = scene->year % 1000;
    scene->digits[1] = y_rem / 100;
    y_rem %= 100;
    scene->digits[2] = y_rem / 10;
    scene->digits[3] = y_rem % 10;

    scene->digits[4] = scene->month / 10;
    scene->digits[5] = scene->month % 10;
    scene->digits[6] = scene->day / 10;
    scene->digits[7] = scene->day % 10;

    EnbFileBindHandle_LoadFromFs(
        scene->file_bind,
        EnbPathStatic_Format(path_buf, 2, (const char *)(const void *)kEnbRoData_Table_1034));
    EnbStackVm_PushWord(&gEnbScene_TaskVm, (u32)(uptr)&scene->fs_handle);
    scene->task_pushed = 1;
    EnbSceneResList_LoadFromPath(
        scene->res_list,
        EnbPathStatic_Format(res_buf, 1, (const char *)(const void *)kEnbRoData_Table_1033),
        0);
    EnbDrawViewport_ProjInit(scene->res_list + 0x3C4);
    EnbMenuLayout_LoadIni(
        scene->res_list + 0x3C4,
        EnbPathStatic_Format(ini_buf, 1, kEnbStr_menu_solar_solarpanel_an));

    if (scene->task_pushed != 0U) {
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        scene->task_pushed = 0;
    }

    layout_pos = *(const EnbVec3f *)(const void *)kEnbRoData_Table_1039;
    EnbTitleWidget_BindStorage(&scene->sub_648, scene->pad_430 + 0x268);
    EnbStreamTransferWindow_BindTarget((EnbStreamTransferWindow *)&scene->sub_648, 40, 8);
    EnbTitleWidget_SetPos(&scene->sub_648, &layout_pos);
    EnbTitlePanel_RegisterWidget(scene->res_list, 0, &scene->sub_648);

    EnbTitlePanel_SetupCursor(&scene->sub_5bc, 10, 11, NULL, 0, 0, 0);
    *(u32 *)((u8 *)&scene->sub_5bc + 0x1C) = 1U;
    EnbTitlePanel_RegisterWidget(scene->res_list, 1, &scene->sub_5bc);
    scene->sub_648.vtable->on_enter(&scene->sub_648, NULL);

    *(u32 *)(scene->cursor_62c + 4) = 0;
    *(u32 *)(scene->cursor_62c + 8) = 0;
    EnbTitleCursor_SelectCell(scene->cursor_62c, 0, 0);

    if (scene->digits[4] * 10 + scene->digits[5] != scene->month) {
        scene->month = scene->digits[4] * 10 + scene->digits[5];
        *(u8 *)((u8 *)&scene->sub_5bc + 0x14) = 1U;
    }

    EnbSolarPanelScene_AssignWidgetSlotPos(scene, 0x3C, gEnbGp_State_41);
    EnbTitlePanel_BindChild(scene->res_list, 0, scene->widget_6c8);

    EnbSolarPanelScene_AssignWidgetSlotPos(scene, 0x3D, gEnbGp_State_41);
    EnbTitlePanel_BindChild(scene->res_list, 1, scene->widget_6b8);

    for (i = 0; i < 8; i++) {
        void **slot_i = (void **)EnbPtrArray_IndexU32(scene->widget_ptrs, 0x28 + i);
        void *digit_widget = (*slot_i != NULL) ? *slot_i : (void *)gEnbBss_Buffer_451;
        EnbMenuWidget_SetTextId(digit_widget, scene->digits[i] + 2000);
    }

    EnbSolarPanelScene_AssignWidgetSlotPos(scene, 0x3E, gEnbGp_State_41);
    EnbEchoSoundSys_PlayEntry2D(gEnbEcho3_AppInstancePtr, 0x197, 1.0f);
    EnbListCursor_SetSoundAndPos(&scene->sub_648, 0x199, (const EnbVec3f *)(const void *)gEnbGp_State_41);
    EnbListCursor_SetSoundAndPos(&scene->sub_5bc, 0x193, (const EnbVec3f *)(const void *)gEnbGp_State_41);

    sceVu0CopyMatrix(local_mat, kEnbStr_EmptySceneName);
    local_mat[3][1] += -10000.0f;
    sceVu0CopyMatrix(work_mat, local_mat);

    world = (EnbSolarPanelWorldView *)gEnbWorld_ActiveInstance;
    saved_slot = world->saved_cam_slot_2388;
    sceVu0CopyMatrix(cam_mat, work_mat);
    world->cam_slot_2230 = saved_slot;
    sceVu0CopyMatrix(world->cam_mat_2240, cam_mat);

    EnbGhostScene_DispatchEvent(scene->world_scene, 0x1542, 0);
    scene->exit_flag = 1;
    EnbMemTracker_DetachScope(&mem_scope, -1);
}

/* 0x0022F6C0 */
s32 EnbSolarPanelScene_OpenScene(void *scene_raw, void *owner_raw) {
    EnbSolarPanelSceneView *scene = (EnbSolarPanelSceneView *)scene_raw;
    EnbSolarPanelScene_ResetSubResources(scene);
    scene->owner_scene = owner_raw;
    scene->world_scene = (EnbSolarPanelWorldSceneView *)EnbWorld_SwitchScene(
        gEnbWorld_ActiveInstance,
        kEnbStr_m_107_00);
    EnbGhostScene_SetActive(scene->world_scene, 1);
    return 1;
}

/* 0x0022F750 */
void *EnbSolarPanelScene_Construct(void *scene_raw) {
    EnbSolarPanelSceneView *scene = (EnbSolarPanelSceneView *)scene_raw;
    u8 *res_base = scene->res_list;

    EnbRenderChainBinding_Init((EnbRenderChainBinding *)scene, 0);
    scene->vtable = gEnbData_Table_500;
    scene->sub_vtable_04 = gEnbData_Table_501;

    EnbFileMgrHandle_Init(scene->file_bind);
    *(u32 *)(scene->file_bind + 4) = (u32)(uptr)kEnbSceneLinkCursor_Vtable;
    *(u32 *)(scene->file_bind + 8) = 0U;
    *(u32 *)(scene->file_bind + 12) = 0U;
    scene->file_bind[0x10] = 0U;
    EnbTaggedTaskDescriptor_Init((EnbTaggedTaskDescriptor *)scene->fs_handle, (u32)(uptr)scene->file_bind, 1U);
    scene->task_pushed = 0;

    EnbGhostWorldRegionNode_Construct(res_base);
    *(const void **)res_base = gEnbData_Table_147;
    EnbChannelDescriptor_Init((EnbChannelDescriptor *)(res_base + 0x70));
    EnbInlineByteStream_Init((EnbInlineByteStream *)(res_base + 0x2AC));
    EnbGhostRegionTable7c_Construct(res_base + 0x3C4);
    EnbGhostCamAuxRect_Init(res_base + 0x510);
    EnbDrawViewport_Construct(res_base);
    EnbTitleListSlot_ConstructDebug(scene->slot_array_1c8);

    *(u32 *)&scene->sub_648 = (u32)(uptr)gEnbData_Table_429;
    *(u32 *)((u8 *)&scene->sub_648 + 4) = 0U;
    *(u32 *)((u8 *)&scene->sub_648 + 8) = 0U;
    *(u32 *)((u8 *)&scene->sub_648 + 0x10) = 0U;
    *(u32 *)((u8 *)&scene->sub_648 + 0x0C) = 0U;
    *((u8 *)&scene->sub_648 + 0x14) = 0U;
    *(u32 *)((u8 *)&scene->sub_648 + 0x18) = (u32)(uptr)EnbMath_ClampS32Range;
    EnbTitleCursor_ResetState(&scene->sub_648);

    EnbSceneSlotAccessor_Init((EnbSceneSlotAccessor *)scene->widget_6b8, -1);
    EnbSceneSlotAccessor_Init((EnbSceneSlotAccessor *)scene->widget_6c8, -1);
    *(u32 *)scene->widget_6b8 = (u32)(uptr)gEnbData_Table_477;

    scene->owner_scene = NULL;
    scene->world_scene = NULL;
    scene->exit_flag = 0;
    return scene_raw;
}

/* 0x0022F8A0 */
const void *EnbSolarPanelScene_GetTypeInfo(void) {
    return kEnbRoData_Table_2536;
}

/* 0x0022F8B0 */
void EnbSolarPanelScene_RenderThunk(void *sub_raw, void *viewport_raw) {
    EnbSolarPanelScene_Render((u8 *)sub_raw - 4, viewport_raw);
}

/* 0x0022F8C0 */
void *EnbSolarPanelScene_DestroyThunk(void *sub_raw, s16 delete_flag) {
    return EnbSolarPanelScene_Destroy((u8 *)sub_raw - 4, delete_flag);
}

/* 0x0022F8D0 */
s32 EnbSolarPanelGhostSync_UpdateTarget(void *sync_raw, void *out_state_raw) {
    const EnbSolarGhostSyncCtrlView *sync = (const EnbSolarGhostSyncCtrlView *)sync_raw;
    EnbSolarGhostSyncStateOut *out_state = (EnbSolarGhostSyncStateOut *)out_state_raw;
    const EnbSolarGhostTargetActorView *actor = sync->actor_wrap_28->actor_04;
    const EnbSolarPanelWorldView *world = (const EnbSolarPanelWorldView *)gEnbWorld_ActiveInstance;
    const EnbSolarEnvRootView *env_root = (const EnbSolarEnvRootView *)gEnbScene_DefaultEnvRootPtr;
    const EnbSolarEnvMetricsView *metrics;
    const EnbSolarGhostColliderView *collider;
    f32 dx;
    f32 dz;
    f32 dist_xz;
    f32 d_horiz;
    f32 dy;
    f32 min_zero_src;

    if (actor->target_id_10 == 0 || world->active_id != actor->target_id_10) {
        out_state->ready_40 = 0;
        return 0;
    }

    collider = actor->collider_44;
    sceVu0CopyMatrix(out_state->mat_00, world->target_mat_1550);

    dx = out_state->mat_00[3][0] - actor->pos_170.x;
    dz = out_state->mat_00[3][2] - actor->pos_170.z;
    dist_xz = sqrtf(dx * dx + dz * dz);

    metrics = env_root->sub_04->metrics_24;
    d_horiz = dist_xz - collider->radius_00 - metrics->player_radius;
    min_zero_src = *EnbMath_MaxF32Ptr((const f32 *)(const void *)kEnbRoData_Table_1041, &d_horiz);
    out_state->dist_44 = min_zero_src;

    dy = out_state->mat_00[3][1] - actor->pos_170.y;
    if (dy > metrics->player_half_height) {
        out_state->dy_48 = dy - metrics->player_half_height;
    } else if (-dy <= collider->half_height_04) {
        out_state->dy_48 = 0.0f;
    } else {
        out_state->dy_48 = -dy - collider->half_height_04;
    }

    out_state->ready_40 = (out_state->dist_44 < 0.1f && out_state->dy_48 < 0.1f) ? 1U : 0U;
    return 1;
}

/* 0x0022FA90 */
void EnbSolarPanelMi2_TriggerAnim04(void *obj_raw, const void *track_raw) {
    EnbSolarGhostAnimCommand cmd;
    CRT__memset(&cmd, 0, sizeof(cmd));
    cmd.track.total_frames = -1;
    cmd.copy_48 = *(const EnbMi2TrackPlayer *)track_raw;
    EnbSolarPanelMi2_SubmitAnimCmd((EnbSolarPanelMi2CtrlView *)obj_raw, 4, &cmd);
}

/* 0x0022FBB0 */
void EnbSolarPanelMi2_TriggerAnim03(void *obj_raw, u32 pos_x_bits, u32 pos_y_bits, u32 pos_z_bits) {
    EnbSolarGhostAnimCommand cmd;
    u32 words[3];
    CRT__memset(&cmd, 0, sizeof(cmd));
    cmd.track.total_frames = -1;
    words[0] = pos_x_bits;
    words[1] = pos_y_bits;
    words[2] = pos_z_bits;
    CRT__memcpy(&cmd.pos_30, words, sizeof(words));
    EnbSolarPanelMi2_SubmitAnimCmd((EnbSolarPanelMi2CtrlView *)obj_raw, 3, &cmd);
}

/* 0x0022FCB0 */
void EnbSolarPanelMi2_TriggerAnim02(void *obj_raw, const void *unused_a1, const void *pos_raw, const void *entry_raw) {
    EnbSolarGhostAnimCommand cmd;
    u32 pos_bits = (u32)(uptr)pos_raw;
    u32 entry_bits = (u32)(uptr)entry_raw;
    (void)unused_a1;
    CRT__memset(&cmd, 0, sizeof(cmd));
    cmd.track.total_frames = -1;
    CRT__memcpy(&cmd.copy_48.cur_frame, &pos_bits, sizeof(u32));
    CRT__memcpy(&cmd.copy_48.start_frame, &entry_bits, sizeof(u32));
    EnbSolarPanelMi2_SubmitAnimCmd((EnbSolarPanelMi2CtrlView *)obj_raw, 2, &cmd);
}

/* 0x0022FDC0 */
void EnbSolarPanelMi2_TriggerAnim01(void *obj_raw, u32 word_a, u32 word_b, u32 word_c) {
    EnbSolarGhostAnimCommand cmd;
    u32 ptr_words[3];
    CRT__memset(&cmd, 0, sizeof(cmd));
    cmd.track.total_frames = -1;
    ptr_words[0] = word_a;
    ptr_words[1] = word_b;
    ptr_words[2] = word_c;
    CRT__memcpy(&cmd.rot_3c, ptr_words, sizeof(ptr_words));
    EnbSolarPanelMi2_SubmitAnimCmd((EnbSolarPanelMi2CtrlView *)obj_raw, 1, &cmd);
}

/* 0x0022FEC0 */
void EnbSolarPanelMi2_TriggerAnim00(void *obj_raw) {
    EnbSolarGhostAnimCommand cmd;
    CRT__memset(&cmd, 0, sizeof(cmd));
    cmd.track.total_frames = -1;
    EnbSolarPanelMi2_SubmitAnimCmd((EnbSolarPanelMi2CtrlView *)obj_raw, 0, &cmd);
}

/* 0x0022FFB0 */
void EnbSolarPanelMi2_StepSync(void *obj_raw, f32 dt) {
    EnbSolarPanelMi2CtrlView *ctrl = (EnbSolarPanelMi2CtrlView *)obj_raw;

    if (ctrl->anim_pending != 0U) {
        EnbOwnedMemBuf arg_buf;

        ctrl->anim_pending = 0;
        EnbGhostEventSource_RemoveListener(ctrl->sync_list_owner + 0x23C, ctrl->actor_ptr);
        ctrl->actor_ptr->vtable->destroy(ctrl->actor_ptr, -1);

        ctrl->active_anim_id = ctrl->pending_anim_id;
        arg_buf.vtable = (const EnbOwnedMemBufVtable *)(const void *)kEnbSceneLinkCursor_Vtable;
        arg_buf.data = ctrl->name_buf_30;
        arg_buf.size = 0x100;
        arg_buf.owned = 0;

        ctrl->actor_ptr = (EnbSolarGhostActorHandleView *)EnbGhostStrategyStates_CreateByKind(
            ctrl->pending_anim_id,
            &arg_buf);
        arg_buf.vtable = (const EnbOwnedMemBufVtable *)(const void *)kEnbSceneLinkCursor_Vtable;
        EnbOwnedMemBuf_Clear(&arg_buf);

        ctrl->actor_ptr->vtable->bind_track(ctrl->actor_ptr, ctrl, &ctrl->track_13c);
        EnbGhostU32Buf_Append(ctrl->sync_list_owner + 0x23C, ctrl->actor_ptr);
    }

    ctrl->actor_ptr->vtable->step(ctrl->actor_ptr, dt);
}
