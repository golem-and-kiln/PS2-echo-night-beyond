#ifndef ENB_ACTOR_GHOST_ACTOR_PROXY_H
#define ENB_ACTOR_GHOST_ACTOR_PROXY_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbGhostActorProxy {
    EnbAudioChannelAdapter adapter; /* +0x00..+0x07 */
    void *node_08;                  /* +0x08 */
} EnbGhostActorProxy;

typedef struct EnbMovieSeqPlayer {
    const void *vtable;             /* +0x00 */
    const void *draw_vtable_04;     /* +0x04 */
    u8 reserved_08[0x08];           /* +0x08..+0x0F */
    u8 finished_10;                 /* +0x10 */
    u8 pad_11[3];                   /* +0x11..+0x13 */
    EnbOwnedMemBuf file_buf_14;     /* +0x14..+0x23 */
    EnbOwnedMemBuf stream_buf_24;   /* +0x24..+0x33 */
    u32 frame_count_34;             /* +0x34 */
} EnbMovieSeqPlayer;

const void *EnbGhostActorProxy_GetTypeInfo(void);
void EnbShaderBScene_RenderThunk(void *sub_raw, void *viewport_raw);
void *EnbStayShaderBScene_DestroyThunk(void *sub_raw, s16 delete_flag);
s32 EnbGhostActorProxy_ApplyFilter(void *proxy_raw, void *target_raw);
void EnbGhostActorProxy_DispatchCmd(void *proxy_raw, const u32 *cmd_word_ptr);
void *EnbGhostActorProxy_Construct(void *proxy_raw, void *node_raw);
void EnbMovieSeqPlayer_EnqueueDraw(void *player_raw);
void *EnbMovieSeqPlayer_Destroy(void *player_raw, s16 delete_flag);
void EnbMovieSeqPlayer_ReleaseBuffers(void *player_raw);
void EnbMovieSeqPlayer_ClearFinished(void *player_raw);
void EnbMovieSeqPlayer_RenderFrame(void *player_raw, void *viewport_raw);
void EnbMovieSeqPlayer_StepFrame(void *player_raw);
void EnbMovieSeqPlayer_StartStream(void *player_raw);
const void *EnbMovieSeqPlayer_GetTypeInfo(void);
void EnbMovieSeqPlayer_RenderFrameThunk(void *sub_raw, void *viewport_raw);
void *EnbMovieSeqPlayer_DestroyThunk(void *sub_raw, s16 delete_flag);

#endif /* ENB_ACTOR_GHOST_ACTOR_PROXY_H */
