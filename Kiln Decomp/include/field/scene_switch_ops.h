#ifndef FIELD_SCENE_SWITCH_OPS_H
#define FIELD_SCENE_SWITCH_OPS_H

#include "types/all_types.h"
#include "field/scene_mgr_stack.h"
#include "game_protos.h"
#include "globals.h"

#ifndef ENB_SWG_C3_FIELD_SWITCH_TYPES_DEFINED
#define ENB_SWG_C3_FIELD_SWITCH_TYPES_DEFINED

/* Ghost camera sub-command owner vtable (slot +0x10 accepts pointer payload in a3). */
typedef struct EnbGhostCamSubOwnerVtable {
    u32 reserved_00[4];
    s32 (*handle_msg)(void *self, s32 a1, s32 a2, void *a3, s32 a4);
} EnbGhostCamSubOwnerVtable;

typedef struct EnbGhostCamSubOwner {
    const EnbGhostCamSubOwnerVtable *vtable;
    u32 reserved_04[2];
    struct EnbGhostCamSubOwner *parent_0c;
} EnbGhostCamSubOwner;

typedef struct EnbGhostCamSubNode {
    const void *vtable;
    u32 reserved_04;
    u32 sub_id_08;
    EnbGhostCamSubOwner *owner_0c;
} EnbGhostCamSubNode;

/* Compact array view of 0x14-byte EnbGhostCamPresetEntry items (used by RemovePresetAt). */
typedef struct EnbGhostCamPresetArrayView {
    u32 reserved_00;
    EnbGhostCamPresetEntry *items_04;
    s32 count_08;
} EnbGhostCamPresetArrayView;

#endif /* ENB_SWG_C3_FIELD_SWITCH_TYPES_DEFINED */

void EnbSceneSwitch_StepFadeAndDraw(void *sw_raw, void *sprite_cfg_raw, f32 dt);
const char *EnbSceneMgrMain_GetTypeName(void);
void EnbSceneNode_ClearOwner(void *unused_raw, void *node_raw);
void EnbSceneNode_SetOwner(void *owner_raw, void *node_raw);
const char *EnbSceneMgrA_GetExtTypeName(void);
s32 EnbGhostCamSub_SendCmd(void *sub, s32 cmd);
s32 EnbGhostCamSub_QueryState(void *sub, s32 cmd, void *out);
void EnbSceneDrawSlot_EnqueueActive(void *slot_raw);
const char *EnbSceneDrawSlot_GetTypeName(void);
const char *EnbSceneGroup_GetFallbackTag(void);
void EnbSceneDrawSlot_ClearState(void *slot_raw);
void EnbSceneMgrA_ExtNoOp02(void);
void EnbSceneMgrA_ExtNoOp03(void);
void EnbSceneMgrA_ExtNoOp04(void);
EnbGhostCamPresetEntry *EnbGhostCamView_RemovePresetAt(void *arr_raw, s32 index);
s32 EnbSceneMgrA_ShutdownThunk(void *sub_raw, s32 mode);
void EnbSceneMgrA_ExtSlot01Thunk(void *sub_raw);
void *EnbSceneMgrA_ExtDestroyThunk(void *sub_raw, s16 delete_flag);
void *EnbSceneStateBase_DestroyThunk(void *sub_raw, s16 delete_flag);
s32 EnbGhostScene_DispatchRenderThunk(void *sub_raw, void *render_ctx);
void *EnbSceneMgrA_DestroyThunk(void *sub_raw, s16 delete_flag);

#endif /* FIELD_SCENE_SWITCH_OPS_H */
