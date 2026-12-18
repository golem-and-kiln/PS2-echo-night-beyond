#ifndef ENB_FIELD_GHOST_SCENE_MAP_OPS_H
#define ENB_FIELD_GHOST_SCENE_MAP_OPS_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbGhostSceneObjMeta {
    s32 flags_00;
    u8 pad_04[0x34];
    s32 tex_id;
    s32 tex_id_alt;
    u8 pad_40[0x1C];
    u16 group_id;
    u8 pad_5E[2];
} EnbGhostSceneObjMeta;

typedef struct EnbGhostMapEnvLayerHolder {
    u8 pad_00[0x4B44];
    u8 tex_layer_anchor;
} EnbGhostMapEnvLayerHolder;

typedef struct EnbGhostWorldDocHolder {
    u32 pad_00;
    u32 core_anchor;
} EnbGhostWorldDocHolder;

typedef struct EnbGhostWorldDocAccessor {
    u8 pad_00[0x22F0];
    EnbGhostWorldDocHolder *doc_holder;
} EnbGhostWorldDocAccessor;

typedef struct EnbGhostSceneChildVtable {
    u32 pad_00[4];
    s32 (*slot_10)(void *self_raw);
    u32 pad_14[22];
    void (*slot_6C)(void *self_raw);
} EnbGhostSceneChildVtable;

typedef struct EnbGhostSceneChildObj {
    const EnbGhostSceneChildVtable *vtable;
} EnbGhostSceneChildObj;

typedef struct EnbGhostSceneTargetVtable {
    u32 pad_00[3];
    void (*slot_0C)(void *target_raw, void *obj_raw);
    void (*slot_10)(void *target_raw, void *obj_raw);
} EnbGhostSceneTargetVtable;

typedef struct EnbGhostSceneTargetObj {
    const EnbGhostSceneTargetVtable *vtable;
} EnbGhostSceneTargetObj;

typedef struct EnbGhostSceneOwnedVtable {
    u32 pad_00[4];
    void *(*destroy)(void *self_raw, s16 delete_flag);
} EnbGhostSceneOwnedVtable;

typedef struct EnbGhostSceneOwnedObj {
    const EnbGhostSceneOwnedVtable *vtable;
} EnbGhostSceneOwnedObj;

typedef struct EnbGhostSceneMapObj {
    const void *vtable;
    u8 pad_04[0x0C];
    EnbGhostMapEnvLayerHolder *layer_10;
    u8 pad_14[4];
    EnbGhostSceneObjMeta *meta_18;
    EnbGhostSceneChildObj *child_1C;
    u8 pad_20[0x34];
    EnbMi3Player mi3_player_54;
    u8 pad_6C[4];
    void *sub_obj_70;
    EnbGhostSoundSlot sound_slot_74;
    u8 pad_88[8];
    EnbMat44 local_mtx_90;
    EnbMat44 world_mtx_D0;
    const EnbMat44 *parent_mtx_110;
} EnbGhostSceneMapObj;

typedef struct EnbGhostSceneObjSub {
    const void *vtable;
    u8 pad_04[4];
    u8 filter_08[0xD0];
    EnbOwnedMemBuf membuf_D8;
    EnbGhostSceneOwnedObj *owned_E8;
} EnbGhostSceneObjSub;

typedef struct EnbGhostSoundRefProbe {
    void *table_ptr;
    void *model_obj;
} EnbGhostSoundRefProbe;

void *EnbGhostSceneMap_FindObjTexture(void *obj_raw, u8 slot_mode);
s32 EnbGhostSceneMap_DispatchPrimary(void *obj_raw, s32 op_a, s32 op_b, s32 op_c, s32 op_d);
void EnbGhostSceneMap_ApplyMetaOrFallback(void *obj_raw, void *target_raw);
void EnbGhostSceneMap_UpdateObj(void *obj_raw, f32 dt);
void *EnbGhostSceneObjSub_Destroy(void *self_raw, s16 delete_flag);
const void *EnbGhostSceneObjSub_GetTypeInfo(void *self_raw);
void EnbGhostSceneObjRoot_SubThunkA(void *sub_raw, void *render_ctx);
void *EnbGhostSceneObjRoot_SubDestroyThunk(void *sub_raw, s16 delete_flag);

#endif
