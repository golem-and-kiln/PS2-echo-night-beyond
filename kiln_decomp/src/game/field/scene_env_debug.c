/* Scene environment fog controller, ambient color debug tweaker UI, and scene ID switcher. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif
#include "game_protos.h"
#include "field/scene_env_debug.h"

#define ENB_FOG_TIER_STEP_F      33.0f
#define ENB_RGB_TO_PS2_AMBIENT_F 0.61538464f

static void enb_scene_env_ensure_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(
            &gEnbMemoryArena,
            &EnbMemoryArena_Destroy,
            &gEnbWorld_ArenaAtexitNode);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void enb_scene_env_add_float(
    EnbTweakerFolder *folder,
    const char *fmt,
    f32 *target_val,
    s32 precision_flag,
    f32 min_val,
    f32 max_val,
    f32 step) {
    void *item;

    enb_scene_env_ensure_arena();
    item = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x68, kEnbStr_Tweaker_2);
    if (item != NULL) {
        EnbTweakerFloatItem_Init(item, fmt, target_val, precision_flag, min_val, max_val, step);
    }
    folder->vtable->add_item(folder, item, 1);
}

static void enb_scene_env_add_int(
    EnbTweakerFolder *folder,
    const char *fmt,
    s32 *target_val,
    s32 min_val,
    s32 max_val,
    s32 step,
    s32 flag) {
    void *item;

    enb_scene_env_ensure_arena();
    item = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x68, kEnbStr_Tweaker_3);
    if (item != NULL) {
        EnbTweakerIntItem_Init(item, fmt, target_val, min_val, max_val, step, flag);
    }
    folder->vtable->add_item(folder, item, 1);
}

static void enb_scene_env_add_u8(
    EnbTweakerFolder *folder,
    const char *fmt,
    u8 *target_val,
    s32 min_val,
    s32 max_val,
    s32 step,
    s32 flag) {
    void *item;

    enb_scene_env_ensure_arena();
    item = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x5C, kEnbStr_Tweaker_6);
    if (item != NULL) {
        EnbTweakerU8Item_Init(item, fmt, target_val, min_val, max_val, step, flag);
    }
    folder->vtable->add_item(folder, item, 1);
}

static void enb_scene_env_add_rgb_group(
    EnbTweakerFolder *folder,
    const char *fmt_r,
    const char *fmt_g,
    const char *fmt_b,
    u8 *rgb_ptr,
    s32 step_flag) {
    enb_scene_env_add_u8(folder, fmt_r, &rgb_ptr[0], 0, 255, step_flag, 0);
    enb_scene_env_add_u8(folder, fmt_g, &rgb_ptr[1], 0, 255, step_flag, 0);
    enb_scene_env_add_u8(folder, fmt_b, &rgb_ptr[2], 0, 255, step_flag, 0);
}

static u8 enb_lerp_u8(u8 a, u8 b, f32 t) {
    f32 v = (f32)a + t * ((f32)b - (f32)a);
    return (u8)(s32)v;
}

/* 0x00173F40 */
void EnbSceneFogDebug_AddMenu(EnbSceneFogController *fog_ctrl, EnbTweakerFolder *parent_folder) {
    EnbTweakerFolder *fog_folder = EnbTweakerFolder_Create(parent_folder, kEnbStr_SceneEnv_FolderFog);
    EnbTweakerFolder *prop_folder;

    enb_scene_env_add_float(
        fog_folder,
        kEnbStr_SceneEnv_TargetDensityFmt,
        &fog_ctrl->params.target_density,
        0,
        0.0f,
        100.0f,
        1.0f);
    enb_scene_env_add_float(
        fog_folder,
        kEnbStr_SceneEnv_StartDensityFmt,
        &fog_ctrl->params.start_density,
        0,
        0.0f,
        100.0f,
        1.0f);
    enb_scene_env_add_float(
        fog_folder,
        kEnbStr_SceneEnv_FadeDurationFmt,
        &fog_ctrl->params.fade_duration,
        0,
        0.0f,
        99.9f,
        0.1f);
    enb_scene_env_add_float(
        fog_folder,
        kEnbStr_SceneEnv_ElapsedTimeFmt,
        &fog_ctrl->params.elapsed_time,
        0,
        0.0f,
        99.9f,
        0.1f);

    prop_folder = EnbTweakerFolder_Create(fog_folder, kEnbStr_SceneEnv_FolderProperty);
    EnbTweakerFolder_Cleanup(
        gEnbDebugMenu_TweakerRoot->prop_state,
        prop_folder,
        fog_ctrl,
        0x48);
    EnbTweakerFolder_AddSeparator(fog_folder, kEnbStr_Text_19);
    enb_scene_env_add_float(
        fog_folder,
        kEnbStr_SceneEnv_CurrentDensityFmt,
        &fog_ctrl->params.cur_level,
        0,
        0.0f,
        100.0f,
        1.0f);
    enb_scene_env_add_int(
        fog_folder,
        kEnbStr_SceneEnv_CurrentLevelFmt,
        &fog_ctrl->params.level_tier,
        0,
        3,
        1,
        0);
}

/* 0x001743C0 */
void EnbSceneFogController_BuildRenderColor(
    EnbSceneFogRenderColor *out_color,
    EnbSceneFogParams *params,
    EnbSceneAmbientState *ambient_state) {
    s32 i;

    if (ambient_state->vtable->is_cam_override(ambient_state) == 1U) {
        for (i = 0; i < 3; i++) {
            params->color_u32[i] = (s32)((f32)params->cam_ambient_rgb[i] * ENB_RGB_TO_PS2_AMBIENT_F);
        }
    } else {
        for (i = 0; i < 3; i++) {
            params->color_u32[i] = (s32)((f32)params->ambient_rgb[i] * ENB_RGB_TO_PS2_AMBIENT_F);
        }
    }

    for (i = 0; i < 4; i++) {
        out_color->color_f[i] = params->lerp_color[i];
        out_color->ambient_words[i] = params->color_u32[i];
    }
    out_color->density = params->density_70;
}

/* 0x00174660 */
void EnbSceneFogParams_Update(EnbSceneFogParams *params) {
    f32 level = params->cur_level;
    s32 idx = (s32)(level / ENB_FOG_TIER_STEP_F);
    s32 int_level;

    if (level == 0.0f) {
        params->lerp_color[2] = 0.0f;
        params->lerp_color[3] = 0.0f;
        params->lerp_color[1] = 0.0f;
        params->lerp_color[0] = 0.0f;
    } else if (idx < 3) {
        f32 t = (level - (f32)(idx * 33)) / ENB_FOG_TIER_STEP_F;
        const EnbVec4f *c0 = &params->color_keyframes[idx];
        const EnbVec4f *c1 = &params->color_keyframes[idx + 1];

        params->lerp_color[2] = c0->x + t * (c1->x - c0->x);
        params->lerp_color[3] = c0->y + t * (c1->y - c0->y);
        params->lerp_color[0] = c0->z + t * (c1->z - c0->z);
        params->lerp_color[1] = c0->w + t * (c1->w - c0->w);
    } else {
        const EnbVec4f *c = &params->color_keyframes[idx];

        params->lerp_color[2] = c->x;
        params->lerp_color[3] = c->y;
        params->lerp_color[0] = c->z;
        params->lerp_color[1] = c->w;
    }

    params->color_u32[0] = (s32)params->ambient_rgb[0];
    params->color_u32[1] = (s32)params->ambient_rgb[1];
    params->color_u32[2] = (s32)params->ambient_rgb[2];

    int_level = (s32)params->cur_level;
    if (int_level >= 0x63) {
        params->level_tier = 3;
    } else if (int_level >= 0x42) {
        params->level_tier = 2;
    } else if (int_level >= 0x21) {
        params->level_tier = 1;
    } else {
        params->level_tier = 0;
    }
}

/* 0x001747E0 */
void EnbSceneEnvDebug_BuildMenu(EnbSceneFogController *fog_ctrl, EnbTweakerFolder *root_folder) {
    EnbTweakerFolder *env_folder = EnbTweakerFolder_Create(root_folder, kEnbStr_SceneEnv_FolderRoot);
    EnbTweakerFolder *amb_folder;
    EnbSceneAmbientState *amb;

    if (env_folder == NULL) {
        if (gEnbWorld_WarnSceneEnvDebugMenuFail != 0U) {
            s32 keep = EnbDebug_AssertPrompt(
                kEnbStr_EN3_World_cpp,
                489,
                kEnbStr_SceneEnv_MenuFailMsg);
            gEnbWorld_WarnSceneEnvDebugMenuFail = (u8)keep;
        }
        return;
    }

    EnbSceneFogDebug_AddMenu(fog_ctrl, env_folder);
    amb_folder = EnbTweakerFolder_Create(env_folder, kEnbStr_SceneEnv_FolderAmbient);

    enb_scene_env_add_rgb_group(
        amb_folder,
        kEnbStr_SceneEnv_CurAmbientRFmt,
        kEnbStr_G_d,
        kEnbStr_B_d,
        fog_ctrl->blended_ambient_rgb,
        0);
    EnbTweakerFolder_AddSeparator(amb_folder, kEnbStr_Text_20);

    amb = fog_ctrl->ambient_target;
    if (amb == NULL) {
        return;
    }

    enb_scene_env_add_rgb_group(
        amb_folder,
        kEnbStr_SceneEnv_NoFogRFmt,
        kEnbStr_G_d_2,
        kEnbStr_B_d_2,
        amb->no_fog_rgb,
        1);
    enb_scene_env_add_rgb_group(
        amb_folder,
        kEnbStr_SceneEnv_WithFogRFmt,
        kEnbStr_G_d_2,
        kEnbStr_B_d_2,
        amb->fog_rgb,
        1);
    enb_scene_env_add_rgb_group(
        amb_folder,
        kEnbStr_SceneEnv_CamNoFogRFmt,
        kEnbStr_G_d_3,
        kEnbStr_B_d_3,
        amb->cam_no_fog_rgb,
        1);
    enb_scene_env_add_rgb_group(
        amb_folder,
        kEnbStr_SceneEnv_CamWithFogRFmt,
        kEnbStr_G_d_3,
        kEnbStr_B_d_3,
        amb->cam_fog_rgb,
        1);
}

/* 0x00175230 */
void EnbSceneFogController_Step(EnbSceneFogController *fog_ctrl, f32 dt) {
    f32 prev_level = fog_ctrl->params.cur_level;
    f32 duration;
    EnbSceneAmbientState *amb;
    s32 i;

    fog_ctrl->params.elapsed_time += dt;
    if (fog_ctrl->params.elapsed_time > fog_ctrl->params.fade_duration) {
        fog_ctrl->params.elapsed_time = fog_ctrl->params.fade_duration;
    }

    duration = fog_ctrl->params.fade_duration;
    if (duration <= 0.0f) {
        fog_ctrl->params.cur_level = fog_ctrl->params.target_density;
    } else {
        f32 t = fog_ctrl->params.elapsed_time / duration;
        fog_ctrl->params.cur_level = fog_ctrl->params.start_density
            + t * (fog_ctrl->params.target_density - fog_ctrl->params.start_density);
    }

    if (fog_ctrl->params.cur_level != prev_level) {
        EnbSceneFogParams_Update(&fog_ctrl->params);
    }

    amb = fog_ctrl->ambient_target;
    if (amb == NULL) {
        return;
    }

    if (fog_ctrl->params.cur_level > ENB_FOG_TIER_STEP_F) {
        for (i = 0; i < 4; i++) {
            fog_ctrl->blended_ambient_rgb[i] = amb->fog_rgb[i];
            fog_ctrl->blended_cam_ambient_rgb[i] = amb->cam_fog_rgb[i];
        }
    } else {
        f32 t = fog_ctrl->params.cur_level / ENB_FOG_TIER_STEP_F;

        for (i = 0; i < 3; i++) {
            fog_ctrl->blended_ambient_rgb[i] = enb_lerp_u8(amb->no_fog_rgb[i], amb->fog_rgb[i], t);
            fog_ctrl->blended_cam_ambient_rgb[i] = enb_lerp_u8(amb->cam_no_fog_rgb[i], amb->cam_fog_rgb[i], t);
        }
    }
}

/* 0x00175760 */
EnbSceneFogController *EnbSceneFogController_Reset(EnbSceneFogController *fog_ctrl) {
    fog_ctrl->params.cur_level = 0.0f;
    fog_ctrl->params.start_density = 0.0f;
    fog_ctrl->params.target_density = 0.0f;
    fog_ctrl->params.elapsed_time = 0.0f;
    fog_ctrl->params.fade_duration = 0.0f;
    fog_ctrl->params.level_tier = 0;
    fog_ctrl->params.density_70 = 0.1f;
    fog_ctrl->ambient_target = NULL;
    return fog_ctrl;
}

/* 0x00175DE0 */
void EnbWorld_ApplySceneEnvById(EnbWorld *world, s32 scene_id, s32 level, s32 recurse_links) {
    EnbSceneInstance **scenes;
    s32 i;
    s32 scaled_level;
    s32 clamped_level;
    s32 doc_args[2];

    EnbDocCore_SetMapFogLevel(world->doc_cache->body, scene_id, level);

    scenes = world->scene_array.data;
    scaled_level = level * 33;
    if (scaled_level >= 99) {
        clamped_level = 100;
    } else if (scaled_level < 0) {
        clamped_level = 0;
    } else {
        clamped_level = scaled_level;
    }

    for (i = 0; i < world->scene_array.capacity; i++) {
        EnbSceneInstance *scene = scenes[i];
        s32 main_id = 0;
        s32 sub_id = 0;
        s32 parsed_id = 0;

        if (SCE__sscanf(scene->id_str, kEnbStr_m_03d_02d, &sub_id, &main_id) == 2) {
            parsed_id = main_id * 100 + (sub_id % 100);
        }
        if (parsed_id == scene_id) {
            f32 fade_time = (scene == world->reverb_ctrl.active_scene) ? 2.0f : 0.0f;

            if (level == 0) {
                s32 tier = (s32)scene->fog_params.cur_level;
                s32 level_tier = (tier >= 0x63) ? 3 : ((tier >= 0x42) ? 2 : ((tier >= 0x21) ? 1 : 0));

                if (level_tier != 0) {
                    s32 d;
                    for (d = 0; d < scene->dispatch_count; d++) {
                        EnbSceneDispatchObj *obj = scene->dispatch_items[d];
                        obj->vtable->apply_env(obj, 0x4E20, 0x004E0001U, 0, 0);
                    }
                }
            }

            scene->fog_params.elapsed_time = 0.0f;
            scene->fog_params.fade_duration = fade_time;
            scene->fog_params.start_density = scene->fog_params.cur_level;
            scene->fog_params.target_density = (f32)clamped_level;
        }
    }

    doc_args[0] = scene_id;
    doc_args[1] = level;
    EnbWorldDocCache_Dispatch(&world->sub_vtable_22f4, 50, 4, doc_args);

    if (recurse_links != 0) {
        const EnbSceneLinkArray *links = EnbEventObjectList_GetFogLinkIds(gEnbDoc_TemplateDataPtr, scene_id);
        for (i = 0; i < links->count; i++) {
            EnbWorld_ApplySceneEnvById(world, links->scene_ids[i], 0, 0);
        }
    }
}
