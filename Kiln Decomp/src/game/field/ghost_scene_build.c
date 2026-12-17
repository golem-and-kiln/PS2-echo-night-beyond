/* Scene runtime object construction, array allocation, resource loading, and destructors. */

#include <stdarg.h>

#include "field/ghost_scene_build.h"
#include "field/ghost_scene_dispatch.h"
#include "field/scene_resource_loader.h"
#include "menu/ghost_draw_debug.h"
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

static void enb_scene_build_ensure_arena(void) {
    if (gEnbMemoryArena_Initialized == 0) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, &gEnbWorld_ArenaAtexitNode);
        gEnbMemoryArena_Initialized = 1;
    }
}

static void enb_format_alloc_tag(char *out_tag, const char *fmt, va_list ap) {
    CRT__strncpy(out_tag, kEnbStr_Empty, 31U);
    out_tag[31U] = '\0';
    if (fmt != NULL) {
        SCE__vsnprintf(out_tag, 32U, fmt, ap);
        out_tag[31U] = '\0';
    } else {
        out_tag[0] = '\0';
    }
}

static void enb_copy_fixed16(char *dst, const char *src) {
    if (src != NULL) {
        CRT__strncpy(dst, src, 15U);
        dst[15] = '\0';
    } else {
        dst[0] = '\0';
    }
}

static void enb_attach_scene_slot_obj(EnbGhostSceneView *scene, void *slot_raw) {
    EnbSceneMsgSlotObj *slot = slot_raw;

    if (slot->owner_scene == NULL) {
        slot->owner_scene = scene;
        scene->dispatch_cursor.items[scene->dispatch_cursor.count] = slot;
        scene->dispatch_cursor.count += 1;
        slot->vtable->on_attach(slot, scene);
    }
}

static s32 enb_decode_doc_stage_flag(const char *scene_name) {
    EnbWorldCore *world = gEnbWorld_ActiveInstance;
    void *doc_raw = world->doc_ptr;
    EnbDocCore *doc_core = doc_raw;
    s32 major = 0;
    s32 minor = 0;
    u32 key_low = 0U;

    if (SCE__sscanf(scene_name, kEnbStr_m_03d_02d, &minor, &major) == 2) {
        key_low = (u32)((minor * 100) + (major % 100));
    }
    return EnbDocCore_GetKeyValueFlagAlt(doc_core, ENB_SCENE_DOC_FLAG_STAGE_MASK | (key_low & 0xFFFFU), 0);
}

void *EnbGhostRenderSlotNode_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostRenderSlotNode *node = self_raw;

    if (node != NULL) {
        node->vtable = kEnbGhostRenderSlotNode_Vtable;
        node->trail_node_vtable = &kEnbRenderBufferSet_Vtable;
        EnbGhostTrailNode_Cleanup(&node->trail_node_vtable);
        EnbArrayStoragePtr_DestroyFree(&node->storage_slot, -1);
        EnbUiPtrSlot_Destroy(&node->ui_ptr_slot, -1);
        EnbUiNodeSlot_Destroy(&node->ui_node_b, -1);
        EnbUiNodeSlot_Destroy(&node->ui_node_a, -1);
        EnbUiElementSlot_Destroy(&node->ui_elem_slot, -1);
        EnbGhostUiSlot_Destroy(&node->trail_node_vtable, 0);
        node->vtable = kEnbDrawBase_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(node);
        }
    }
    return node;
}

void *EnbGhostSceneObjRoot_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostSceneObjRoot *obj = self_raw;

    if (obj != NULL) {
        obj->vtable = kEnbGhostSceneObjRoot_Vtable;
        obj->sub_vtable = kEnbGhostSceneObjSub_Vtable;
        EnbGhostSceneObj_CleanupTail(obj);
        EnbGhostVmdFilter_Destroy(&obj->vmd_filter, -1);

        obj->sub_node_b.vtable = kEnbGhostSubNodeB_Vtable;
        obj->sub_node_b.vtable = kEnbDrawBase_Vtable;
        obj->sub_node_c.vtable = kEnbGhostSubNodeC_Vtable;
        obj->sub_node_c.vtable = kEnbDrawBase_Vtable;
        obj->sub_node_d.vtable = kEnbGhostSubNodeD_Vtable;
        obj->sub_node_d.vtable = kEnbDrawBase_Vtable;

        obj->sound_ref_vtable = kEnbGhostSoundRef_Vtable;
        obj->sound_slot_vtable = kEnbGhostSoundSlot_Vtable;
        EnbGhostSoundSlot_Destroy(&obj->mi3_player, -1);
        EnbGhostSoundSub_Destroy(&obj->sound_sub_48, -1);
        EnbMi3Obj_BaseDestroy(&obj->sound_slot_vtable, 0);

        obj->loader_sub_vtable = kEnbSceneLoaderSubObj_Vtable;
        {
            const void *lsub_raw = obj->loader_sub_vtable;
            const EnbGhostLoaderSubVtable *lsub = lsub_raw;

            lsub->destroy(&obj->loader_sub_vtable);
        }
        obj->loader_sub_vtable = &kEnbMiBase_Vtable;

        if (obj->mi3_array.owned != 0U) {
            CRT____destroy_new_array3(
                obj->mi3_array.data,
                EnbMi3Obj_ConstructThunk,
                EnbMi3Obj_DeleteThunk,
                0);
            obj->mi3_array.owned = 0U;
        }
        obj->mi3_array.data = NULL;
        obj->mi3_array.capacity = 0;

        obj->vtable = kEnbGhostModelNodeBase_Vtable;
        obj->sub_vtable = kEnbGhostModelNodeSub_Vtable;
        EnbRefCountedTarget_Release(&obj->ref_target);
        if (EnbTypeId_IsDefaultSentinel(obj->type_desc) == 0) {
            EnbTypeId_Release(obj->type_desc);
            obj->type_desc = EnbTypeId_GetDefault();
        }
        obj->sub_vtable = kEnbDrawBase_Vtable;
        obj->vtable = kEnbBaseSceneObject_Vtable;
        obj->vtable = kEnbBaseSceneObject_AltVtable;

        if (delete_flag > 0) {
            enb_scene_build_ensure_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, obj);
        }
    }
    return obj;
}

static void enb_build_map_parts_and_objects(EnbGhostSceneView *scene, EnbSceneLayoutData *layout) {
    EnbProfileScopeToken map_scope;
    EnbProfileScopeToken obj_scope;
    s32 i;

    EnbProfileScope_Enter(&map_scope, (u32)(uptr)kEnbStr_MapParts);
    enb_scene_build_ensure_arena();
    scene->map_parts_objs = EnbMemoryArena_AllocInSlotTagged(
        &gEnbMemoryArena, 0U, (layout->map_parts.capacity * ENB_SCENE_OBJ_ELEM_SIZE) + 16, kEnbStr_m_aMapParts);
    CRT____construct_new_array(
        scene->map_parts_objs, EnbGhostSceneObjSlot_Construct, EnbGhostSceneObjRoot_Destroy,
        ENB_SCENE_OBJ_ELEM_SIZE, layout->map_parts.capacity);
    scene->map_parts_count = layout->map_parts.capacity;

    for (i = 0; i < layout->map_parts.capacity; i++) {
        EnbSceneMapLayoutEntry *entries = layout->map_parts.data;
        void *obj = EnbDoorArray_GetByIndex(&scene->map_parts_objs, i);

        EnbGhostSceneObj_InitFromLayout(obj, &entries[i], &scene->env_layer_a);
        enb_attach_scene_slot_obj(scene, EnbDoorArray_GetByIndex(&scene->map_parts_objs, i));
    }
    EnbProfileScope_Exit(&map_scope, -1);

    EnbProfileScope_Enter(&obj_scope, (u32)(uptr)kEnbStr_Object);
    enb_scene_build_ensure_arena();
    scene->map_objects = EnbMemoryArena_AllocInSlotTagged(
        &gEnbMemoryArena, 0U, (layout->objects.capacity * ENB_SCENE_OBJ_ELEM_SIZE) + 16, kEnbStr_m_aMapObject);
    CRT____construct_new_array(
        scene->map_objects, EnbGhostSceneObjSlot_Construct, EnbGhostSceneObjRoot_Destroy,
        ENB_SCENE_OBJ_ELEM_SIZE, layout->objects.capacity);
    scene->map_object_count = layout->objects.capacity;

    for (i = 0; i < layout->objects.capacity; i++) {
        EnbProfileScopeToken item_scope;
        EnbSceneMapLayoutEntry *entries = layout->objects.data;
        void *obj;

        EnbProfileScope_Enter(&item_scope, (u32)(uptr)kEnbStr_d_s);
        obj = EnbDoorArray_GetByIndex(&scene->map_objects, i);
        EnbGhostSceneObj_InitFromLayout(obj, &entries[i], &scene->env_layer_a);
        enb_attach_scene_slot_obj(scene, EnbDoorArray_GetByIndex(&scene->map_objects, i));
        EnbProfileScope_Exit(&item_scope, -1);
    }
    EnbProfileScope_Exit(&obj_scope, -1);
}

static void enb_build_charas_and_cameras(EnbGhostSceneView *scene, EnbSceneLayoutData *layout, const EnbSceneLoadArgs *args) {
    EnbProfileScopeToken chara_scope;
    EnbProfileScopeToken cam_scope;
    s32 i;

    EnbProfileScope_Enter(&chara_scope, (u32)(uptr)kEnbStr_Chara);
    EnbGhostScene_AllocCharaArray(&scene->chara_layout_list, layout->charas.capacity, kEnbStr_m_aGhost);

    for (i = 0; i < layout->charas.capacity; i++) {
        EnbSceneCharaLayoutEntry *chara_entries = layout->charas.data;
        EnbSceneCharaLayoutEntry *entry = &chara_entries[i];
        void *model_slot = NULL;

        if ((u32)entry->model_id < (u32)scene->env_layer_a.render_groups.capacity) {
            EnbMapEnvModelSlot *slots = scene->env_layer_a.render_groups.data;

            model_slot = &slots[entry->model_id];
        }

        if (model_slot == NULL) {
            if (gEnbWorld_WarnMissingGhostModel != 0U) {
                s32 skip_prompt = EnbDebug_AssertPrompt(
                    kEnbStr_EN3_World_cpp, ENB_SCENE_WORLD_CPP_ERR_LINE, kEnbStr_WarnMissingGhostModelFmt, entry->model_id);
                gEnbWorld_WarnMissingGhostModel = ((skip_prompt & 0xFF) == 0) ? 1U : 0U;
            }
        } else {
            EnbGhostActor *actors = scene->chara_layout_list.data;
            EnbGhostActor *actor = &actors[i];
            EnbVec4f pos;
            EnbVec4f ang;

            EnbGhostActor_InitFromTableAndConfig(actor, entry->ctrl_id, entry->name, model_slot);
            pos.x = entry->pos.x;
            pos.y = entry->pos.y;
            pos.z = entry->pos.z;
            pos.w = 1.0f;
            ang.x = entry->ang.x;
            ang.y = entry->ang.y;
            ang.z = entry->ang.z;
            ang.w = 1.0f;
            (void)ang;
            EnbGhostLayout_ApplySpawnPose(scene, actor, &pos);
        }
    }
    EnbProfileScope_Exit(&chara_scope, -1);

    EnbProfileScope_Enter(&cam_scope, (u32)(uptr)kEnbStr_MonitorCam);
    EnbGhostScene_AllocMapObjArray(&scene->monitor_layout_list, layout->cameras.capacity, kEnbStr_m_aMonitorCam);

    for (i = 0; i < layout->cameras.capacity; i++) {
        EnbSceneCamLayoutEntry *cam_entries = layout->cameras.data;
        EnbMonitorCamSlot *cams = scene->monitor_layout_list.data;
        EnbMonitorCamSlot *cam = &cams[i];

        EnbGhostCamCtrl_ConfigureRegion(cam, args, &cam_entries[i]);
        enb_attach_scene_slot_obj(scene, cam);
    }
    EnbProfileScope_Exit(&cam_scope, -1);
}

s32 EnbGhostScene_BuildScene(void *scene_raw, const void *load_args) {
    EnbGhostSceneView *scene = scene_raw;
    const EnbSceneLoadArgs *args = load_args;
    EnbProfileScopeToken ot_scope;
    EnbProfileScopeToken res_scope;
    EnbSceneLayoutData *layout = NULL;
    char prop_path[272];
    char sound_path[272];
    char scene_buf[16];
    s32 stage_tier;
    void *ptr_slot_0;
    EnbGhostRenderSlotNode *slot_node;
    EnbSceneRefHandle tmp_audio;

    EnbGhostLayout_Cleanup(scene);

    EnbProfileScope_Enter(&ot_scope, (u32)(uptr)kEnbStr_SceneOt);
    EnbGhostModelSys_InitDrawOrderMenu(&scene->model_sys, scene);
    EnbProfileScope_Exit(&ot_scope, -1);

    EnbGhostTargetPool_Reset(&scene->target_pool_head);

    EnbProfileScope_Enter(&res_scope, (u32)(uptr)kEnbStr_Resource);
    EnbMapEnvLayer_LoadResourceTxt(&scene->env_layer_a, args->scene_name);
    EnbProfileScope_Exit(&res_scope, -1);

    EnbPathStatic_Format(prop_path, 1, kEnbStr_scene_s_property_txt, args);
    EnbGhostFogWrap_LoadPropertyTxt(&scene->fog_wrap, prop_path);

    EnbPathStatic_Format(sound_path, 1, kEnbStr_scene_s_sound_txt, args);
    {
        void *env_b_raw = &scene->env_layer_b;

        EnbReverbRegionTable_LoadIni(env_b_raw, sound_path);
    }

    scene->extra_light_rig.shadow_color_a.x = ENB_SCENE_SHADOW_PARAM_A_F32;
    scene->extra_light_rig.shadow_color_a.y = ENB_SCENE_SHADOW_PARAM_A_F32;
    scene->extra_light_rig.shadow_color_a.z = ENB_SCENE_SHADOW_PARAM_A_F32;
    scene->extra_light_rig.shadow_color_a.w = 0.0f;
    scene->extra_light_rig.shadow_color_b.x = ENB_SCENE_SHADOW_PARAM_B_F32;
    scene->extra_light_rig.shadow_color_b.y = ENB_SCENE_SHADOW_PARAM_B_F32;
    scene->extra_light_rig.shadow_color_b.z = ENB_SCENE_SHADOW_PARAM_B_F32;
    scene->extra_light_rig.shadow_color_b.w = 0.0f;
    scene->extra_light_rig.shadow_color_c.x = ENB_SCENE_SHADOW_PARAM_B_F32;
    scene->extra_light_rig.shadow_color_c.y = ENB_SCENE_SHADOW_PARAM_B_F32;
    scene->extra_light_rig.shadow_color_c.z = ENB_SCENE_SHADOW_PARAM_B_F32;
    scene->extra_light_rig.shadow_color_c.w = 0.0f;

    scene->extra_light_rig.fog_clear_color.x = (f32)scene->fog_wrap.ambient_bytes[0] * ENB_SCENE_COLOR_INV_255;
    scene->extra_light_rig.fog_clear_color.y = (f32)scene->fog_wrap.ambient_bytes[1] * ENB_SCENE_COLOR_INV_255;
    scene->extra_light_rig.fog_clear_color.z = (f32)scene->fog_wrap.ambient_bytes[2] * ENB_SCENE_COLOR_INV_255;
    scene->extra_light_rig.fog_clear_color.w = (f32)scene->fog_wrap.ambient_bytes[3] * ENB_SCENE_COLOR_INV_255;

    enb_copy_fixed16(scene_buf, kEnbStr_ReverbDefaultEmpty);
    enb_copy_fixed16(scene_buf, args->scene_name);
    stage_tier = enb_decode_doc_stage_flag(scene_buf) * 33;
    if (stage_tier >= 99) {
        stage_tier = 100;
    } else if (stage_tier < 0) {
        stage_tier = 0;
    }
    scene->fog_ctrl.params.elapsed_time = 0.0f;
    scene->fog_ctrl.params.fade_duration = 0.0f;
    scene->fog_ctrl.params.start_density = scene->fog_ctrl.params.cur_level;
    scene->fog_ctrl.params.target_density = (f32)stage_tier;

    if (scene->env_layer_a.env_groups.capacity > 0) {
        layout = scene->env_layer_a.env_groups.data;
    }

    EnbPtrStorage_AllocDefault(&scene->dispatch_storage, 128);
    ptr_slot_0 = EnbPtrArrayCursor_GetSlot(&scene->dispatch_storage, 0);
    EnbPtrArrayCursor_Init(&scene->dispatch_cursor, ptr_slot_0, 128);

    if (layout != NULL) {
        enb_build_map_parts_and_objects(scene, layout);
        enb_build_charas_and_cameras(scene, layout, args);
    }

    EnbGhostObjGroup_Setup(&scene->obj_group, 64);
    EnbGhostTail_SetShadowActive(&scene->tail_sub, 0, scene->fog_wrap.flags_byte & 4U ? 1 : 0);
    EnbGhostTail_SetMirrorPlane(
        &scene->tail_sub, 0, scene->fog_wrap.mirror_plane_id, &scene->fog_wrap.mirror_pos);

    slot_node = EnbMemoryArena_OpNewArray(ENB_SCENE_RENDER_SLOT_NODE_ALLOC_BYTES, kEnbStr_GhostProjection);
    if (slot_node != NULL) {
        slot_node->vtable = kEnbDrawBase_Vtable;
        EnbDrawZOrderTable_Construct(&slot_node->trail_node_vtable);
        slot_node->vtable = kEnbGhostRenderSlotNode_Vtable;
    }
    scene->extra_light_rig.zorder_render_node = slot_node;
    EnbGhostRenderNode_Attach(scene->extra_light_rig.zorder_render_node);

    void *fog_wrap_raw = &scene->fog_wrap;

    scene->fog_ctrl.ambient_target = fog_wrap_raw;
    CRT__memcpy(scene->fog_ctrl.params.color_keyframes, scene->fog_wrap.fog_keyframes, 0x48U);
    EnbSceneFogParams_Update(&scene->fog_ctrl.params);

    EnbSceneRefHandle_FromSoundMgr(&tmp_audio, args->sfx_mgr);
    EnbSceneAudioPool_Bind(&scene->emitter_handle, &tmp_audio);
    EnbRefCountedHandle_Release(&tmp_audio);
    return 1;
}

s32 EnbGhostScene_AllocMapObjArray(EnbArrayStorage *arr, s32 count, const char *fmt, ...) {
    char tag_buf[32];
    va_list ap;

    if (arr->owned != 0U) {
        CRT____destroy_new_array3(
            arr->data, EnbGhostTriggerSlot_Destroy, EnbWorld_DeleteArrayElemSlot0, 0);
        arr->owned = 0U;
    }
    arr->data = NULL;
    arr->capacity = 0;

    if (count > 0) {
        void *mem;

        va_start(ap, fmt);
        enb_format_alloc_tag(tag_buf, fmt, ap);
        va_end(ap);

        mem = EnbMemoryArena_AllocInSlotTagged(
            &gEnbMemoryArena, 0U, (u32)((count * ENB_MONITOR_CAM_ELEM_SIZE) + 16), tag_buf);
        arr->data = CRT____construct_new_array(
            mem, EnbGhostCamCtrl_Construct, EnbGhostTriggerSlot_Destroy, ENB_MONITOR_CAM_ELEM_SIZE, count);
        arr->capacity = count;
        arr->owned = 1U;
    }
    return arr->data != NULL;
}

s32 EnbGhostScene_AllocCharaArray(EnbArrayStorage *arr, s32 count, const char *fmt, ...) {
    char tag_buf[32];
    va_list ap;

    if (arr->owned != 0U) {
        CRT____destroy_new_array3(
            arr->data, EnbGhostScriptSlot_Destroy, EnbWorld_DeleteArrayElemSlot0, 0);
        arr->owned = 0U;
    }
    arr->data = NULL;
    arr->capacity = 0;

    if (count > 0) {
        void *mem;

        va_start(ap, fmt);
        enb_format_alloc_tag(tag_buf, fmt, ap);
        va_end(ap);

        mem = EnbMemoryArena_AllocInSlotTagged(
            &gEnbMemoryArena, 0U, (u32)((count * ENB_CHARA_SLOT_ELEM_SIZE) + 16), tag_buf);
        arr->data = CRT____construct_new_array(
            mem, EnbGhostCharaSlot_Construct, EnbGhostScriptSlot_Destroy, ENB_CHARA_SLOT_ELEM_SIZE, count);
        arr->capacity = count;
        arr->owned = 1U;
    }
    return arr->data != NULL;
}

void *EnbGhostCharaSlot_Construct(void *chara_raw) {
    EnbGhostActor *actor = chara_raw;
    EnbGhostSub1A8 *sub1a8 = &actor->sub_1a8;

    actor->vtable = kEnbBaseSceneObject_AltVtable;
    actor->vtable = kEnbBaseSceneObject_Vtable;
    actor->sub_vtable = kEnbDrawBase_Vtable;
    actor->vtable = kEnbGhostModelNodeBase_Vtable;
    actor->sub_vtable = kEnbGhostModelNodeSub_Vtable;
    actor->type_id_0c = EnbTypeId_GetDefault();
    EnbRefCountedTarget_Init(&actor->ref_target_14);
    EnbGhostActorSub_Init(actor);

    actor->vtable = &kEnbGhostActor_Vtable;
    actor->sub_vtable = &kEnbGhostActorSub_Vtable;
    CRT__strncpy(actor->name_1c.text, kEnbStr_Empty, 31U);
    actor->name_1c.text[31U] = '\0';
    actor->mi3_array_e0.data = NULL;
    actor->mi3_array_e0.capacity = 0;
    actor->mi3_array_e0.owned = 0U;
    actor->sound_array_f0.data = NULL;
    actor->sound_array_f0.capacity = 0;
    actor->sound_array_f0.owned = 0U;

    actor->render_hook_190.vtable = kEnbGhostRenderHookBase_Vtable;
    actor->render_hook_190.sub_vtable = kEnbGhostRenderHookSub_Vtable;
    actor->render_hook_190.vtable = kEnbGhostRenderHook_Vtable;
    actor->render_hook_190.sub_vtable = kEnbGhostRenderHookEx_Vtable;
    EnbGhostRenderHook_Init(&actor->render_hook_190);

    sub1a8->vtable = kEnbGhostSoundSubB_Vtable;
    sub1a8->sub_vtable = kEnbGhostSoundSubA_Vtable;
    sub1a8->owner_cursor = sub1a8->tail_14;
    sub1a8->mgr_link = NULL;
    sub1a8->state_10 = 4U;
    EnbGhostActor_InitRuntimeState(actor);
    return actor;
}

void *EnbGhostSceneObjSlot_Construct(void *obj_raw) {
    EnbGhostSceneObjRoot *obj = obj_raw;

    obj->vtable = kEnbBaseSceneObject_AltVtable;
    obj->vtable = kEnbBaseSceneObject_Vtable;
    obj->sub_vtable = kEnbDrawBase_Vtable;
    obj->vtable = kEnbGhostModelNodeBase_Vtable;
    obj->sub_vtable = kEnbGhostModelNodeSub_Vtable;
    obj->type_desc = EnbTypeId_GetDefault();
    EnbRefCountedTarget_Init(&obj->ref_target);
    EnbGhostActorSub_Init(obj);

    obj->vtable = kEnbGhostSceneObjRoot_Vtable;
    obj->sub_vtable = kEnbGhostSceneObjSub_Vtable;
    obj->mi3_array.data = NULL;
    obj->mi3_array.capacity = 0;
    obj->mi3_array.owned = 0U;
    obj->loader_sub_vtable = kEnbSceneLoaderSubObj_Vtable;
    EnbSceneLoaderSubObj_InitZero(&obj->loader_sub_vtable);

    obj->sound_slot_vtable = kEnbGhostSoundSlot_Vtable;
    obj->sound_sub_48 = 0U;
    obj->sound_word_4c = 0U;
    obj->sound_flag_50 = 0U;
    {
        void *mi3_raw = &obj->mi3_player;

        EnbMi3Player_Construct(mi3_raw);
    }
    obj->sound_slot_tail_vtable = &kEnbGhostSoundSlotBase_Vtable;
    obj->sound_word_6c = 0U;
    obj->sound_ref_vtable = kEnbGhostSoundRef_Vtable;
    {
        const void *ref_vt_raw = obj->sound_ref_vtable;
        const EnbGhostTrailNodeVtable *ref_vt = ref_vt_raw;

        ref_vt->init(&obj->sound_ref_vtable);
    }

    obj->sub_node_d.vtable = kEnbGhostSubNodeD_Vtable;
    obj->sub_node_d.owner = obj;
    obj->sub_node_c.vtable = kEnbGhostSubNodeC_Vtable;
    obj->sub_node_c.owner = obj;
    obj->sub_node_c.reserved_08 = 0U;
    obj->sub_node_c.reserved_0c = 0U;
    obj->sub_node_c.reserved_10 = 0U;
    obj->sub_node_b.vtable = kEnbGhostSubNodeB_Vtable;
    obj->sub_node_b.owner = obj;
    obj->vmd_filter.vtable = kEnbGhostVmdFilter_Vtable;
    obj->vmd_filter.owner = obj;
    obj->vmd_filter.reserved_08 = 0U;
    obj->vmd_filter.reserved_0c = 0U;
    EnbGhostSceneObj_InitTail(obj);
    return obj;
}

void *EnbGhostSubNodeA_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostSubNodeBase *node = self_raw;

    if (node != NULL) {
        node->vtable = kEnbGhostSubNodeA_Vtable;
        node->vtable = kEnbDrawBase_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(node);
        }
    }
    return node;
}

void *EnbGhostSubNodeB_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostSubNodeBase *node = self_raw;

    if (node != NULL) {
        node->vtable = kEnbGhostSubNodeB_Vtable;
        node->vtable = kEnbDrawBase_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(node);
        }
    }
    return node;
}

void *EnbGhostSubNodeC_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostSubNodeBase *node = self_raw;

    if (node != NULL) {
        node->vtable = kEnbGhostSubNodeC_Vtable;
        node->vtable = kEnbDrawBase_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(node);
        }
    }
    return node;
}

void *EnbGhostSubNodeD_Destroy(void *self_raw, s16 delete_flag) {
    EnbGhostSubNodeBase *node = self_raw;

    if (node != NULL) {
        node->vtable = kEnbGhostSubNodeD_Vtable;
        node->vtable = kEnbDrawBase_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(node);
        }
    }
    return node;
}

void EnbPtrArrayCursor_Init(void *cursor_raw, void *items, s32 capacity) {
    EnbPtrArrayCursor *cursor = cursor_raw;

    cursor->items = items;
    cursor->count = 0;
    cursor->capacity = capacity;
}

void *EnbPtrArrayCursor_GetSlot(void *cursor_raw, s32 idx) {
    EnbArrayStorage *arr = cursor_raw;

    if ((u32)idx < (u32)arr->capacity) {
        void **items = arr->data;

        return &items[idx];
    }
    return NULL;
}

s32 EnbPtrStorage_AllocDefault(EnbArrayStorage *arr, s32 count) {
    return EnbPtrStorage_AllocTagged(arr, count, kEnbStr_TMemory_d_14, count);
}

s32 EnbPtrStorage_AllocTagged(EnbArrayStorage *arr, s32 count, const char *fmt, ...) {
    char tag_buf[32];
    va_list ap;

    if (arr->owned != 0U) {
        EnbMemoryArena_Delete(arr->data);
        arr->owned = 0U;
    }
    arr->data = NULL;
    arr->capacity = 0;

    if (count > 0) {
        void *mem;

        va_start(ap, fmt);
        enb_format_alloc_tag(tag_buf, fmt, ap);
        va_end(ap);

        mem = EnbMemoryArena_OpNew((u32)(count * 4), tag_buf);
        arr->data = mem;
        arr->capacity = count;
        arr->owned = 1U;
    }
    return arr->data != NULL;
}

s32 EnbGhostLayout_LoadResources(void *scene_obj, const void *load_args) {
    EnbGhostSceneView *scene = scene_obj;
    const EnbSceneLoadArgs *args = load_args;
    const u8 *use_bnd = EnbPtr_AdvanceBytes(&gEnbScene_UseStayDataBndFlag, 0);

    if (*use_bnd != 0U) {
        char scene_buf[16];
        char bnd_path[272];
        EnbTaggedTaskDescriptor task_desc;
        s32 ok;

        enb_copy_fixed16(scene_buf, kEnbStr_ReverbDefaultEmpty);
        CRT__strcpy(scene_buf, args->scene_name);
        EnbPathStatic_Format(bnd_path, 2, kEnbStr_s_bnd, scene_buf);
        EnbFileBindHandle_LoadFromFs(&scene->file_mgr_handle, bnd_path);
        EnbTaggedTaskDescriptor_Init(&task_desc, (u32)(uptr)&scene->file_mgr_handle, 1U);
        EnbStackVm_PushWord(&gEnbScene_TaskVm, (u32)(uptr)&task_desc);
        ok = (EnbGhostScene_BuildScene(scene, args) & 0xFF) != 0;
        EnbStackVm_PopWord(&gEnbScene_TaskVm);
        return ok;
    }

    return EnbGhostScene_BuildScene(scene, args);
}
