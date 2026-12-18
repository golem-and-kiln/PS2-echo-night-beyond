#ifndef FIELD_MAP_OBJ_ANIM_GROUP_H
#define FIELD_MAP_OBJ_ANIM_GROUP_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbMapObjAnimGroupPart {
    const void *vtable;
    u8 active_flag;
    u8 part_bytes[3];
    void *track_ctrl;
    f32 cur_val;
    f32 acc_weight;
    f32 uv_u_accum;
    f32 uv_v_accum;
    f32 fade_val;
    f32 duration;
    f32 elapsed;
    f32 start_val;
    f32 end_val;
} EnbMapObjAnimGroupPart;

typedef struct EnbMapObjTrackArrayBox {
    void *slot_buffer;
    s32 capacity_count;
    u8 initialized_flag;
    u8 box_bytes[3];
} EnbMapObjTrackArrayBox;

typedef struct EnbMapObjAnimGroupObj {
    const void *vtable;
    EnbMapObjAnimGroupPart *parts;
    s32 part_count;
    u8 active_flag;
    u8 header_bytes[3];
    s32 alloc_count;
} EnbMapObjAnimGroupObj;

typedef struct EnbMapObjScalarFadeSlot {
    const void *vtable;
    u8 active_flag;
    u8 slot_bytes[3];
    s32 state_mode;
    f32 cur_weight;
    f32 cur_accum;
    f32 uv_u_time;
    f32 uv_v_time;
    f32 fade_val;
    f32 duration;
    f32 elapsed;
    f32 start_val;
    f32 end_val;
} EnbMapObjScalarFadeSlot;

/* 0x00221330 */ s32 EnbMapObjAnimGroup_IsFinished(void *group_raw, s32 part_id);
/* 0x002213D0 */ void EnbMapObjAnimGroup_PlayClip(void *group_raw, s32 part_id, f32 blend_ratio, f32 speed_scale);
/* 0x00221430 */ void EnbMapObjAnimGroup_PlayClipWithDelay(void *group_raw, s32 part_id, s32 delay_frames);
/* 0x002214E0 */ void EnbMapObjAnimGroup_SetAllVisible(void *group_raw, s32 visible_flag);
/* 0x002215C0 */ void EnbMapObjAnimGroup_SetPartVisible(void *group_raw, s32 part_id, s32 visible_flag);
/* 0x00221610 */ void EnbGhostSubObj_UpdateDt(void *sub_obj_raw, f32 dt);
/* 0x00221690 */ s32 EnbMapObjAnimGroup_BuildFromModel(void *group_raw, void *model_res_raw);
/* 0x00221860 */ s32 EnbMapObjTrackArrayBox_Alloc(void *box_raw, s32 count, const char *fmt, ...);
/* 0x00221A40 */ void *EnbMapObjAnimGroup_Destroy(void *self_raw, s16 delete_flag);
/* 0x00221B40 */ void *EnbMapObjScalarFadeSlot_Init(void *slot_raw);
/* 0x00221B70 */ void EnbMapObjScalarFadeSlot_Step(void *slot_raw, f32 dt);
/* 0x00221C50 */ void EnbMapObjAnimPart_StepUvScroll(void *part_raw, f32 dt);
/* 0x00221E40 */ void *EnbMapObjAnimPart_Destroy(void *self_raw, s16 delete_flag);
/* 0x00221EF0 */ void *EnbMapObjAnimPart_Construct(void *part_raw);

#endif /* FIELD_MAP_OBJ_ANIM_GROUP_H */
