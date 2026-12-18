/* Base scene object and scene link cursor constructors. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#include "actor/scene_object_base.h"

void *EnbBaseSceneObject_Init(void *scene_object_raw) {
    EnbBaseSceneObject *scene_object = scene_object_raw;
    scene_object->vtable_address = kEnbBaseSceneObject_Vtable;
    return scene_object;
}

void *EnbSceneLinkCursor_Init(void *link_cursor_raw) {
    EnbSceneLinkCursor *link_cursor = link_cursor_raw;
    link_cursor->vtable_address = kEnbSceneLinkCursor_Vtable;
    link_cursor->head_offset = 0;
    link_cursor->item_count = 0;
    link_cursor->is_dirty = 0;
    return link_cursor;
}
