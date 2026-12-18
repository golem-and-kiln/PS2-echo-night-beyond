/* Scene object lookup, actor attachment/spawn placement, rendering, and teardown. */

#include <string.h>

#include "field/ghost_scene_dispatch.h"
#include "render/ghost_gif_packets.h"
#include "field/ghost_scene_build.h"
#include "field/scene_resource_loader.h"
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

void *EnbScene_FindObjectByName(void *scene_raw, const char *name) {
    EnbGhostSceneView *scene = scene_raw;
    s32 i;

    for (i = 0; i < scene->dispatch_cursor.count; i++) {
        EnbSceneMsgSlotObj *obj = scene->dispatch_cursor.items[i];
        const char *obj_name = obj->vtable->get_name(obj);

        if (strcmp(obj_name, name) == 0) {
            return obj;
        }
    }
    return NULL;
}

s32 EnbScene_DetachGhostActor(void *scene_raw, void *actor_raw) {
    EnbGhostSceneView *scene = scene_raw;
    s32 count = scene->dispatch_cursor.count;
    s32 i;

    for (i = 0; i < count; i++) {
        if (scene->dispatch_cursor.items[i] == actor_raw) {
            EnbSceneMsgSlotObj *found = scene->dispatch_cursor.items[i];

            found->owner_scene = NULL;
            EnbDispatchArray_EraseAt(&scene->dispatch_cursor, i);
            found->vtable->on_detach(found, scene_raw);
            return 1;
        }
    }
    return 0;
}

s32 EnbGhostLayout_ApplySpawnPose(void *scene_obj, void *voice_sub, const void *pose_desc) {
    EnbGhostSceneView *scene = scene_obj;
    EnbSceneMsgSlotObj *actor = voice_sub;
    EnbGhostSceneView *prev_scene = actor->owner_scene;

    if (prev_scene != NULL && prev_scene != scene) {
        s32 i;

        for (i = 0; i < prev_scene->dispatch_cursor.count; i++) {
            if (prev_scene->dispatch_cursor.items[i] == actor) {
                EnbSceneMsgSlotObj *found = prev_scene->dispatch_cursor.items[i];

                found->owner_scene = NULL;
                EnbDispatchArray_EraseAt(&prev_scene->dispatch_cursor, i);
                found->vtable->on_detach(found, prev_scene);
                break;
            }
        }
    }

    actor->owner_scene = scene;
    scene->dispatch_cursor.items[scene->dispatch_cursor.count] = actor;
    scene->dispatch_cursor.count += 1;
    actor->vtable->on_attach(actor, scene);
    actor->vtable->set_spawn_pose(actor, pose_desc);
    return 1;
}

s32 EnbScene_AttachGhostActor(void *scene_raw, void *actor_raw) {
    EnbGhostSceneView *scene = scene_raw;
    EnbSceneMsgSlotObj *actor = actor_raw;

    if (actor->owner_scene == NULL) {
        actor->owner_scene = scene;
        scene->dispatch_cursor.items[scene->dispatch_cursor.count] = actor;
        scene->dispatch_cursor.count += 1;
    }
    return 1;
}

s32 EnbGhostLayout_ApplySpawnIndex(void *scene_obj, void *voice_sub, s32 entry_idx) {
    EnbGhostSceneView *scene = scene_obj;
    EnbSceneMsgSlotObj *actor = voice_sub;
    EnbVec4f pos;
    f32 zero_vec[4];

    if (entry_idx >= 0) {
        pos.x = 0.0f;
        pos.y = 0.0f;
        pos.z = 0.0f;
        pos.w = 1.0f;
        zero_vec[0] = 0.0f;
        zero_vec[1] = 0.0f;
        zero_vec[2] = 0.0f;
        zero_vec[3] = 0.0f;

        if (scene->env_layer_a.env_groups.capacity > 0) {
            EnbSceneLayoutData *layout = scene->env_layer_a.env_groups.data;

            if (layout != NULL && (u32)entry_idx < (u32)layout->entrances.capacity) {
                EnbSceneEntrance *entrances = layout->entrances.data;
                EnbSceneEntrance *entry = &entrances[entry_idx];
                EnbMat44 rot_mat;
                EnbVec4f local_dir;
                EnbVec4f rotated_dir;

                pos.x = entry->pos.x;
                pos.y = entry->pos.y;
                pos.z = entry->pos.z;
                pos.w = 1.0f;

                sceVu0UnitMatrix(&rot_mat);
                sceVu0RotMatrixY(&rot_mat, &rot_mat, entry->rot_y);
                local_dir.x = 0.0f;
                local_dir.y = 0.0f;
                local_dir.z = 1.0f;
                local_dir.w = 1.0f;

                rotated_dir.x = (rot_mat.m[0][0] * local_dir.x) + (rot_mat.m[1][0] * local_dir.y) +
                                (rot_mat.m[2][0] * local_dir.z) + (rot_mat.m[3][0] * local_dir.w);
                rotated_dir.y = (rot_mat.m[0][1] * local_dir.x) + (rot_mat.m[1][1] * local_dir.y) +
                                (rot_mat.m[2][1] * local_dir.z) + (rot_mat.m[3][1] * local_dir.w);
                rotated_dir.z = (rot_mat.m[0][2] * local_dir.x) + (rot_mat.m[1][2] * local_dir.y) +
                                (rot_mat.m[2][2] * local_dir.z) + (rot_mat.m[3][2] * local_dir.w);

                pos.x += rotated_dir.x;
                pos.y += rotated_dir.y;
                pos.z += rotated_dir.z;
                zero_vec[0] = 0.0f;
                zero_vec[1] = entry->rot_y;
                zero_vec[2] = 0.0f;
            }
        }
        actor->vtable->set_spawn_pose(actor, &pos);
        (void)zero_vec;
    }

    if (actor->owner_scene == NULL) {
        actor->owner_scene = scene;
        scene->dispatch_cursor.items[scene->dispatch_cursor.count] = actor;
        scene->dispatch_cursor.count += 1;
        actor->vtable->on_attach(actor, scene);
    }
    return 1;
}

void EnbGhostScene_Render(void *scene_obj, void *viewport_raw, void *renderer_raw) {
    EnbGhostSceneView *scene = scene_obj;
    EnbDrawViewportView *viewport = viewport_raw;
    EnbDrawRendererObj *renderer = renderer_raw;
    void *model_sys_raw = &scene->model_sys;
    EnbGhostModelSysView *model_sys = model_sys_raw;
    EnbProfileScopeToken prof_token;
    EnbSceneFogRenderColor fog_blk;
    void *fog_blk_raw = &fog_blk;
    void *fog_params_raw = &scene->fog_ctrl.params;
    void *renderer_arg = renderer_raw;
    EnbVec4f clear_color;
    const u8 *amb_rgb;
    EnbGhostAudioTagNode audio_tag;
    s32 cam_mode;
    s32 i;

    EnbProfileScope_Enter(&prof_token, 7U);
    renderer->vtable->begin_frame(renderer, viewport);
    cam_mode = renderer->vtable->is_cam_mode(renderer);
    EnbClutGamma_UpdatePalette(&scene->env_sub_4730, cam_mode);
    EnbSceneFogController_BuildRenderColor(fog_blk_raw, fog_params_raw, renderer_arg);
    CRT__memcpy(&viewport->fog_state_390, fog_blk_raw, sizeof(viewport->fog_state_390));

    EnbDrawViewport_SetFogDensity(&scene->draw_hook, &scene->fog_ctrl);
    viewport->render_target_ptr = &scene->target_pool_head;
    viewport->tail_4e60_ptr = &scene->tail_sub;
    EnbGhostRenderNode_ResetBuckets(scene->extra_light_rig.zorder_render_node);
    EnbDrawZOrderTable_ResetBuckets(&model_sys->zorder_main);
    EnbMapEnv_ResetHudBuffer(&model_sys->zorder_aux);
    EnbGhostRenderChannel_ResetCount(&model_sys->sub_42b0.sub_a);
    EnbGhostShadowGroup_ResetCount(&model_sys->sub_42b0.sub_b);
    EnbGhostLightList_ResetCount(&model_sys->sub_42b0.sub_c);
    EnbGhostCamera_Reset(&model_sys->cam_extra);
    EnbDrawZOrderTable_EnqueueDirect(&model_sys->zorder_main, 10, &model_sys->sub_42b0.sub_a.node_04, 0);
    EnbDrawZOrderTable_EnqueueDirect(&model_sys->zorder_main, 10, &model_sys->sub_42b0.sub_b.node_04, 0);
    EnbDrawZOrderTable_EnqueueDirect(&model_sys->zorder_main, 10, &model_sys->sub_42b0.sub_c.node_04, 0);

    model_sys->cam.fov_rad = viewport->camera.fov_rad;
    model_sys->cam.aspect_scale = viewport->camera.aspect_scale;
    model_sys->cam.fog_coeff = viewport->camera.fog_coeff;
    model_sys->cam.viewport_cx = viewport->camera.viewport_cx;
    model_sys->cam.viewport_cy = viewport->camera.viewport_cy;
    model_sys->cam.view_scale = viewport->camera.view_scale;
    sceVu0CopyMatrix(&model_sys->cam.view_mat, &viewport->camera.view_mat);
    sceVu0CopyMatrix(&model_sys->cam.cam_mat, &viewport->camera.cam_mat);
    sceVu0CopyMatrix(&model_sys->zorder_main.view_mat_60, &model_sys->cam.cam_mat);
    sceVu0CopyMatrix(&model_sys->sub_2a20.view_mat_60, &model_sys->cam.cam_mat);
    viewport->model_sys_240_ptr = &model_sys->zorder_aux;

    for (i = 0; i < scene->dispatch_cursor.count; i++) {
        EnbSceneMsgSlotObj *obj = scene->dispatch_cursor.items[i];

        obj->vtable->apply_map_env(obj, model_sys, renderer);
    }

    if (model_sys->zorder_main.target_pool_34->render_count > 0) {
        if (gEnbWorld_DrawOrderEnabled[6] == 1U) {
            EnbDrawZOrderTable_EnqueueDirect(&model_sys->zorder_main, 6, &gEnbGhost_ZbufClearPass, 0);
        }
        if (gEnbWorld_DrawOrderEnabled[6] == 1U) {
            EnbDrawZOrderTable_EnqueueDirect(
                &model_sys->zorder_main, 6, &gEnbGhost_ZbufSetPass, model_sys->zorder_main.order_val_48 - 1);
        }
    }

    scene->obj_group.vtable->apply_map_env(&scene->obj_group, model_sys, renderer);

    for (i = 0; i < scene->chara_array.capacity; i++) {
        EnbSceneMsgSlotObj **items = scene->chara_array.data;
        EnbSceneMsgSlotObj *chara = items[i];

        if (gEnbWorld_DrawOrderEnabled[8] == 1U) {
            EnbDrawZOrderTable_EnqueueDirect(&model_sys->zorder_main, 8, &chara->reserved_04, 0);
        }
    }

    for (i = 0; i < scene->monitor_cam_array.capacity; i++) {
        EnbGhostRenderCamItem **items = scene->monitor_cam_array.data;
        EnbGhostRenderCamItem *cam_item = items[i];

        cam_item->scale_2c = 1.0f;
        if (gEnbWorld_DrawOrderEnabled[7] == 1U) {
            EnbDrawZOrderTable_EnqueueProjected(&model_sys->sub_2a20, 15, &cam_item->sub_04, &cam_item->world_pos);
        }
    }

    audio_tag.vtable = kEnbGhostAudioTagNode_Vtable;
    audio_tag.model_sys_ptr = model_sys;
    EnbSceneAudioPool_SubmitTag(&scene->emitter_handle, &audio_tag);

    if (gEnbWorld_DrawOrderEnabled[7] == 1U) {
        EnbDrawZOrderTable_EnqueueDirect(&model_sys->sub_2a20, 15, scene->extra_light_rig.zorder_render_node, 0);
    }

    amb_rgb = (renderer->vtable->is_cam_mode(renderer) == 0)
        ? scene->fog_ctrl.blended_ambient_rgb
        : scene->fog_ctrl.blended_cam_ambient_rgb;

    clear_color.x = (f32)amb_rgb[0] * ENB_SCENE_COLOR_INV_255_F32;
    clear_color.y = (f32)amb_rgb[1] * ENB_SCENE_COLOR_INV_255_F32;
    clear_color.z = (f32)amb_rgb[2] * ENB_SCENE_COLOR_INV_255_F32;
    clear_color.w = (f32)amb_rgb[3] * ENB_SCENE_COLOR_INV_255_F32;
    scene->extra_light_rig.fog_clear_color = clear_color;

    EnbGhostRenderPass_SubmitReset(&gEnbGhost_ResetGsPass, model_sys, renderer);
    EnbGhostDrawHook_Submit(&scene->draw_hook, model_sys, renderer);
    EnbDrawViewport_SetLightRig(viewport_raw, &scene->extra_light_rig.light_rig);
    EnbGhostModelSys_DispatchDrawOrders(model_sys, viewport_raw);
    renderer->vtable->end_frame(renderer, viewport);
    EnbProfileScope_Exit(&prof_token, -1);
}

void EnbGhostScene_DefaultRenderPass(void *scene_raw, void *viewport_raw) {
    EnbDrawRendererRawObj default_renderer;

    default_renderer.vtable = kEnbGhostDefaultRenderer_Vtable;
    EnbGhostScene_Render(scene_raw, viewport_raw, &default_renderer);
}

void EnbGhostScene_StepDispatchFixed(void *scene_raw, f32 dt) {
    EnbGhostSceneView *scene = scene_raw;
    s32 i;

    EnbGhostTargetPool_StepFixed(&scene->target_pool_head, dt);
    for (i = 0; i < scene->dispatch_cursor.count; i++) {
        EnbSceneMsgSlotObj *obj = scene->dispatch_cursor.items[i];

        obj->vtable->step_fixed(obj, dt);
    }
    EnbSceneAudioPool_Step(&scene->emitter_handle, dt);
    {
        void *fog_ctrl_raw = &scene->fog_ctrl;

        EnbSceneFogController_Step(fog_ctrl_raw, dt);
    }
    EnbWorldStepTimer_Update(gEnbWorld_StepTimerState, dt);
}

void EnbGhostLayout_StepFrame(void *scene_obj, f32 dt) {
    EnbGhostSceneView *scene = scene_obj;
    EnbProfileScopeToken prof_token;
    s32 i;

    EnbProfileScope_Enter(&prof_token, 8U);
    EnbGhostObjGroup_Step(&scene->obj_group);
    EnbGhostTargetPool_StepFrame(&scene->target_pool_head);

    for (i = 0; i < scene->dispatch_cursor.count; i++) {
        EnbSceneMsgSlotObj *obj = scene->dispatch_cursor.items[i];

        obj->vtable->step_anim(obj, dt);
    }

    for (i = 0; i < scene->chara_array.capacity; i++) {
        EnbSceneMsgSlotObj **items = scene->chara_array.data;
        EnbSceneMsgSlotObj *chara = items[i];

        chara->vtable->step_anim(chara, dt);
    }

    for (i = 0; i < scene->monitor_cam_array.capacity; i++) {
        EnbSceneMsgSlotObj **items = scene->monitor_cam_array.data;
        EnbSceneMsgSlotObj *cam_item = items[i];

        cam_item->vtable->step_anim(cam_item, dt);
    }

    EnbSceneAudioPool_Step(&scene->emitter_handle, dt);
    {
        void *fog_ctrl_raw = &scene->fog_ctrl;

        EnbSceneFogController_Step(fog_ctrl_raw, dt);
    }
    EnbWorldStepTimer_Update(gEnbWorld_StepTimerState, dt);
    scene->step_elapsed += dt;
    EnbProfileScope_Exit(&prof_token, -1);
}

void EnbGhostLayout_Cleanup(void *layout) {
    EnbGhostSceneView *scene = layout;
    s32 i;

    for (i = 0; i < scene->chara_array.capacity; i++) {
        EnbSceneMsgSlotObj **items = scene->chara_array.data;

        if (items[i] != NULL) {
            items[i]->vtable->destroy(items[i], 1);
        }
    }

    for (i = 0; i < scene->monitor_cam_array.capacity; i++) {
        EnbSceneMsgSlotObj **items = scene->monitor_cam_array.data;

        if (items[i] != NULL) {
            items[i]->vtable->destroy(items[i], 1);
        }
    }

    if (scene->chara_array.owned != 0U) {
        EnbMemoryArena_Delete(scene->chara_array.data);
        scene->chara_array.owned = 0U;
    }
    scene->chara_array.data = NULL;
    scene->chara_array.capacity = 0;

    if (scene->monitor_cam_array.owned != 0U) {
        EnbMemoryArena_Delete(scene->monitor_cam_array.data);
        scene->monitor_cam_array.owned = 0U;
    }
    scene->monitor_cam_array.data = NULL;
    scene->monitor_cam_array.capacity = 0;

    while (scene->dispatch_cursor.count > 0) {
        EnbSceneMsgSlotObj *obj = scene->dispatch_cursor.items[0];

        obj->owner_scene = NULL;
        EnbDispatchArray_EraseAt(&scene->dispatch_cursor, 0);
        obj->vtable->on_detach(obj, scene);
    }

    EnbGhostObjGroup_Cleanup(&scene->obj_group);

    if (scene->monitor_cam_array.owned == 0U && scene->monitor_layout_list.owned != 0U) {
        CRT____destroy_new_array3(
            scene->monitor_layout_list.data,
            EnbGhostTriggerSlot_Destroy,
            EnbWorld_DeleteArrayElemSlot0,
            0);
        scene->monitor_layout_list.owned = 0U;
    }
    scene->monitor_layout_list.data = NULL;
    scene->monitor_layout_list.capacity = 0;

    if (scene->chara_layout_list.owned != 0U) {
        CRT____destroy_new_array3(
            scene->chara_layout_list.data,
            EnbGhostScriptSlot_Destroy,
            EnbWorld_DeleteArrayElemSlot0,
            0);
        scene->chara_layout_list.owned = 0U;
    }
    scene->chara_layout_list.data = NULL;
    scene->chara_layout_list.capacity = 0;

    CRT____destroy_new_array3(
        scene->map_objects,
        EnbGhostSceneObjRoot_Destroy,
        EnbWorld_DeleteArrayElemSlot0,
        0);
    scene->map_objects = NULL;
    scene->map_object_count = 0;

    CRT____destroy_new_array3(
        scene->map_parts_objs,
        EnbGhostSceneObjRoot_Destroy,
        EnbWorld_DeleteArrayElemSlot0,
        0);
    scene->map_parts_objs = NULL;
    scene->map_parts_count = 0;

    EnbSceneAudioPool_Clear(&scene->emitter_handle);
    EnbMapEnvLayer_Cleanup(&scene->env_layer_a);
    EnbGhostTargetPool_Reset(&scene->target_pool_head);
    EnbDrawZOrderAux_Cleanup(&scene->model_sys.zorder_aux);
    EnbGhostTrailNode_Cleanup(&scene->model_sys.zorder_main);
    EnbGhostRenderChannel_Clear(&scene->model_sys.sub_42b0.sub_a);
    EnbGhostShadowGroup_Clear(&scene->model_sys.sub_42b0.sub_b);
    EnbGhostLightList_Clear(&scene->model_sys.sub_42b0.sub_c);

    if (scene->extra_light_rig.zorder_render_node != NULL) {
        EnbGhostSceneObjRoot *render_node = scene->extra_light_rig.zorder_render_node;

        EnbGhostRenderNode_Detach(render_node);
        if (scene->extra_light_rig.zorder_render_node != NULL) {
            EnbSceneMsgSlotObj *node_obj = scene->extra_light_rig.zorder_render_node;

            node_obj->vtable->destroy(node_obj, 1);
        }
    }

    if (scene->debug_folder != NULL) {
        EnbTweakerRootObj *root = gEnbMenu_VmdDebugRootPtr;

        root->vtable->remove_child(root, scene->debug_folder);
    }

    EnbSceneExtra4CE0_Reset(&scene->extra_light_rig);
    scene->map_parts_objs = NULL;
    scene->map_parts_count = 0;
    scene->map_objects = NULL;
    scene->map_object_count = 0;
    scene->dispatch_cursor.count = 0;
    scene->extra_light_rig.zorder_render_node = NULL;
    scene->emitter_handle.active_handle = NULL;
    scene->step_elapsed = 0.0f;
    scene->debug_folder = NULL;
}

const void *EnbGhostScene_GetTypeInfo(void) {
    return kEnbStr_Text_17;
}
