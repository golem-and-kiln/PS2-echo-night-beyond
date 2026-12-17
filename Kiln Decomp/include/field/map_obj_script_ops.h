#ifndef FIELD_MAP_OBJ_SCRIPT_OPS_H
#define FIELD_MAP_OBJ_SCRIPT_OPS_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbMapObjCtrlData {
    u8 pad_00[0x40];          /* +0x00 */
    EnbVec3f pos_40;          /* +0x40 */
    f32 rot_x;                /* +0x50 */
    f32 rot_y;                /* +0x54 */
    f32 rot_z;                /* +0x58 */
    u8 pad_5c[0x24];          /* +0x5C */
    f32 scale_val;            /* +0x80 */
    f32 height_val;           /* +0x84 */
} EnbMapObjCtrlData;

typedef struct EnbMapObjActorVtable {
    u32 reserved_00[0x10];                               /* +0x00..+0x3F */
    s32 (*get_effect_id)(void *actor_raw);               /* +0x40 */
    u32 reserved_44[2];                                  /* +0x44..+0x4B */
    s32 (*get_obj_id)(void *actor_raw);                  /* +0x4C */
} EnbMapObjActorVtable;

typedef struct EnbMapObjActorCore {
    const EnbMapObjActorVtable *vtable; /* +0x00 */
    u8 pad_04[0x10];                    /* +0x04 */
    u8 sfx_slot_14[4];                  /* +0x14 */
    EnbMapObjCtrlData *ctrl_18;         /* +0x18 */
    u8 pad_1c[0x54];                    /* +0x1C */
    void *anim_group_70;                /* +0x70 */
    u8 pad_74[0x5C];                    /* +0x74 */
    EnbMat44 mat_d0;                    /* +0xD0 */
} EnbMapObjActorCore;

typedef struct EnbMapObjOwnerRef {
    u32 pad_00;                         /* +0x00 */
    EnbMapObjActorCore *actor;          /* +0x04 */
} EnbMapObjOwnerRef;

typedef struct EnbMapObjScriptVtable {
    u32 reserved_00[0x10];                                               /* +0x00..+0x3F */
    void (*play_part_anim)(void *script_raw, s32 part_id, f32 blend, f32 speed); /* +0x40 */
} EnbMapObjScriptVtable;

typedef struct EnbMapObjScriptCtx {
    const EnbMapObjScriptVtable *vtable; /* +0x00 */
    u32 pad_04;                          /* +0x04 */
    EnbMapObjOwnerRef *owner;            /* +0x08 */
} EnbMapObjScriptCtx;

typedef struct EnbMapObjScriptStream {
    u8 pad_00[0x08];                    /* +0x00 */
    u8 *cursor;                         /* +0x08 */
    u8 pad_0c[0x2C];                    /* +0x0C */
    s32 step_stage;                     /* +0x38 */
    f32 progress;                       /* +0x3C */
} EnbMapObjScriptStream;

typedef struct EnbMapObjTaskVmVtable {
    u32 reserved_00[4];                                                  /* +0x00..+0x0F */
    s32 (*query_actor_done)(void *vm_raw, s32 a1, s32 flags, void *actor_raw, s32 a4); /* +0x10 */
} EnbMapObjTaskVmVtable;

typedef struct EnbMapObjTaskVmHost {
    const EnbMapObjTaskVmVtable *vtable; /* +0x00 */
} EnbMapObjTaskVmHost;

typedef struct EnbMapObjEffectPkt {
    s32 effect_id;
    f32 range_val;
    f32 height_val;
} EnbMapObjEffectPkt;

void *EnbMapObjAudioAdapter_Destroy(void *self_raw, s16 delete_flag);
s32 EnbMapObjScript_ReleaseSfxCmd(void *script_raw);
s32 EnbMapObjScript_TriggerWorldEffect(void *script_raw);
s32 EnbMapObjScript_SetPartVisible(void *script_raw, void *stream_raw);
s32 EnbMapObjScript_SaveFlagCmd(void *script_raw, void *stream_raw);
s32 EnbMapObjScript_TriggerAnimCmd(void *script_raw, void *stream_raw);
s32 EnbMapObjScript_NotifyVmInit(void *script_raw);
s32 EnbMapObjScript_ApplyCtrlPoseCmd(void *script_raw, void *stream_raw);
s32 EnbMapObjScript_StepFocusLerp(void *script_raw, void *stream_raw);
s32 EnbMapObjScript_StepDockLerp(void *script_raw, void *stream_raw, f32 step_t);
s32 EnbMapObjScript_CheckCmdDone(void *script_raw, void *stream_raw);
s32 EnbMapObjScript_AddActorOffset(void *script_raw, void *stream_raw);

#endif /* FIELD_MAP_OBJ_SCRIPT_OPS_H */
