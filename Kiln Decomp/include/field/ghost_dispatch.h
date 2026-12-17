#ifndef FIELD_GHOST_DISPATCH_H
#define FIELD_GHOST_DISPATCH_H

#include "types/all_types.h"

void EnbGhostScene_BroadcastMsg(void *scene_raw, s32 param1, s32 msg_id, s32 param3);
s32 EnbGhostScene_DispatchEvent(void *scene_raw, s32 event_id, s32 param2);
void EnbGhostScene_SetActive(void *scene_raw, s32 active);
void EnbGhostScene_UpdateDoorVisibility(void *scene_raw, void *view_obj, s32 hide_flag);
void EnbGhostScene_RenderTargetPool(void *scene_raw, void *render_ctx, void *render_flags, void *render_param);

#endif /* FIELD_GHOST_DISPATCH_H */
