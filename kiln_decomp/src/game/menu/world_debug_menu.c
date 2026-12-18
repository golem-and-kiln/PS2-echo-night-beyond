#include "menu/world_debug_menu.h"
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

static void enb_world_ensure_arena_registered(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(
            &gEnbMemoryArena,
            EnbMemoryArena_Destroy,
            &gEnbWorld_ArenaAtexitNode);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void enb_world_add_debug_combo_u8(
    EnbTweakerFolder *folder,
    const char *fmt,
    u8 *target_byte,
    const EnbTweakerOption *options,
    s32 max_val) {
    EnbTweakerComboBox *box;

    enb_world_ensure_arena_registered();
    box = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3, 0x74, kEnbStr_ComboBox_4);
    if (box != NULL) {
        s32 found_idx = -1;
        s32 i;

        EnbTweakerIntItem_Init(box, fmt, &box->selected_idx, 0, max_val, 1, 1);
        box->base.vtable = kEnbTweakerComboU8_Vtable;
        box->target_ptr = target_byte;
        box->options = options;

        if (box->base.max_val >= 0) {
            u8 current = *target_byte;
            for (i = 0; i <= box->base.max_val; i++) {
                if ((u8)options[i].value == current) {
                    found_idx = i;
                    break;
                }
            }
        }
        box->selected_idx = found_idx;
    }
    folder->vtable->add_item(folder, box, 1);
}

void EnbGhostScene_BuildDebugMenu(void *scene_raw, void *root_folder_raw) {
    EnbGhostSceneAccessView *scene = scene_raw;
    EnbTweakerFolder *root_folder = root_folder_raw;
    EnbTweakerFolder *scene_folder;
    EnbTweakerFolder *prop_folder;
    EnbTweakerFolder *draw_folder;
    EnbTweakerFolder *fog_folder;
    s32 i;

    scene_folder = EnbTweakerFolder_Create(
        root_folder,
        kEnbStr_SceneHeaderFmt,
        scene->id_str,
        scene->name_32);
    scene->debug_folder_4ea0 = scene_folder;

    prop_folder = EnbTweakerFolder_Create(
        scene_folder,
        kEnbStr_SceneEnv_FolderProperty);
    EnbTweakerFolder_Cleanup(
        &gEnbDebugMenu_TweakerRoot->pad_00[0x150],
        prop_folder,
        scene->fog_wrap_4bf0,
        0x84);

    draw_folder = EnbTweakerFolder_Create(scene_folder, kEnbStr_FolderDraw);
    enb_world_add_debug_combo_u8(
        draw_folder,
        kEnbStr_DbgMapFmt,
        &gEnbDebug_MapDrawMode,
        kEnbDebugOpt_MapDraw,
        4);
    enb_world_add_debug_combo_u8(
        draw_folder,
        kEnbStr_DbgObjFmt,
        &gEnbDebug_ObjDrawMode,
        kEnbDebugOpt_ObjDraw,
        4);
    enb_world_add_debug_combo_u8(
        draw_folder,
        kEnbStr_DbgPlayerFmt,
        &gEnbDebug_PlayerDrawMode,
        kEnbDebugOpt_PlayerDraw,
        2);
    enb_world_add_debug_combo_u8(
        draw_folder,
        kEnbStr_DbgGhostFmt,
        &gEnbDebug_GhostDrawMode,
        kEnbDebugOpt_GhostDraw,
        4);
    enb_world_add_debug_combo_u8(
        draw_folder,
        kEnbStr_DbgEffectRangeFmt,
        &gEnbDebug_EffectRangeVisible,
        kEnbDebugOpt_OffOnPair,
        1);
    enb_world_add_debug_combo_u8(
        draw_folder,
        kEnbStr_DbgVisorFmt,
        &gEnbDebug_VisorVisible,
        kEnbDebugOpt_OffOnPair,
        1);
    enb_world_add_debug_combo_u8(
        draw_folder,
        kEnbStr_DbgPlayerLosFmt,
        &gEnbDebug_PlayerLosVisible,
        kEnbDebugOpt_OffOnPair,
        1);
    enb_world_add_debug_combo_u8(
        draw_folder,
        kEnbStr_DbgCameraLosFmt,
        &gEnbDebug_CameraLosVisible,
        kEnbDebugOpt_OffOnPair,
        1);

    fog_folder = EnbTweakerFolder_Create(scene_folder, kEnbStr_FolderFog);
    for (i = 0; i < scene->fog_sub_count; i++) {
        EnbTweakerFolder *sub_fog = EnbTweakerFolder_Create(
            fog_folder,
            kEnbStr_FogIndexFmt,
            i);
        EnbTweakerBuildObj *item = scene->fog_sub_items[i];
        item->vtable->build_menu(item, sub_fog);
    }

    EnbSceneEnvDebug_BuildMenu(&scene->fog_ctrl, fog_folder);
}

void *EnbGhostScene_GetDebugSubFolder(void *scene_raw) {
    EnbGhostSceneAccessView *scene = scene_raw;

    return scene->debug_root->sub_data;
}

void EnbGhostScene_ResetDebugState(void *scene_raw) {
    EnbGhostSceneState *scene = scene_raw;

    EnbSceneExtra4CE0_Reset(&scene->extra_4ce0);
    scene->nav_data = NULL;
    scene->nav_count = 0;
    scene->doors = NULL;
    scene->door_count = 0;
    scene->env_layer_c.base_count = 0U;
    scene->array_4d54.data = NULL;
    scene->array_4d60.capacity = 0;
    scene->debug_handle_state = 0U;
    scene->tail_4e60.debug_folder_4ea0 = NULL;
}
