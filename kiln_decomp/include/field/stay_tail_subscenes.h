#ifndef ENB_FIELD_STAY_TAIL_SUBSCENES_H
#define ENB_FIELD_STAY_TAIL_SUBSCENES_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbPssOwnedMemBuf {
    const void *vtable_00;        /* +0x00 */
    void *buf_ptr_04;             /* +0x04 */
    u32 size_08;                  /* +0x08 */
    u8 owned_0c;                  /* +0x0C */
    u8 reserved_0d[3];            /* +0x0D */
} EnbPssOwnedMemBuf;

typedef struct EnbStayFullSubView {
    u8 reserved_00[0x18];         /* +0x00 */
    EnbPssOwnedMemBuf owned_18;   /* +0x18 */
} EnbStayFullSubView;

typedef struct EnbPssMovieSubObj {
    const void *vtable_00;        /* +0x00 */
    const void *sub_vtable_04;    /* +0x04 */
    u8 reserved_08[8];            /* +0x08 */
    s32 movie_id_10;              /* +0x10 */
    u8 stream_mode_14;            /* +0x14 */
    u8 reserved_15[3];            /* +0x15 */
    EnbPssOwnedMemBuf owned_18;   /* +0x18..+0x27 */
} EnbPssMovieSubObj;

typedef struct EnbEndingSubVtable {
    u32 reserved_00[2];           /* +0x00 */
    void *(*destroy)(void *self_raw, s16 delete_flag); /* +0x08 */
} EnbEndingSubVtable;

typedef struct EnbEndingSubSlot {
    const EnbEndingSubVtable *vtable_00; /* +0x00 */
    u8 reserved_04[0x1AC];               /* +0x04 */
    s32 state_1b0;                       /* +0x1B0 */
} EnbEndingSubSlot;

typedef struct EnbEndingWorldRef {
    u8 reserved_00[0x22F0];       /* +0x00 */
    EnbDocument *doc_22f0;        /* +0x22F0 */
} EnbEndingWorldRef;

typedef struct EnbEndingSceneMgrObj {
    const void *vtable_00;        /* +0x00 */
    const void *sub_vtable_04;    /* +0x04 */
    u8 reserved_08[8];            /* +0x08 */
    const void *entry_vtable_10;  /* +0x10 */
    void *entry_ptr_14;           /* +0x14 */
    u32 entry_count_18;           /* +0x18 */
    u32 entry_cap_1c;             /* +0x1C */
    u32 entry_words_20[4];        /* +0x20 */
    EnbEndingWorldRef *world_2c;  /* +0x2C */
    EnbEndingSubSlot *slot_30;    /* +0x30 */
    EnbEndingSubSlot *slot_34;    /* +0x34 */
    EnbEndingSubSlot *slot_38;    /* +0x38 */
    EnbEndingSubSlot *slot_3c;    /* +0x3C */
    EnbEndingSubSlot *slot_40;    /* +0x40 */
    EnbEndingSubSlot *slot_44;    /* +0x44 */
    u8 reserved_48[0x18];         /* +0x48 */
    const void *node_vtable_60;   /* +0x60 */
    void *node_ptr_64;            /* +0x64 */
    u32 node_count_68;            /* +0x68 */
    u32 node_cap_6c;              /* +0x6C */
} EnbEndingSceneMgrObj;

typedef struct EnbStaffRollSubObj {
    const void *vtable_00;        /* +0x00 */
    const void *sub_vtable_04;    /* +0x04 */
    u8 reserved_08[0x0C];         /* +0x08 */
    const void *cursor_a_vt_14;   /* +0x14 */
    u32 cursor_a_18;              /* +0x18 */
    u32 cursor_a_1c;              /* +0x1C */
    u8 cursor_a_flag_20;          /* +0x20 */
    u8 reserved_21[3];            /* +0x21 */
    const void *cursor_b_vt_24;   /* +0x24 */
    u32 cursor_b_28;              /* +0x28 */
    u32 cursor_b_2c;              /* +0x2C */
    u8 cursor_b_flag_30;          /* +0x30 */
    u8 reserved_31[7];            /* +0x31 */
} EnbStaffRollSubObj;

void EnbStayFullSub_Reset(void *sub_raw);
void EnbPssMovieSub_OpenAndPlay(void *sub_raw);
void EnbPssMovieSub_CloseAndClear(void *sub_raw);
void EnbPssMovieSub_StopAudioFade(void *sub_raw);
void EnbStayTailHost_Cleanup(void *tail_root_raw);
void EnbPssMovieSub_VideoCallbackNoop(void);
s32 EnbPssMovieSub_PollSkipPad(void);
void *EnbPssMovieSub_DestroyThunk04(void *sub_raw, s16 delete_flag);
void EnbPssMovieSub_EnterIdleCmd(void *sub_raw);
void EnbPssMovieSub_EnterActiveCmd(void *sub_raw);
void *EnbEndingSceneHost_Destroy(void *mgr_raw, s16 delete_flag);
void EnbEndingSceneMgr_CleanupSub(void *sub_raw);
void EnbEndingSceneMgr_SendZeroCmd(void *mgr_raw);
void EnbEndingSceneMgr_SwitchToCreditsA(void *mgr_raw);
void EnbEndingSceneMgr_SwitchToCreditsB(void *mgr_raw);
void EnbEndingSceneMgr_AdvanceAfterMovie(void *mgr_raw);
void EnbEndingSceneMgr_AdvancePhaseA(void *mgr_raw);
void EnbEndingSceneMgr_AdvancePhaseB(void *mgr_raw);
void EnbEndingSceneMgr_AttachSubScene(void *mgr_raw);
void EnbEndingSceneMgr_OnExitReset(void *mgr_raw);
void EnbEndingSceneMgr_OnEnterInit(void *mgr_raw);

#endif /* ENB_FIELD_STAY_TAIL_SUBSCENES_H */
