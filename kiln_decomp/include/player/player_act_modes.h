#ifndef PLAYER_PLAYER_ACT_MODES_H
#define PLAYER_PLAYER_ACT_MODES_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbPlayerActModeVtable {
    u32 reserved_00[8];
    void (*slot_20)(void *self, s32 tag, f32 val_a, f32 val_b);
} EnbPlayerActModeVtable;

typedef struct EnbPlayerActModeBase {
    const void *vtable;
} EnbPlayerActModeBase;

typedef struct EnbPlayerActNotifyParam {
    s32 tag;
    f32 val_a;
    f32 val_b;
} EnbPlayerActNotifyParam;

typedef struct EnbPlayerActSubsysVtable {
    u32 reserved_00[4];
    void (*on_msg)(void *self, u32 target_id, u32 msg_id, void *param, void *extra);
} EnbPlayerActSubsysVtable;

typedef struct EnbPlayerActSubsysItem {
    const EnbPlayerActSubsysVtable *vtable;
} EnbPlayerActSubsysItem;

typedef struct EnbPlayerActSubsysGroup {
    u32 reserved_00[2];
    EnbPlayerActSubsysItem **items;
    s32 count;
} EnbPlayerActSubsysGroup;

typedef struct EnbPlayerActModeOwner {
    u32 reserved_00;
    void *coord;
} EnbPlayerActModeOwner;

typedef struct EnbPlayerActEnvCfg {
    u8 reserved_00[0x1C];
    f32 walk_speed;
    f32 jog_speed;
    f32 run_speed;
} EnbPlayerActEnvCfg;

typedef struct EnbPlayerActEnvHolder {
    u8 reserved_00[0x64];
    const EnbPlayerActEnvCfg *player_cfg;
} EnbPlayerActEnvHolder;

/* 0x002130C0 */
f32 EnbPlayerActModeA_GetBaseSpeed(void *self_raw);
/* 0x002130E0 */
void EnbPlayerActModeA_NoOp12(void *self_raw);
/* 0x002130F0 */
void EnbPlayerActModeA_NoOp13(void *self_raw);
/* 0x00213100 */
void EnbPlayerActModeA_NoOp14(void *self_raw);
/* 0x00213110 */
void EnbPlayerActModeA_NoOp15(void *self_raw);
/* 0x00213120 */
void EnbPlayerActModeA_NoOp20(void *self_raw);

/* 0x00213130 */
void *EnbPlayerActModeB_Destroy(void *self_raw);
/* 0x00213180 */
s32 EnbPlayerActModeB_GetPriority(void *self_raw);
/* 0x00213190 */
void *EnbPlayerActModeB_GetTag(void *self_raw);
/* 0x002131A0 */
f32 EnbPlayerActModeB_GetBaseSpeed(void *self_raw);
/* 0x002131C0 */
void EnbPlayerActModeB_NoOp12(void *self_raw);
/* 0x002131D0 */
void EnbPlayerActModeB_NoOp13(void *self_raw);
/* 0x002131E0 */
void EnbPlayerActModeB_NoOp14(void *self_raw);
/* 0x002131F0 */
void EnbPlayerActModeB_NoOp15(void *self_raw);
/* 0x00213200 */
void EnbPlayerActModeB_NoOp18(void *self_raw);
/* 0x00213210 */
void EnbPlayerActModeB_NoOp20(void *self_raw);

/* 0x00213220 */
void *EnbPlayerActModeC_Destroy(void *self_raw);
/* 0x00213270 */
s32 EnbPlayerActModeC_GetPriority(void *self_raw);
/* 0x00213280 */
void *EnbPlayerActModeC_GetTag(void *self_raw);
/* 0x00213290 */
f32 EnbPlayerActModeC_GetBaseSpeed(void *self_raw);
/* 0x002132B0 */
void EnbPlayerActModeC_NoOp15(void *self_raw);

/* 0x002132C0 */
void *EnbPlayerActModeD_Destroy(void *self_raw);
/* 0x00213310 */
s32 EnbPlayerActModeD_GetPriority(void *self_raw);
/* 0x00213320 */
void *EnbPlayerActModeD_GetTag(void *self_raw);
/* 0x00213330 */
f32 EnbPlayerActModeD_GetBaseSpeed(void *self_raw);
/* 0x00213350 */
void EnbPlayerActModeD_NoOp14(void *self_raw);

/* 0x00213360 */
void *EnbPlayerActModeE_Destroy(void *self_raw);
/* 0x002133B0 */
s32 EnbPlayerActModeE_GetPriority(void *self_raw);
/* 0x002133C0 */
void *EnbPlayerActModeE_GetTag(void *self_raw);
/* 0x002133D0 */
f32 EnbPlayerActModeE_GetBaseSpeed(void *self_raw);
/* 0x002133F0 */
void EnbPlayerActModeE_NoOp13(void *self_raw);

/* 0x00213400 */
void *EnbPlayerActModeF_Destroy(void *self_raw);
/* 0x00213450 */
s32 EnbPlayerActModeF_GetPriority(void *self_raw);
/* 0x00213460 */
void *EnbPlayerActModeF_GetTag(void *self_raw);
/* 0x00213470 */
f32 EnbPlayerActModeF_GetBaseSpeed(void *self_raw);
/* 0x00213490 */
void EnbPlayerActModeF_NoOp12(void *self_raw);

/* 0x002134A0 */
void EnbPlayerActMode_NotifyAdapter(void *unused_raw, void *target_raw, const void *param_raw);
/* 0x002134C0 */
void *EnbPlayerActModeBase_Destroy(void *self_raw);
/* 0x00213500 */
void EnbPlayerActMode_SetIdleLocomotion(void *owner_raw);
/* 0x00213510 */
void EnbPlayerSubsysGroup_Broadcast(void *group_raw, u32 target_id, u32 msg_id, void *param_raw);

#endif /* PLAYER_PLAYER_ACT_MODES_H */
