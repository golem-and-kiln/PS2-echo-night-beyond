#ifndef FIELD_SCENE_ENV_DEBUG_H
#define FIELD_SCENE_ENV_DEBUG_H

#include "types/all_types.h"

void EnbSceneFogDebug_AddMenu(EnbSceneFogController *fog_ctrl, EnbTweakerFolder *parent_folder);
void EnbSceneFogController_BuildRenderColor(
    EnbSceneFogRenderColor *out_color,
    EnbSceneFogParams *params,
    EnbSceneAmbientState *ambient_state);
void EnbSceneFogParams_Update(EnbSceneFogParams *params);
void EnbSceneEnvDebug_BuildMenu(EnbSceneFogController *fog_ctrl, EnbTweakerFolder *root_folder);
void EnbSceneFogController_Step(EnbSceneFogController *fog_ctrl, f32 dt);
EnbSceneFogController *EnbSceneFogController_Reset(EnbSceneFogController *fog_ctrl);
void EnbWorld_ApplySceneEnvById(EnbWorld *world, s32 scene_id, s32 level, s32 recurse_links);

#endif /* FIELD_SCENE_ENV_DEBUG_H */
