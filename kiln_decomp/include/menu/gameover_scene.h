#ifndef MENU_GAMEOVER_SCENE_H
#define MENU_GAMEOVER_SCENE_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbGameOverPadState {
    u8 reserved_00[0x08];
    u32 cur_buttons_08;
    u8 reserved_0c[0x2C];
    u32 pressed_buttons_38;
    u32 reserved_3c;
} EnbGameOverPadState;

typedef struct EnbGameOverFileHandle {
    u32 bind_base_data;
    const void *vtable_04;
    u32 buf_data;
    u32 buf_size;
    u8 buf_owned;
    u8 pad_11[3];
} EnbGameOverFileHandle;

typedef struct EnbGameOverLoadSlot {
    u8 active_00;
    u8 pad_01[3];
    EnbGameOverFileHandle file_handle_04;
    EnbTaggedTaskDescriptor task_desc_18;
} EnbGameOverLoadSlot;

typedef struct EnbGameOverSceneObj {
    const void *vtable;
    const void *sub_vtable_04;
    u8 render_chain_08[0x08];
    EnbGameOverLoadSlot load_slot_10;
    const void *res_vtable_34;
    u8 res_body_38[0x6C];
    u8 channel_desc_a4[0x23C];
    u8 byte_stream_2e0[0x118];
    u8 viewport_sub_3f8[0x14C];
    EnbGameOverPadState pad_state_544;
    f32 timer_584;
} EnbGameOverSceneObj;

void EnbGameOverScene_EnqueueRender(void *scene_raw);
void EnbSceneLoadSlot_Cleanup(void *slot_raw);
void EnbGameOverScene_DrawQuad(void *scene_raw, void *viewport_raw);
void EnbGameOverScene_StepUpdate(void *scene_raw, f32 dt, void *pad_input_raw);
void EnbGameOverScene_UnloadSlots(void *scene_raw);
void EnbGameOverScene_LoadAndStart(void *scene_raw);
void *EnbGameOverScene_Construct(void *scene_raw);
void EnbGameOverScene_SubDrawQuadThunk(void *sub_raw, void *viewport_raw);
void *EnbGameOverScene_SubDestroyThunk(void *sub_raw, s16 delete_flag);

#endif
