#ifndef ENB_FIELD_EVENT_SCENE_MGR_H
#define ENB_FIELD_EVENT_SCENE_MGR_H

#include "common.h"
#include "types/all_types.h"

typedef void *(*EnbSubSceneCtor1Fn)(void *scene_raw);
typedef s32 (*EnbSubSceneOpen2Fn)(void *scene_raw, void *owner_raw);
typedef void *(*EnbEventSceneFactoryFn)(void *entity, s32 param);

typedef struct EnbEventSceneObjectVtable {
    const void *reserved_slots[2];
    void *(*destroy)(void *self, s16 delete_flag);
    const void *mid_slots[16];
    u32 (*get_type_id)(void *self);
} EnbEventSceneObjectVtable;

typedef struct EnbEventSceneObject {
    const EnbEventSceneObjectVtable *vtable;
} EnbEventSceneObject;

typedef struct EnbEventSubSceneBindSlot {
    u32 bind_header;
    u8 stay_entry[0x14];
    u8 fs_handle[0x0C];
} EnbEventSubSceneBindSlot;

typedef struct EnbEventSubSceneRegionBundle {
    const void *vtable;
    u8 reserved_04[0x6C];
    u8 entry_list[0x23C];
    u8 stream[0x118];
    u8 table_7c[0x100];
} EnbEventSubSceneRegionBundle;

typedef struct EnbEventSubScene {
    const void *vtable;
    const void *sub_vtable;
    u8 reserved_08[0x0C];
    EnbEventSubSceneBindSlot bind_slot;
    EnbEventSubSceneRegionBundle region_bundle;
    u8 reserved_4fc[0x8C];
    const void *region_node_vtable;
    u8 reserved_58c[0x6C];
    const void *shader_node_vtable;
} EnbEventSubScene;

typedef struct EnbEventSceneCmdPair {
    s32 cmd_id;
    u32 cmd_arg_addr;
} EnbEventSceneCmdPair;

typedef struct EnbEventSceneMgr {
    EnbSceneMgrAInit base;
    void *active_scene;
    void *stay_sub;
    s32 event_type_id;
} EnbEventSceneMgr;

/* 0x0024E7F0..0x0024F730: Subscene factories and destructors */
void *EnbEventSceneMgr_CreateShaderBScene(void *owner_raw, void *param_raw);
void *EnbEventSceneMgr_CreateShaderAScene(void *owner_raw, void *param_raw);
void *EnbEventSceneMgr_CreateShaderCScene(void *owner_raw, void *param_raw);
void *EnbGhostShaderBase_Destroy(void *scene_raw, s16 delete_flag);
void *EnbEventSceneMgr_CreateFilterContainerScene(void *owner_raw, void *param_raw);
void *EnbGhostFilterContainer_Destroy(void *scene_raw, s16 delete_flag);
void *EnbEventSceneMgr_CreateClipScene(void *owner_raw, void *param_raw);
void *EnbEventSceneMgr_CreateRegionScene(void *owner_raw, void *param_raw);
void *EnbGhostRegionScene_Destroy(void *scene_raw, s16 delete_flag);
void *EnbEventSceneMgr_CreateGhostFilterAltScene(void *owner_raw, void *param_raw);
void *EnbEventSceneMgr_CreateGhostFilterScene(void *owner_raw, void *param_raw);
void *EnbEventSceneMgr_CreateSolarPanelScene(void *owner_raw, void *param_raw);
void *EnbEventSceneMgr_CreateGhostFilterSubScene(void *owner_raw, void *param_raw);

/* 0x0024F740..0x0024FB20: Event scene manager */
s32 EnbEventSceneMgr_CancelCmd(void *event_mgr_raw);
s32 EnbEventSceneMgr_DispatchMenuCmd(void *event_mgr_raw, const void *cmd_pair_raw);
void EnbEventSceneMgr_Close(void *event_mgr_raw);
void EnbEventSceneMgr_DrawHud(void *event_mgr_raw, void *viewport_raw);
void EnbEventSceneMgr_EnqueueDraw(void *event_mgr_raw);
void EnbEventSceneMgr_Step(void *event_mgr_raw, void *input_raw, f32 dt);
void EnbEventSceneMgr_Open(void *event_mgr_raw);
s32 EnbEventSceneMgr_BeginEvent(void *event_mgr_raw, void *event_obj);
void *EnbEventSceneMgr_Construct(void *event_mgr_raw, void *stay_sub_raw);
const void *EnbEventSceneMgr_GetName(void);
void EnbEventSceneMgr_DrawHudThunk(void *sub_raw, void *viewport_raw);
void *EnbEventSceneMgr_DestroyThunk(void *sub_raw, s16 delete_flag);

#endif
