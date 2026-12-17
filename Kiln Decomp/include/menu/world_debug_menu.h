#ifndef MENU_WORLD_DEBUG_MENU_H
#define MENU_WORLD_DEBUG_MENU_H

#include "types/all_types.h"

void EnbGhostScene_BuildDebugMenu(void *scene_raw, void *root_folder_raw);
void *EnbGhostScene_GetDebugSubFolder(void *scene_raw);
void EnbGhostScene_ResetDebugState(void *scene_raw);

#endif /* MENU_WORLD_DEBUG_MENU_H */
