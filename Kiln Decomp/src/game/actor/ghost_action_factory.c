#include "actor/ghost_action_factory.h"
#include "globals.h"

static void enb_ghost_factory_reset_track(EnbMi2TrackPlayer *track) {
    track->cur_frame = 0.0f;
    track->start_frame = 0.0f;
    track->end_frame = 0.0f;
    track->total_frames = 0;
    track->node_index = -1;
    track->motion_ptr = NULL;
    track->node_track_ptr = NULL;
    track->cur_keyframe = NULL;
    track->loop_flag = 0U;
}

static void *enb_ghost_factory_cleanup_vtable(void *action_raw, const void *leaf_vtable) {
    EnbGhostFactoryTargetObj *action = (EnbGhostFactoryTargetObj *)action_raw;

    if (action != NULL) {
        action->vtable = leaf_vtable;
        action->vtable = gEnbData_Table_513;
        action->vtable = kEnbBaseSceneObject_Vtable;
        action->vtable = kEnbBaseSceneObject_AltVtable;
    }
    return action_raw;
}

/* 0x00232F50 */
static void *enb_ghost_factory_construct_blank(EnbOwnedMemBuf *buf) {
    EnbGhostFactoryTargetObj *action = (EnbGhostFactoryTargetObj *)buf->data;

    if (action != NULL) {
        action->vtable = kEnbBaseSceneObject_AltVtable;
        action->vtable = kEnbBaseSceneObject_Vtable;
        action->vtable = gEnbData_Table_513;
        action->vtable = gEnbData_Table_514;
    }
    return action;
}

/* 0x00232FA0 */
static void *enb_ghost_factory_construct_wait(EnbOwnedMemBuf *buf) {
    EnbGhostFactoryTargetObj *action = (EnbGhostFactoryTargetObj *)buf->data;

    if (action != NULL) {
        action->vtable = kEnbBaseSceneObject_AltVtable;
        action->vtable = kEnbBaseSceneObject_Vtable;
        action->vtable = gEnbData_Table_513;
        action->vtable = gEnbData_Table_512;
    }
    return action;
}

/* 0x00232FF0 */
static void *enb_ghost_factory_construct_turn(EnbOwnedMemBuf *buf) {
    EnbGhostFactoryTargetObj *action = (EnbGhostFactoryTargetObj *)buf->data;

    if (action != NULL) {
        action->vtable = kEnbBaseSceneObject_AltVtable;
        action->vtable = kEnbBaseSceneObject_Vtable;
        action->vtable = gEnbData_Table_513;
        action->vtable = gEnbData_Table_511;
    }
    return action;
}

/* 0x00233040 */
static void *enb_ghost_factory_construct_walk(EnbOwnedMemBuf *buf) {
    EnbGhostFactoryWalkObj *action = (EnbGhostFactoryWalkObj *)buf->data;

    if (action != NULL) {
        action->vtable = kEnbBaseSceneObject_AltVtable;
        action->vtable = kEnbBaseSceneObject_Vtable;
        action->vtable = gEnbData_Table_513;
        action->vtable = gEnbData_Table_510;
        action->target_w = 1.0f;
        enb_ghost_factory_reset_track(&action->track);
    }
    return action;
}

/* 0x002330C0 */
static void *enb_ghost_factory_construct_anim_move(EnbOwnedMemBuf *buf) {
    EnbGhostFactoryAnimMoveObj *action = (EnbGhostFactoryAnimMoveObj *)buf->data;

    if (action != NULL) {
        action->vtable = kEnbBaseSceneObject_AltVtable;
        action->vtable = kEnbBaseSceneObject_Vtable;
        action->vtable = gEnbData_Table_513;
        action->vtable = gEnbData_Table_509;
        enb_ghost_factory_reset_track(&action->track);
    }
    return action;
}

/* 0x00233130 */
static void *enb_ghost_factory_construct_fly(EnbOwnedMemBuf *buf) {
    EnbGhostFactoryTargetObj *action = (EnbGhostFactoryTargetObj *)buf->data;

    if (action != NULL) {
        action->vtable = kEnbBaseSceneObject_AltVtable;
        action->vtable = kEnbBaseSceneObject_Vtable;
        action->vtable = gEnbData_Table_513;
        action->vtable = gEnbData_Table_508;
        action->target_w = 1.0f;
    }
    return action;
}

/* 0x00233180 */
static void *enb_ghost_factory_construct_attack(EnbOwnedMemBuf *buf) {
    EnbGhostFactoryTargetObj *action = (EnbGhostFactoryTargetObj *)buf->data;

    if (action != NULL) {
        action->vtable = kEnbBaseSceneObject_AltVtable;
        action->vtable = kEnbBaseSceneObject_Vtable;
        action->vtable = gEnbData_Table_513;
        action->vtable = gEnbData_Table_507;
        action->target_w = 1.0f;
    }
    return action;
}

/* 0x00232D00 */
void *EnbGhostActionAttack_CreateThunk(void *buf_desc) {
    return enb_ghost_factory_construct_attack((EnbOwnedMemBuf *)buf_desc);
}

/* 0x00232D10 */
void *EnbGhostActionFly_CreateThunk(void *buf_desc) {
    return enb_ghost_factory_construct_fly((EnbOwnedMemBuf *)buf_desc);
}

/* 0x00232D20 */
void *EnbGhostActionAnimMove_CreateThunk(void *buf_desc) {
    return enb_ghost_factory_construct_anim_move((EnbOwnedMemBuf *)buf_desc);
}

/* 0x00232D30 */
void *EnbGhostActionWalk_CreateThunk(void *buf_desc) {
    return enb_ghost_factory_construct_walk((EnbOwnedMemBuf *)buf_desc);
}

/* 0x00232D40 */
void *EnbGhostActionTurn_CreateThunk(void *buf_desc) {
    return enb_ghost_factory_construct_turn((EnbOwnedMemBuf *)buf_desc);
}

/* 0x00232D50 */
void *EnbGhostActionWait_CreateThunk(void *buf_desc) {
    return enb_ghost_factory_construct_wait((EnbOwnedMemBuf *)buf_desc);
}

/* 0x00232D60 */
void *EnbGhostActionBlank_CreateThunk(void *buf_desc) {
    return enb_ghost_factory_construct_blank((EnbOwnedMemBuf *)buf_desc);
}

/* 0x00232D70 */
void *EnbGhostActionFly_Cleanup(void *action_raw) {
    return enb_ghost_factory_cleanup_vtable(action_raw, gEnbData_Table_508);
}

/* 0x00232DC0 */
void *EnbGhostActionFly_GetName(void *action_raw) {
    (void)action_raw;
    return (void *)(uptr)kEnbRoData_Table_2543;
}

/* 0x00232DD0 */
void *EnbGhostActionAnimMove_Cleanup(void *action_raw) {
    return enb_ghost_factory_cleanup_vtable(action_raw, gEnbData_Table_509);
}

/* 0x00232E20 */
void *EnbGhostActionAnimMove_GetName(void *action_raw) {
    (void)action_raw;
    return (void *)(uptr)kEnbRoData_Table_2544;
}

/* 0x00232E30 */
void *EnbGhostActionWalk_Cleanup(void *action_raw) {
    return enb_ghost_factory_cleanup_vtable(action_raw, gEnbData_Table_510);
}

/* 0x00232E80 */
void *EnbGhostActionWalk_GetName(void *action_raw) {
    (void)action_raw;
    return (void *)(uptr)kEnbRoData_Table_2545;
}

/* 0x00232E90 */
void *EnbGhostActionTurn_Cleanup(void *action_raw) {
    return enb_ghost_factory_cleanup_vtable(action_raw, gEnbData_Table_511);
}

/* 0x00232EE0 */
void *EnbGhostActionTurn_GetName(void *action_raw) {
    (void)action_raw;
    return (void *)(uptr)kEnbRoData_Table_2546;
}

/* 0x00232EF0 */
void *EnbGhostActionWait_Cleanup(void *action_raw) {
    return enb_ghost_factory_cleanup_vtable(action_raw, gEnbData_Table_512);
}

/* 0x00232F40 */
void *EnbGhostActionWait_GetName(void *action_raw) {
    (void)action_raw;
    return (void *)(uptr)kEnbRoData_Table_2547;
}

/* 0x002331D0 */
void *EnbGhostActionBlank_Cleanup(void *action_raw) {
    return enb_ghost_factory_cleanup_vtable(action_raw, gEnbData_Table_514);
}

/* 0x00233220 */
void EnbGhostActionBlank_NoopInit(void *action_raw, void *ctrl_raw, const void *req_raw) {
    (void)action_raw;
    (void)ctrl_raw;
    (void)req_raw;
}

/* 0x00233230 */
void EnbGhostActionBlank_NoopStep(void *action_raw, f32 dt) {
    (void)action_raw;
    (void)dt;
}

/* 0x00233240 */
void *EnbGhostActionBlank_GetName(void *action_raw) {
    (void)action_raw;
    return (void *)(uptr)kEnbRoData_Table_2548;
}
