#ifndef FIELD_WORLD_SCENE_LOOKUP_H
#define FIELD_WORLD_SCENE_LOOKUP_H

/* World scene manager slot lookup helpers and camera transform evaluator. */

#include "common.h"
#include "types/all_types.h"

typedef struct EnbWorldSceneSlotVtable {
    u32 reserved_00[3];
    s32 (*lookup_const)(void *self, s32 msg_tag, void *target_name, void *owner_id);
    s32 (*lookup_mut)(void *self, s32 msg_tag, void *target_name, void *owner_id);
} EnbWorldSceneSlotVtable;

typedef struct EnbWorldSceneSlotEntry {
    const EnbWorldSceneSlotVtable *vtable;
    s32 ref_count;
    s32 active_state;
    u8 reserved_0c[0x34];
} EnbWorldSceneSlotEntry;

typedef struct EnbWorldSceneSlotPool {
    EnbWorldSceneSlotEntry *items;
    s32 count;
} EnbWorldSceneSlotPool;

typedef struct EnbWorldCamTargetView {
    u8 reserved_00[0x10];
    s32 cam_tag;
} EnbWorldCamTargetView;

typedef struct EnbWorldCamTransformOut {
    s32 cam_tag;
    u32 pad_04[3];
    EnbMat44 mat;
} EnbWorldCamTransformOut;

void *EnbWorldSceneMgr_LookupByName(void *out_ref, void *mgr, s32 msg_tag, void *target_name, void *owner_id);
void *EnbWorldSceneMgr_LookupConstByName(void *out_ref, void *mgr, s32 msg_tag, void *target_name, void *owner_id);
void *EnbWorld_EvalCamTransform(void *out_xf, void *cam_obj);

#endif /* FIELD_WORLD_SCENE_LOOKUP_H */
