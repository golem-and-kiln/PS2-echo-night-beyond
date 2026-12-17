#ifndef FIELD_VMD_HIT_DEBUG_PANEL_H
#define FIELD_VMD_HIT_DEBUG_PANEL_H

#include "common.h"
#include "types/all_types.h"

s32 EnbHitProbeCtx_AttachDebugPanel(EnbHitProbeObj *probe, void *span_ctrl, void *hit_data);
void EnbHitDebugPanel_PopulateTweakers(EnbHitProbeObj *probe, EnbDebugPanelView *panel);

#endif /* FIELD_VMD_HIT_DEBUG_PANEL_H */
