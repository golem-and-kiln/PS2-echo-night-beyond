#ifndef RENDER_FLICKER_FILTER_H
#define RENDER_FLICKER_FILTER_H

#include "types/all_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct EnbFlickerFilter5Obj {
    const void *vtable;     /* +0x00 */
    const void *sub_vtable; /* +0x04 */
} EnbFlickerFilter5Obj;

typedef struct EnbFlickerFilterPassObj {
    const void *vtable;     /* +0x00 */
    const void *sub_vtable; /* +0x04 */
} EnbFlickerFilterPassObj;

void EnbFlickerFilter5_Apply(void *filter_raw, EnbDrawViewport *viewport);
void EnbFlickerGs_PushClamp1(EnbGifStreamCursor *cursor, const u64 *reg_val);
void EnbFlickerGs_PushAlpha1(EnbGifStreamCursor *cursor, const u64 *reg_val);
void EnbFlickerGs_PushTest1(EnbGifStreamCursor *cursor, const u64 *reg_val);
void EnbFlickerGs_PushTex0_1(EnbGifStreamCursor *cursor, const u64 *reg_val);
void EnbFlickerGs_PushTex1_1(EnbGifStreamCursor *cursor, const u64 *reg_val);
void EnbFlickerGs_PushTexFlush(EnbGifStreamCursor *cursor, const u64 *reg_val);
void *EnbFlickerFilter5_Destroy(void *self_raw, s16 delete_flag);
void *EnbFlickerFilter5_Construct(void *self_raw);
void *EnbFlickerFilter5_DestroyThunk(void *self_raw, s16 delete_flag);

void EnbFlickerDebug_BuildMenu(void *unused_ctx, EnbTweakerFolder *folder);
void EnbFlickerFilterPass_Apply(void *filter_raw, EnbDrawViewport *viewport);
void *EnbFlickerFilterPass_Destroy(void *self_raw, s16 delete_flag);
void *EnbFlickerFilterPass_Construct(void *self_raw);
void *EnbFlickerFilterPass_DestroyThunk(void *self_raw, s16 delete_flag);

#ifdef __cplusplus
}
#endif

#endif /* RENDER_FLICKER_FILTER_H */
