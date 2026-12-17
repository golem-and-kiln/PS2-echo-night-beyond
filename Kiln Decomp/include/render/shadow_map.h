#ifndef RENDER_SHADOW_MAP_H
#define RENDER_SHADOW_MAP_H

#include "types/all_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct EnbShadowCasterSlotData {
    u8 reserved_00[0x20];       /* +0x00 */
    EnbRenderTarget render_tgt; /* +0x20 */
    u8 reserved_2c_gap[0];      /* note: slot at +0x2C overlaps pass area */
} EnbShadowCasterSlotData;

typedef struct EnbShadowCasterHandle {
    const void *vtable; /* +0x00 */
    void *slot_data;    /* +0x04 */
} EnbShadowCasterHandle;

typedef struct EnbShadowVramViewerRef {
    u8 reserved_00[0xE8]; /* +0x00 */
    s32 shadow_tbp;      /* +0xE8 */
    s32 unused_ec;       /* +0xEC */
    s32 shadow_gtoa_tbp; /* +0xF0 */
    s32 unused_f4;       /* +0xF4 */
} EnbShadowVramViewerRef;

void EnbShadowVmd_EmitPrimGsTail(
    void *obj_raw,
    EnbGifStreamCursor *cursor,
    EnbVmdDrawMaterial *mat,
    u8 slot_tag,
    u8 prim_flag);
s32 EnbShadowVmd_CalcPacketSize(void *ctrl_raw, void *model_pos, void *render_opts, s32 max_bytes);
void EnbShadowVmd_PushTexSetup(const void *obj_raw, EnbGifStreamCursor *cursor);
void EnbShadowVmd_DrawCaster(
    void *obj_raw,
    EnbRenderContext *render_ctx,
    void *bone_mats,
    s32 mat_count);
void EnbShadowVmd_BindMaterialGsPacket(
    void *ctrl_raw,
    EnbGifStreamCursor *cursor,
    EnbVmdDrawMaterial *mat,
    u8 slot_tag,
    u8 prim_flag);
void EnbShadowVmd_PushEndPacket(void *obj_raw, EnbGifStreamCursor *cursor);
void EnbShadowVmd_ResetState(void *ctrl_raw);
void EnbShadowMap_SubmitModelSlot(void *caster_raw, EnbDrawViewport *viewport);
void EnbShadowMap_GToAConvertPass(void *unused_obj, EnbDrawViewport *viewport);

void EnbShadowGs_PushTex0_1(EnbGifStreamCursor *cursor, const u64 *reg_val);
void EnbShadowGs_PushTex1_1(EnbGifStreamCursor *cursor, const u64 *reg_val);
void EnbShadowGs_PushTexa(EnbGifStreamCursor *cursor, const u64 *reg_val);
void EnbShadowGs_PushTexFlush(EnbGifStreamCursor *cursor, const u64 *reg_val);
void EnbShadowGs_PushClamp1(EnbGifStreamCursor *cursor, const u64 *reg_val);
void EnbShadowGs_PushAlpha1(EnbGifStreamCursor *cursor, const u64 *reg_val);
void EnbShadowGs_PushTest1(EnbGifStreamCursor *cursor, const u64 *reg_val);
void EnbShadowGs_PushZbuf1(EnbGifStreamCursor *cursor, const u64 *reg_val);
void EnbShadowGs_PushFrame1(EnbGifStreamCursor *cursor, const u64 *reg_val);

void EnbShadowMap_EndViewport(void *caster_raw, EnbDrawViewport *viewport);
void EnbShadowMap_BeginViewport(void *caster_raw, EnbDrawViewport *viewport);
void EnbShadowDebug_BuildMenu(void *unused_ctx, EnbTweakerFolder *folder);

#ifdef __cplusplus
}
#endif

#endif /* RENDER_SHADOW_MAP_H */
