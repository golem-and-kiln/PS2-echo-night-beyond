#ifndef RENDER_DRAW_SYSTEM_FRAME_H
#define RENDER_DRAW_SYSTEM_FRAME_H

#include "common.h"
#include "types/all_types.h"

void EnbDrawViewport_ApplyScratchTexPass(void *unused_obj, EnbDrawViewport *viewport);
void EnbDrawViewport_UpdateProjVec(EnbDrawViewport *viewport, const EnbVec4f *fog_vec);
EnbVec4f *EnbScreenTexDesc_GetOriginPtr(EnbScreenTexDesc *tex_desc);
EnbScreenTexDesc *EnbScreenTexDescPtr_Deref(EnbScreenTexDesc **top_ptr);
void EnbScreenTexDesc_PopCopy(EnbScreenTexDesc *dst, EnbScreenTexDesc **top_ptr);
void *EnbScreenTintPass_Destroy(void *self_raw, s16 delete_flag);

s32 EnbDrawSystem_AttachDebugPanel(EnbDrawSystem *draw_sys, EnbDebugPanel *panel);
f32 EnbDrawCore_SetClearColorOrFog(void *draw_core, const u32 *rgba_ptr);
void EnbDrawCore_ResetCommandStream(EnbDrawCore *draw_core, EnbDrawPacketBuffer *pkt_buf, s32 stream_idx);
void *EnbScreenColor_Construct(void *color_raw);
EnbRect4i *EnbRect4i_Construct(EnbRect4i *rect);
s32 EnbDrawCore_SetupDispEnv(EnbDrawCore *draw_core, s32 mode);
void EnbDrawCore_SetupPalDispEnv(EnbDrawCore *draw_core);
f32 EnbDrawSystem_EndFrame(EnbDrawSystem *draw_sys);

#endif /* RENDER_DRAW_SYSTEM_FRAME_H */
