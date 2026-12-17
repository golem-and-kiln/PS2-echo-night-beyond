#include "player/player_act_modes.h"
#include "player/player_coord.h"
#include "globals.h"

static void *enb_player_act_mode_destroy_chain(void *self_raw, const void *leaf_vtable) {
    EnbPlayerActModeBase *self = (EnbPlayerActModeBase *)self_raw;
    if (self == NULL) {
        return NULL;
    }
    if (leaf_vtable != NULL) {
        self->vtable = leaf_vtable;
    }
    self->vtable = gEnbData_Table_461;
    self->vtable = kEnbBaseSceneObject_Vtable;
    self->vtable = kEnbBaseSceneObject_AltVtable;
    return self;
}

static const EnbPlayerActEnvCfg *enb_player_act_get_env_cfg(void) {
    const EnbPlayerActEnvHolder *holder =
        (const EnbPlayerActEnvHolder *)gEnbScene_DefaultEnvRootPtr->env_view;
    return holder->player_cfg;
}

/* 0x002130C0 */
f32 EnbPlayerActModeA_GetBaseSpeed(void *self_raw) {
    (void)self_raw;
    return enb_player_act_get_env_cfg()->walk_speed;
}

/* 0x002130E0 */
void EnbPlayerActModeA_NoOp12(void *self_raw) {
    (void)self_raw;
}

/* 0x002130F0 */
void EnbPlayerActModeA_NoOp13(void *self_raw) {
    (void)self_raw;
}

/* 0x00213100 */
void EnbPlayerActModeA_NoOp14(void *self_raw) {
    (void)self_raw;
}

/* 0x00213110 */
void EnbPlayerActModeA_NoOp15(void *self_raw) {
    (void)self_raw;
}

/* 0x00213120 */
void EnbPlayerActModeA_NoOp20(void *self_raw) {
    (void)self_raw;
}

/* 0x00213130 */
void *EnbPlayerActModeB_Destroy(void *self_raw) {
    return enb_player_act_mode_destroy_chain(self_raw, gEnbData_Table_456);
}

/* 0x00213180 */
s32 EnbPlayerActModeB_GetPriority(void *self_raw) {
    (void)self_raw;
    return 4;
}

/* 0x00213190 */
void *EnbPlayerActModeB_GetTag(void *self_raw) {
    (void)self_raw;
    return (void *)(uptr)kEnbRoData_Table_2405;
}

/* 0x002131A0 */
f32 EnbPlayerActModeB_GetBaseSpeed(void *self_raw) {
    (void)self_raw;
    return enb_player_act_get_env_cfg()->run_speed;
}

/* 0x002131C0 */
void EnbPlayerActModeB_NoOp12(void *self_raw) {
    (void)self_raw;
}

/* 0x002131D0 */
void EnbPlayerActModeB_NoOp13(void *self_raw) {
    (void)self_raw;
}

/* 0x002131E0 */
void EnbPlayerActModeB_NoOp14(void *self_raw) {
    (void)self_raw;
}

/* 0x002131F0 */
void EnbPlayerActModeB_NoOp15(void *self_raw) {
    (void)self_raw;
}

/* 0x00213200 */
void EnbPlayerActModeB_NoOp18(void *self_raw) {
    (void)self_raw;
}

/* 0x00213210 */
void EnbPlayerActModeB_NoOp20(void *self_raw) {
    (void)self_raw;
}

/* 0x00213220 */
void *EnbPlayerActModeC_Destroy(void *self_raw) {
    return enb_player_act_mode_destroy_chain(self_raw, gEnbData_Table_457);
}

/* 0x00213270 */
s32 EnbPlayerActModeC_GetPriority(void *self_raw) {
    (void)self_raw;
    return 3;
}

/* 0x00213280 */
void *EnbPlayerActModeC_GetTag(void *self_raw) {
    (void)self_raw;
    return (void *)(uptr)kEnbRoData_Table_2406;
}

/* 0x00213290 */
f32 EnbPlayerActModeC_GetBaseSpeed(void *self_raw) {
    (void)self_raw;
    return enb_player_act_get_env_cfg()->run_speed;
}

/* 0x002132B0 */
void EnbPlayerActModeC_NoOp15(void *self_raw) {
    (void)self_raw;
}

/* 0x002132C0 */
void *EnbPlayerActModeD_Destroy(void *self_raw) {
    return enb_player_act_mode_destroy_chain(self_raw, gEnbData_Table_458);
}

/* 0x00213310 */
s32 EnbPlayerActModeD_GetPriority(void *self_raw) {
    (void)self_raw;
    return 2;
}

/* 0x00213320 */
void *EnbPlayerActModeD_GetTag(void *self_raw) {
    (void)self_raw;
    return (void *)(uptr)kEnbRoData_Table_2407;
}

/* 0x00213330 */
f32 EnbPlayerActModeD_GetBaseSpeed(void *self_raw) {
    (void)self_raw;
    return enb_player_act_get_env_cfg()->jog_speed;
}

/* 0x00213350 */
void EnbPlayerActModeD_NoOp14(void *self_raw) {
    (void)self_raw;
}

/* 0x00213360 */
void *EnbPlayerActModeE_Destroy(void *self_raw) {
    return enb_player_act_mode_destroy_chain(self_raw, gEnbData_Table_459);
}

/* 0x002133B0 */
s32 EnbPlayerActModeE_GetPriority(void *self_raw) {
    (void)self_raw;
    return 1;
}

/* 0x002133C0 */
void *EnbPlayerActModeE_GetTag(void *self_raw) {
    (void)self_raw;
    return (void *)(uptr)kEnbRoData_Table_2408;
}

/* 0x002133D0 */
f32 EnbPlayerActModeE_GetBaseSpeed(void *self_raw) {
    (void)self_raw;
    return enb_player_act_get_env_cfg()->walk_speed;
}

/* 0x002133F0 */
void EnbPlayerActModeE_NoOp13(void *self_raw) {
    (void)self_raw;
}

/* 0x00213400 */
void *EnbPlayerActModeF_Destroy(void *self_raw) {
    return enb_player_act_mode_destroy_chain(self_raw, gEnbData_Table_460);
}

/* 0x00213450 */
s32 EnbPlayerActModeF_GetPriority(void *self_raw) {
    (void)self_raw;
    return 0;
}

/* 0x00213460 */
void *EnbPlayerActModeF_GetTag(void *self_raw) {
    (void)self_raw;
    return (void *)(uptr)kEnbRoData_Table_2409;
}

/* 0x00213470 */
f32 EnbPlayerActModeF_GetBaseSpeed(void *self_raw) {
    (void)self_raw;
    return enb_player_act_get_env_cfg()->walk_speed;
}

/* 0x00213490 */
void EnbPlayerActModeF_NoOp12(void *self_raw) {
    (void)self_raw;
}

/* 0x002134A0 */
void EnbPlayerActMode_NotifyAdapter(void *unused_raw, void *target_raw, const void *param_raw) {
    EnbPlayerActModeBase *target = (EnbPlayerActModeBase *)target_raw;
    const EnbPlayerActModeVtable *vtable = (const EnbPlayerActModeVtable *)target->vtable;
    const EnbPlayerActNotifyParam *param = (const EnbPlayerActNotifyParam *)param_raw;
    (void)unused_raw;
    vtable->slot_20(target, param->tag, param->val_a, param->val_b);
}

/* 0x002134C0 */
void *EnbPlayerActModeBase_Destroy(void *self_raw) {
    return enb_player_act_mode_destroy_chain(self_raw, NULL);
}

/* 0x00213500 */
void EnbPlayerActMode_SetIdleLocomotion(void *owner_raw) {
    EnbPlayerActModeOwner *owner = (EnbPlayerActModeOwner *)owner_raw;
    EnbPlayerCoord_SetLocomotionMode(owner->coord, 10U);
}

/* 0x00213510 */
void EnbPlayerSubsysGroup_Broadcast(void *group_raw, u32 target_id, u32 msg_id, void *param_raw) {
    EnbPlayerActSubsysGroup *group = (EnbPlayerActSubsysGroup *)group_raw;
    u32 masked_msg = (msg_id & 0xFFFFU) | 0x004E0000U;
    s32 i = 0;

    while (i < group->count) {
        EnbPlayerActSubsysItem *item = group->items[i];
        item->vtable->on_msg(item, target_id, masked_msg, param_raw, NULL);
        i++;
    }
}
