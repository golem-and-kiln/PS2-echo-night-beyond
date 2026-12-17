#ifndef ENB_FIELD_WORLD_VOICE_INIT_H
#define ENB_FIELD_WORLD_VOICE_INIT_H

#include "common.h"
#include "types/all_types.h"
#include "field/world_voice_ctrl.h"

typedef struct EnbWorldVoiceSoundSlotB {
    const void *vtable;                                      /* +0x00 (+0x200) */
    const void *sub_vtable;                                  /* +0x04 (+0x204) */
    void *data_ptr;                                          /* +0x08 (+0x208) */
    void *slot_obj;                                          /* +0x0C (+0x20C) */
    s32 slot_cap;                                            /* +0x10 (+0x210) */
    u8 tail_14[0x1C];                                        /* +0x14 (+0x214) */
} EnbWorldVoiceSoundSlotB;

typedef struct EnbWorldVoiceGraphA {
    const void *vtable;                                      /* +0x00 */
    u8 head_04[0x2C];                                        /* +0x04 */
    EnbSpanFrustumState frustum_state;                       /* +0x30 */
    EnbWorldVoiceSoundSlotB sound_slot;                      /* +0x200 */
} EnbWorldVoiceGraphA;

typedef struct EnbWorldVoiceZoneBlock {
    const void *vtable;                                      /* +0x00 */
    u8 reserved_04[0x6C];                                    /* +0x04 */
    u8 entry_list_70[0x23C];                                 /* +0x70 */
    u8 stream_2ac[0x118];                                    /* +0x2AC */
    u8 table_3c4[0x18C];                                     /* +0x3C4 */
} EnbWorldVoiceZoneBlock;

typedef struct EnbWorldVoiceGraphB {
    const void *vtable;                                      /* +0x00 */
    EnbWorldVoiceZoneBlock zone_a;                           /* +0x04 */
    u8 middle_554[0x3C];                                     /* +0x554 */
    EnbWorldVoiceUnitHost sub_slot_590;                      /* +0x590 */
    u8 slot_body[0x440];                                     /* +0x594 */
    EnbWorldVoiceUnitHost res_hdr_9d4;                       /* +0x9D4 */
    u8 res_body[0x14];                                       /* +0x9D8 */
    EnbWorldVoiceUnitHost region_node_9ec;                   /* +0x9EC */
} EnbWorldVoiceGraphB;

typedef struct EnbWorldVoiceGraphC {
    const void *vtable;                                      /* +0x00 */
    EnbWorldVoiceZoneBlock zone_a;                           /* +0x04 */
    EnbWorldVoiceZoneBlock zone_b;                           /* +0x554 */
    u8 middle_aa4[0x28];                                     /* +0xAA4 */
    EnbWorldVoiceUnitHost region_node_acc;                   /* +0xACC */
    u8 body_ad0[0x54];                                       /* +0xAD0 */
    EnbWorldVoiceUnitHost region_node_b24;                   /* +0xB24 */
    u8 body_b28[0x54];                                       /* +0xB28 */
    EnbWorldVoiceUnitHost region_node_b7c;                   /* +0xB7C */
} EnbWorldVoiceGraphC;

typedef struct EnbWorldVoiceSubObj {
    const void *vtable;                                      /* +0x00 */
} EnbWorldVoiceSubObj;

typedef struct EnbWorldVoiceEffectSub {
    const void *vtable;                                      /* +0x00 */
    u8 reserved_04[0x28];                                    /* +0x04 */
    f32 weight_val;                                          /* +0x2C */
} EnbWorldVoiceEffectSub;

typedef struct EnbWorldVoiceRayQueryResult {
    u8 reserved_00[0x40];                                    /* +0x00 */
    EnbVec3f hit_pos;                                        /* +0x40 */
    u8 reserved_4c[0x08];                                    /* +0x4C */
    void *hit_obj;                                           /* +0x54 */
    u8 tail_58[0x08];                                        /* +0x58 */
} EnbWorldVoiceRayQueryResult;

typedef struct EnbWorldVoiceSoundCallbackCtx {
    const void *vtable;                                      /* +0x00 */
    void *relay_obj;                                         /* +0x04 */
} EnbWorldVoiceSoundCallbackCtx;

/* 0x0020C200 */
void EnbWorldVoiceSub_StepFrame(void *sub_raw, f32 dt);
/* 0x0020CAF0 */
s32 EnbWorldVoiceTrack_GetZero(void *track_raw);
/* 0x0020CB00 */
void EnbWorldVoiceSub_ApplyPosObj(void *sub_raw, void *arg_obj);
/* 0x0020CB30 */
void EnbAudioReverbSub_Cleanup(void *sub);
/* 0x0020CCE0 */
void *EnbWorldVoiceGraphA_Destroy(void *self_raw, s16 delete_flag);
/* 0x0020CDB0 */
void *EnbWorldVoiceGraphB_Destroy(void *self_raw, s16 delete_flag);
/* 0x0020CED0 */
void *EnbWorldVoiceGraphC_Destroy(void *self_raw, s16 delete_flag);
/* 0x0020D030 */
s32 EnbWorldVoiceSub_Init(void *voice_sub);
/* 0x0020D3E0 */
void *EnbWorldVoiceSub_Construct(void *voice_sub, void *spawn_state);
/* 0x0020D670 */
void *EnbWorldVoiceSubObj_Destroy(void *self_raw, s16 delete_flag);
/* 0x0020D6D0 */
void *EnbWorldVoiceFlag_SetMinusOne(void *obj_raw);
/* 0x0020D6E0 */
void *EnbWorldVoiceSlot_Identity(void *obj_raw);
/* 0x0020D6F0 */
void *EnbWorldVoiceEffectSub_Construct(void *obj_raw);
/* 0x0020D730 */
void *EnbWorldVoiceVec3_Zero(void *obj_raw);
/* 0x0020D750 */
void *EnbWorldVoiceNodeBase_Init(void *obj_raw);
/* 0x0020D770 */
const char *EnbWorldVoiceGraph_GetTypeName(void);
/* 0x0020D780 */
void EnbWorldVoiceSub970_ResetPtrs(void *obj_raw);

#endif /* ENB_FIELD_WORLD_VOICE_INIT_H */
