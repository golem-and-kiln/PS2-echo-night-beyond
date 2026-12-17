#ifndef ENB_RENDER_GHOST_FILTER_VMD_H
#define ENB_RENDER_GHOST_FILTER_VMD_H

#include "common.h"
#include "types/all_types.h"

typedef struct EnbGhostVmdFilterSubObjVtable {
    const void *reserved_slots[4];
    void (*cleanup)(void *self);
} EnbGhostVmdFilterSubObjVtable;

typedef struct EnbGhostVmdFilterSubObj {
    const EnbGhostVmdFilterSubObjVtable *vtable;
} EnbGhostVmdFilterSubObj;

typedef struct EnbGhostVmdFilterObj {
    const void *vtable;
    union {
        EnbGhostVmdFilterSubObj *sub;
        f32 blur_scale;
    } state;
} EnbGhostVmdFilterObj;

/* 0x00250DC0..0x00251670: Ghost VMD fullscreen blur filter & GS setup */
void *EnbGhostVmdFilter_Destroy(void *filter_raw, s16 delete_flag);
void EnbGhostVmdFilter_EmitFullscreenBlurPass(void *filter_raw, void *render_ctx_raw, const void *tex_desc_raw);
void EnbGhostVmdFilter_PushGsClamp1(void *cursor_raw, const u64 *val_ptr);
void EnbGhostVmdFilter_PushGsTex0_1(void *cursor_raw, const u64 *val_ptr);
void EnbGhostVmdFilter_PushGsTex1_1(void *cursor_raw, const u64 *val_ptr);
void EnbGhostVmdFilter_PushGsTexA(void *cursor_raw, const u64 *val_ptr);
void EnbGhostVmdFilter_PushGsTexFlush(void *cursor_raw, const u64 *val_ptr);
void EnbGhostVmdFilter_PushGsZbuf2(void *cursor_raw, const u64 *val_ptr);
void EnbGhostVmdFilter_PushGsFrame1(void *cursor_raw, const u64 *val_ptr);
void EnbGhostVmdFilter_Draw(void *filter_raw, void *render_ctx_raw);

#endif
