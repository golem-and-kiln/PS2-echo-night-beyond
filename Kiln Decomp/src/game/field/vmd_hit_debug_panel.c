#include "field/vmd_hit_debug_panel.h"
#include "game_protos.h"
#include "globals.h"
#include "sdk/ee_sdk.h"

s32 EnbHitProbeCtx_AttachDebugPanel(EnbHitProbeObj *probe, void *span_ctrl, void *hit_data) {
    if (kEnbRoData_Table_446[0] != 0U) {
        u32 tracker_slot = 0U;
        const void *label_raw = kEnbRoData_Table_2013;
        const char *label = label_raw;
        void *folder_raw;
        EnbDebugPanelView *folder;

        kEnbRoData_Table_446[0] = 0U;
        EnbMemTracker_TagPtr(&tracker_slot, label);
        folder_raw = EnbTweakerFolder_Create(gEnbMenu_VmdDebugRootPtr, label);
        folder = folder_raw;
        EnbHitDebugPanel_PopulateTweakers(probe, folder);
        EnbMemTracker_DetachScope(&tracker_slot, -1);
    }
    probe->hit_data = hit_data;
    probe->span_ctrl = span_ctrl;
    return 1;
}

void EnbHitDebugPanel_PopulateTweakers(EnbHitProbeObj *probe, EnbDebugPanelView *panel) {
    const u32 *item_labels[6] = {
        kEnbRoData_Table_2014,
        kEnbRoData_Table_2015,
        kEnbRoData_Table_2016,
        kEnbRoData_Table_2017,
        kEnbRoData_Table_2018,
        kEnbRoData_Table_2019,
    };
    void *targets[6];
    s32 i;

    (void)probe;
    targets[0] = &gEnbCollision_WallEnabled;
    targets[1] = &gEnbCollision_FloorEnabled;
    targets[2] = &gEnbCollision_SphereEnabled;
    targets[3] = &gEnbCollision_FilterAltFlag;
    targets[4] = &gEnbHit_EnableLighting;
    targets[5] = &gEnbHit_DrawWireframeMode;

    for (i = 0; i < 6; i++) {
        void *item_raw;
        EnbTweakerComboBox *combo;
        const void *label_raw = item_labels[i];
        const char *label = label_raw;
        s32 *target_s32 = targets[i];
        s32 matched_idx = -1;
        s32 k;

        if (!gEnbMemoryArena_Initialized) {
            EnbMemoryArena_Construct(&gEnbMemoryArena);
            Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbBss_Buffer_241);
            gEnbMemoryArena_Initialized = 1U;
        }

        item_raw = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x74, kEnbStr_ComboBox_3);
        combo = item_raw;
        if (combo != NULL) {
            EnbTweakerIntItem_Init(combo, label, &combo->selected_idx, 0, 1, 1, 1);
            combo->base.vtable = kEnbTweakerComboS32_Vtable;
            combo->target_ptr = target_s32;
            combo->options = kEnbVmdOpt_OffOn;
            if (combo->base.max_val >= 0) {
                s32 target_val = *target_s32;
                for (k = 0; k <= combo->base.max_val; k++) {
                    if (target_val == combo->options[k].value) {
                        matched_idx = k;
                        break;
                    }
                }
            }
            combo->selected_idx = matched_idx;
        }
        panel->vtable.widget->add_child(panel, combo, 1);
    }
}
