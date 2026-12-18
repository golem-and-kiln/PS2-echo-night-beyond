#ifndef ENB_ACTOR_GHOST_ACTION_FACTORY_H
#define ENB_ACTOR_GHOST_ACTION_FACTORY_H

#include "common.h"
#include "types/all_types.h"

/* Ghost action placement-new thunks, cleanup helpers, and name accessors (0x00232D00..0x00233240). */

typedef struct EnbGhostFactoryAnimMoveObj {
    const void *vtable;
    void *ctrl;
    EnbMi2TrackPlayer track;
} EnbGhostFactoryAnimMoveObj;

typedef struct EnbGhostFactoryWalkObj {
    const void *vtable;
    void *ctrl;
    u32 reserved_08[2];
    EnbVec3f target_pos;
    f32 target_w;
    EnbMi2TrackPlayer track;
} EnbGhostFactoryWalkObj;

typedef struct EnbGhostFactoryTargetObj {
    const void *vtable;
    void *ctrl;
    u32 reserved_08[5];
    f32 target_w;
} EnbGhostFactoryTargetObj;

void *EnbGhostActionAttack_CreateThunk(void *buf_desc);
void *EnbGhostActionFly_CreateThunk(void *buf_desc);
void *EnbGhostActionAnimMove_CreateThunk(void *buf_desc);
void *EnbGhostActionWalk_CreateThunk(void *buf_desc);
void *EnbGhostActionTurn_CreateThunk(void *buf_desc);
void *EnbGhostActionWait_CreateThunk(void *buf_desc);
void *EnbGhostActionBlank_CreateThunk(void *buf_desc);
void *EnbGhostActionFly_Cleanup(void *action_raw);
void *EnbGhostActionFly_GetName(void *action_raw);
void *EnbGhostActionAnimMove_Cleanup(void *action_raw);
void *EnbGhostActionAnimMove_GetName(void *action_raw);
void *EnbGhostActionWalk_Cleanup(void *action_raw);
void *EnbGhostActionWalk_GetName(void *action_raw);
void *EnbGhostActionTurn_Cleanup(void *action_raw);
void *EnbGhostActionTurn_GetName(void *action_raw);
void *EnbGhostActionWait_Cleanup(void *action_raw);
void *EnbGhostActionWait_GetName(void *action_raw);
void *EnbGhostActionBlank_Cleanup(void *action_raw);
void EnbGhostActionBlank_NoopInit(void *action_raw, void *ctrl_raw, const void *req_raw);
void EnbGhostActionBlank_NoopStep(void *action_raw, f32 dt);
void *EnbGhostActionBlank_GetName(void *action_raw);

#endif /* ENB_ACTOR_GHOST_ACTION_FACTORY_H */
