#ifndef ENB_FIELD_STAY_SCENE_DTORS_H
#define ENB_FIELD_STAY_SCENE_DTORS_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbStayDestructObjView {
    const void *vtable; /* +0x0000 */
    const void *sub_vtable_04; /* +0x0004 */
    u8 reserved_08[0x1D88];
    u8 body_1d90[0x610]; /* +0x1D90 max span */
} EnbStayDestructObjView;

typedef struct EnbStayGhostWrapVtable {
    u32 reserved_00[10];
    void (*slot_28)(void *wrap_obj, void *arg); /* +0x28 */
    s32 (*slot_2c)(void *wrap_obj, void *arg); /* +0x2C */
    u32 reserved_30[9];
    void *(*get_wrap_obj)(void *actor_obj); /* +0x54 */
} EnbStayGhostWrapVtable;

typedef struct EnbStayGhostActorObj {
    const EnbStayGhostWrapVtable *vtable; /* +0x00 */
} EnbStayGhostActorObj;

typedef struct EnbStayGhostSyncObj {
    const void *vtable; /* +0x00 */
    u8 sync_flag; /* +0x04 */
    u8 pad_05[3];
    void *stream_slot_08; /* +0x08 */
    EnbStayGhostActorObj *actor_0c; /* +0x0C */
} EnbStayGhostSyncObj;

void *EnbStayShaderItemScene_Destroy(void *scene_raw, s16 delete_flag);
void *EnbStayShaderBScene_Destroy(void *scene_raw, s16 delete_flag);
void *EnbStayShaderAScene_Destroy(void *scene_raw, s16 delete_flag);
void *EnbStayClipScene_Destroy(void *scene_raw, s16 delete_flag);
void *EnbStayFilterScene_Destroy(void *scene_raw, s16 delete_flag);
void *EnbStayFilterAltScene_Destroy(void *scene_raw, s16 delete_flag);
void EnbStayGhostSync_OnDisable(void *sync_raw);
void EnbStayGhostSync_OnEnable(void *sync_raw);
void EnbStayGhostSync_Noop(void);
u8 EnbStayGhostSync_GetFlag(const void *sync_raw);
s32 EnbStayGhostSync_TryDispatchWrapA(void *sync_raw, void *arg_raw);
void EnbStayGhostSync_DispatchWrapB(void *sync_raw, void *arg_raw);
s32 EnbStayGhostSync_PauseStream(void *sync_raw);

#endif
