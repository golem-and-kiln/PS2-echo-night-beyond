#ifndef RENDER_VMD_RENDER_H
#define RENDER_VMD_RENDER_H

#include "types/all_types.h"

#define ENB_VMD_MODEL_MAGIC_V1 0x000097A5U
#define ENB_VMD_MODEL_MAGIC_V2 0x000997A5U
#define ENB_VMD_MODEL_MAGIC_V3 0x009997A5U
#define ENB_VMD_MODEL_MAGIC_MAP 0x00009705U

#define ENB_VMD_HUD_SLOT_MONITOR 0U
#define ENB_VMD_HUD_SLOT_HEART 1U
#define ENB_VMD_HUD_SLOT_BATTERY 2U
#define ENB_VMD_HUD_SLOT_FLASH 3U
#define ENB_VMD_HUD_SLOT_EVENT_SFX 4U

s32 EnbVmdObject_CalcPacketSize(EnbVmdObject *obj, void *model_pos, void *render_opts);
void EnbVmdMapObject_Render(
    EnbVmdObject *obj,
    EnbRenderContext *ctx,
    void *model_pos,
    void *render_opts);
void EnbVmdMapObject_RenderShadowPass(
    EnbVmdObject *obj,
    EnbRenderContext *ctx,
    void *model_pos,
    void *render_opts,
    u32 shadow_arg0,
    u32 shadow_arg1,
    u32 shadow_arg2,
    u32 shadow_arg3);
void EnbVmdMapObject_BindMaterialGsPacket(
    EnbVmdObject *obj,
    EnbGifStreamCursor *cursor,
    EnbVmdDrawMaterial *mat,
    u8 slot_tag,
    u8 prim_flag);
void EnbVmdMapObject_BuildMeshMask(EnbVmdObject *obj, EnbRenderContext *ctx);
s32 EnbVmdMapObject_CalcPacketSize(EnbVmdObject *obj, void *model_pos, void *render_opts);
void EnbVmdAltObject_Render(
    EnbVmdObject *obj,
    EnbRenderContext *ctx,
    void *model_pos,
    void *render_opts);
s32 EnbVmdAltObject_CalcPacketSize(EnbVmdObject *obj, void *model_pos, void *render_opts);

#endif /* RENDER_VMD_RENDER_H */
