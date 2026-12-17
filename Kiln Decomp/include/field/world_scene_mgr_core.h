#ifndef FIELD_WORLD_SCENE_MGR_CORE_H
#define FIELD_WORLD_SCENE_MGR_CORE_H

#include "common.h"
#include "types/all_types.h"
#include "audio/ghost_vmd_ctrl.h"

typedef struct EnbWorldSceneCodeVtable {
    u32 reserved_00[5];
    s32 (*find_by_code)(void *self, s32 code, s32 mode);
} EnbWorldSceneCodeVtable;

typedef struct EnbWorldSceneCodeSlot {
    const EnbWorldSceneCodeVtable *vtable;
    s32 ref_count;
    s32 active_state;
    u8 reserved_0c[0x34];
} EnbWorldSceneCodeSlot;

typedef struct EnbWorldSceneCodePool {
    EnbWorldSceneCodeSlot *items;
    s32 count;
} EnbWorldSceneCodePool;

typedef struct EnbWorldSceneMgrView {
    EnbGhostVmdSlotView *slots;
    s32 count;
    u8 owned_slots;
    u8 reserved_09[7];
    void *active_scene_10;
    u8 reserved_14[0x0C];
    EnbMat44 listener_mat_20;
} EnbWorldSceneMgrView;

typedef struct EnbWorldVoicePoseView {
    u8 reserved_00[0x10];
    s32 cam_tag_10;
    u8 reserved_14[0x152C];
    EnbMat44 spawn_mat_1540;
} EnbWorldVoicePoseView;

typedef struct EnbWorldMgrSpawnPoseOut {
    s32 cam_tag;
    u32 reserved_04[3];
    EnbMat44 mat;
} EnbWorldMgrSpawnPoseOut;

void EnbWorldSceneMgr_ConstructTail(void *mgr_obj);
void EnbWorldSceneMgr_Unregister(void *mgr, void *scene);
s32 EnbWorld_FindSceneIdByCode(void *out_id, void *world_sub, s32 code, s32 mode);
void EnbWorldSceneMgr_Update(void *mgr_obj);
void EnbWorldSceneMgr_Cleanup(void *mgr);
void EnbWorldSceneMgr_Init(void *mgr_obj, s32 capacity);
s32 EnbWorldSceneMgr_GetSpawnPose(void *pose_out, void *voice_sub);

#endif /* FIELD_WORLD_SCENE_MGR_CORE_H */
