#ifndef CAMERA_PAST_VISION_CAM_H
#define CAMERA_PAST_VISION_CAM_H

#include "common.h"
#include "types/all_types.h"


typedef struct EnbPastVisionTaskVmVtable {
    u32 reserved_00[4];
    s32 (*post_event)(void *vm, s32 msg_type, u32 cmd_id, s32 param_a, s32 param_b);
} EnbPastVisionTaskVmVtable;

typedef struct EnbPastVisionTaskVm {
    const EnbPastVisionTaskVmVtable *vtable;
} EnbPastVisionTaskVm;

typedef struct EnbPastVisionTargetVtable {
    u32 reserved_00[2];
    void *(*destroy)(void *self, s16 delete_flag);
    u32 reserved_0c[7];
    void (*slot_28)(void *self);
    void (*slot_2c)(void *self);
    u32 reserved_30;
    void (*slot_34)(void *self);
    u32 reserved_38[2];
    void (*render)(void *self, void *viewport);
} EnbPastVisionTargetVtable;

typedef struct EnbPastVisionTargetObj {
    const EnbPastVisionTargetVtable *vtable;
} EnbPastVisionTargetObj;

typedef struct EnbPastVisionCamObj {
    const void *vtable;
    const void *sub_vtable_04;
    u8 reserved_08[0x08];
    void *owner_10;
    EnbPastVisionTargetObj *target_14;
} EnbPastVisionCamObj;

typedef struct EnbPastVisionDebugCtrlLayout {
    const void *vtable;
    u8 reserved_04[0x10];
    s32 ready_state_14;
    s32 selected_slot_18;
    u8 reserved_1c[0x480];
    u8 doc_slots_49c[0x1E0];
    u8 reserved_67c[0x24];
    EnbDebugPanel subpanel_6a0;
} EnbPastVisionDebugCtrlLayout;

typedef struct EnbPastVisionSceneLayout {
    const void *vtable;
    const void *sub_vtable_04;
    u8 reserved_08[0x0C];
    u8 vm_active_14;
    u8 pad_15[3];
    u8 file_bind_18[0x14];
    u8 fs_handle_2c[0x20];
    u8 res_list_4c[0x70];
    u8 region_list_bc[0x23C];
    u8 region_stream_2f8[0x118];
    u8 region_table_410[0x18C];
    const void *slot_vtable_59c;
} EnbPastVisionSceneLayout;

typedef union EnbPastVisionRoCast {
    const void *ro;
    f32 *rw;
} EnbPastVisionRoCast;

void EnbPastVisionDebug_BuildSaveSlotMenu(void *panel_raw, void *doc_raw);
void *EnbPastVisionDebug_AddCommandLabel(
    void *panel_raw,
    void *target_obj,
    const void *ptmf_raw,
    u32 param,
    const char *fmt,
    ...);
s32 EnbPastVisionDebug_SelectSlotAndClose(void *ctrl_raw, s32 slot_idx);
s32 EnbPastVisionDebug_ConfirmSelection(void *ctrl_raw);
void EnbPastVisionDebug_RefreshSlotList(void *ctrl_raw);
void EnbPastVisionDebug_SetReadyState(void *ctrl_raw);

void *EnbPastVisionSaveSlots_ResetAll(void *slots_raw);
s32 EnbPastVisionTask_PostSlot05(void *unused_raw);
s32 EnbPastVisionTask_PostSlot04(void *unused_raw);
s32 EnbPastVisionTask_PostSlot03(void *unused_raw);
s32 EnbPastVisionTask_PostSlot02(void *unused_raw);
s32 EnbPastVisionTask_PostSlot01(void *unused_raw);
s32 EnbPastVisionTask_PostSlot00(void *unused_raw);
s32 EnbPastVisionTask_PostSlot08(void *unused_raw);
s32 EnbPastVisionTask_PostSlot07(void *unused_raw);
s32 EnbPastVisionTask_PostSlot06(void *unused_raw);

void *EnbPastVisionCommandLabel_Destroy(void *item_raw, s16 delete_flag);
s32 EnbPastVisionCommandLabel_Execute(void *item_raw);
void *EnbPastVisionSaveSlots_GetEntryAt(void *base_raw, s32 slot_idx);
s32 EnbPastVisionDebug_CancelCmd(void *ctrl_raw);

void EnbPastVisionCam_Render(void *cam_raw, void *viewport_raw);
void EnbPastVisionCam_OnSlot2c(void *cam_raw);
void EnbPastVisionCam_OnSlot34(void *cam_raw);
void EnbPastVisionCam_OnSlot28(void *cam_raw);
void EnbPastVisionCam_ClearTarget(void *obj);
void *EnbPastVisionCam_Construct(void *obj);
const void *EnbPastVisionCam_GetTypeName(void *obj);
void EnbPastVisionCam_RenderThunk(void *sub_raw, void *viewport_raw);
void *EnbPastVisionCam_DestroyThunk(void *sub_raw, s16 delete_flag);

void EnbPastVisionScene_EnqueueOrder(void *obj_raw);
void *EnbPastVisionScene_Destroy(void *obj_raw, s16 delete_flag);
void EnbPastVisionDebug_BuildTweakerPanel(void *unused_raw, void *panel_raw);

#endif /* CAMERA_PAST_VISION_CAM_H */
