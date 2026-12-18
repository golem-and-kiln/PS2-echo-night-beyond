#ifndef ENB_RENDER_GHOST_RENDER_NODE_H
#define ENB_RENDER_GHOST_RENDER_NODE_H

#include "common.h"
#include "types/all_types.h"

void EnbGhostRenderNode_DrawOverlay(void *node_raw, void *viewport_raw);
void EnbGhostRenderNode_ResetBuckets(void *render_node);
void EnbGhostRenderNode_Detach(void *render_node);
void EnbGhostRenderNode_Attach(void *render_node);
void EnbGhostRenderNode_ClearVramBuffers(void *node_raw, void *viewport_raw);
void EnbGhostRenderPass_SubmitReset(void *pass_obj, void *model_sys, void *renderer);

#endif
