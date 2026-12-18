/* Debug menu command items, panel destructors, and GS register sub-panel builders. */

#include <stdarg.h>

#include "common.h"
#include "types/all_types.h"
#include "globals.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#include "sdk/ee_sdk.h"
#pragma clang diagnostic pop

#include "game_protos.h"
#include "menu/debug_menu.h"

static void enb_ensure_memory_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, &gEnbEcho3_MemoryArenaAtexitNode);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void enb_free_in_debug_slot(void *obj, s16 delete_flag) {
    if (delete_flag > 0) {
        enb_ensure_memory_arena();
        EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 3U, obj);
    }
}

static EnbDebugGsSubPanel *enb_gs_create_subpanel(
    EnbDebugGsRegPanel *parent,
    s32 size,
    const char *alloc_tag,
    const char *panel_title,
    const EnbDebugWidgetVtable *vtable
) {
    EnbDebugGsSubPanel *subpanel;

    enb_ensure_memory_arena();
    subpanel = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, size, alloc_tag);
    if (subpanel != NULL) {
        EnbDebugPanel_ConstructNamed(subpanel, panel_title);
        subpanel->vtable = vtable;
        subpanel->vtable->slot_2c(subpanel);
    }
    EnbDebugGsPanel_InitWidgets(subpanel);
    EnbDebugPanel_SetTitle(subpanel, alloc_tag);
    parent->vtable->add_child(parent, subpanel, 1);
    parent->subpanel_list.items[parent->subpanel_list.count] = subpanel;
    parent->subpanel_list.count++;
    return subpanel;
}

/* 0x00130EF0 */
EnbDebugCommandLabel *EnbDebugMenu_AddCommandLabel(EnbDebugPanel *panel, void *target_obj, const EnbPtmf *callback, u32 callback_param, const char *fmt, ...) {
    va_list args;
    EnbDebugCommandLabel *item;

    enb_ensure_memory_arena();
    item = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x68, kEnbStr_CommandLabel);
    if (item != NULL) {
        item->base.vtable = &kEnbDebugMenuItem_Vtable;
        item->base.vtable = &kEnbDebugCommandItemBase_Vtable;
        item->base.vtable = &kEnbDebugCommandBase_Vtable;
        item->base.visible_flag = 0U;
        item->base.parent_node = 0;
        item->base.prev_node = 0;
        item->base.next_node = 0;
        if (kEnbStr_EmptyDebugLabel[0] != '\0') {
            CRT__strncpy(item->base.label, kEnbStr_EmptyDebugLabel, 0x3F);
            *EnbStr_OffsetPtr(item->base.label, 0x3F) = '\0';
        } else {
            *EnbStr_OffsetPtr(item->base.label, 0) = '\0';
        }
        item->base.vtable = &kEnbDebugCommandLabel_Vtable;
        item->target_obj = target_obj;
        item->callback = *callback;
        item->callback_param = callback_param;
        va_start(args, fmt);
        EnbDebugItem_FormatLabel(item, fmt, args);
        va_end(args);
    }
    panel->vtable->add_child(panel, item, 1);
    return item;
}

/* 0x001310D0 */
void *EnbDebugCommandBase_Destroy(void *self_raw, s16 delete_flag) {
    EnbDebugWidgetBase *item = self_raw;

    if (item != NULL) {
        item->vtable = &kEnbDebugCommandBase_Vtable;
        item->vtable = &kEnbDebugCommandItemBase_Vtable;
        item->vtable = &kEnbDebugMenuItem_Vtable;
        enb_free_in_debug_slot(item, delete_flag);
    }
    return item;
}

/* 0x00131190 */
void *EnbDebugCommandItemBase_Destroy(void *self_raw, s16 delete_flag) {
    EnbDebugWidgetBase *item = self_raw;

    if (item != NULL) {
        item->vtable = &kEnbDebugCommandItemBase_Vtable;
        item->vtable = &kEnbDebugMenuItem_Vtable;
        enb_free_in_debug_slot(item, delete_flag);
    }
    return item;
}

/* 0x00131240 */
void *EnbDebugMenuItem_Destroy(void *self_raw, s16 delete_flag) {
    EnbDebugWidgetBase *item = self_raw;

    if (item != NULL) {
        item->vtable = &kEnbDebugMenuItem_Vtable;
        enb_free_in_debug_slot(item, delete_flag);
    }
    return item;
}

/* 0x001312E0 */
void *EnbDebugToggleItem_Destroy(void *self_raw, s16 delete_flag) {
    EnbDebugToggleItem *item = self_raw;

    if (item != NULL) {
        item->vtable = &kEnbDebugToggleItem_Vtable;
        item->vtable->slot_10(item);
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(item);
        }
    }
    return item;
}

/* 0x00132800 */
void *EnbDebugGroupBase_Destroy(void *self_raw, s16 delete_flag) {
    EnbDebugWidgetBase *item = self_raw;

    if (item != NULL) {
        item->vtable = &kEnbDebugGroupBase_Vtable;
        item->vtable = &kEnbDebugMenuItem_Vtable;
        enb_free_in_debug_slot(item, delete_flag);
    }
    return item;
}

/* 0x001328B0 */
void *EnbPadSpriteCfg_BaseDestroy(void *self_raw, s16 delete_flag) {
    if (self_raw != NULL) {
        EnbPadSpriteCfg_Destroy(self_raw);
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(self_raw);
        }
    }
    return self_raw;
}

/* 0x001329E0 */
void *EnbDebugPanelLink_Destroy(void *self_raw, s16 delete_flag) {
    EnbDebugWidgetBase *item = self_raw;

    if (item != NULL) {
        const void *vt = kEnbFileManagerBase_Vtable;
        item->vtable = vt;
        vt = &kEnbMiBase_Vtable;
        item->vtable = vt;
        if (delete_flag > 0) {
            enb_ensure_memory_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, item);
        }
    }
    return item;
}

/* 0x00132A90 */
void *EnbDebugGsListDerived_Destroy(void *self_raw, s16 delete_flag) {
    EnbDebugGsRegList *list = self_raw;

    if (list != NULL) {
        list->vtable = kEnbDebugGsListDerived_Vtable;
        list->vtable = kEnbDebugGsListBase_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(list);
        }
    }
    return list;
}

/* 0x00132AF0 */
void *EnbDebugGsListBase_Destroy(void *self_raw, s16 delete_flag) {
    EnbDebugGsRegList *list = self_raw;

    if (list != NULL) {
        list->vtable = kEnbDebugGsListBase_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(list);
        }
    }
    return list;
}

/* 0x00132B40 */
void *EnbDebugSubPanel_Destroy(void *self_raw, s16 delete_flag) {
    EnbDebugPanel *panel = self_raw;

    if (panel != NULL) {
        const void *child_vt;

        panel->vtable = &kEnbDebugSubPanel_Vtable;
        panel->vtable->slot_20(panel);
        child_vt = kEnbDebugPanelChildSub_Vtable;
        panel->sub_widget.vtable = child_vt;
        child_vt = kEnbDebugPanelChildBase_Vtable;
        panel->sub_widget.vtable = child_vt;
        panel->vtable = &kEnbDebugCommandItemBase_Vtable;
        panel->vtable = &kEnbDebugMenuItem_Vtable;
        enb_free_in_debug_slot(panel, delete_flag);
    }
    return panel;
}

/* 0x00132C40 */
void *EnbDebugPanelBase_Destroy(void *self_raw, s16 delete_flag) {
    EnbDebugWidgetBase *panel = self_raw;

    if (panel != NULL) {
        const void *vt = kEnbDebugPanel_ExtVtable;
        panel->vtable = vt;
        panel->vtable = &kEnbDebugPanelBase_Vtable;
        panel->vtable = &kEnbDebugCommandItemBase_Vtable;
        panel->vtable = &kEnbDebugMenuItem_Vtable;
        enb_free_in_debug_slot(panel, delete_flag);
    }
    return panel;
}

/* 0x00133170 */
void *EnbPadDefaultSprite_Destroy(void *self_raw, s16 delete_flag) {
    EnbSpriteDrawConfig *cfg = self_raw;

    if (cfg != NULL) {
        cfg->vtable_address = kEnbPadDefaultSprite_Vtable;
        cfg->vtable_address = kEnbSpriteDrawConfig_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(cfg);
        }
    }
    return cfg;
}

/* 0x001331D0 */
EnbDebugGsSubPanel *EnbDebugGsReg_CreateScissorPanel(EnbDebugGsRegPanel *parent) {
    return enb_gs_create_subpanel(
        parent,
        0x48C,
        kEnbStr_SCISSOR,
        kEnbStr_SCISSOR_2,
        &kEnbDebugGsScissorPanel_Vtable
    );
}

/* 0x001332E0 */
void *EnbDebugGsPanel_Destroy(void *self_raw, s16 delete_flag) {
    EnbDebugPanel *panel = self_raw;

    if (panel != NULL) {
        const void *child_vt;

        panel->vtable = &kEnbDebugGsPanel_Vtable;
        panel->vtable = &kEnbDebugSubPanel_Vtable;
        panel->vtable->slot_20(panel);
        child_vt = kEnbDebugPanelChildSub_Vtable;
        panel->sub_widget.vtable = child_vt;
        child_vt = kEnbDebugPanelChildBase_Vtable;
        panel->sub_widget.vtable = child_vt;
        panel->vtable = &kEnbDebugCommandItemBase_Vtable;
        panel->vtable = &kEnbDebugMenuItem_Vtable;
        enb_free_in_debug_slot(panel, delete_flag);
    }
    return panel;
}

/* 0x001333F0 */
EnbDebugGsSubPanel *EnbDebugGsReg_CreateClampPanel(EnbDebugGsRegPanel *parent) {
    return enb_gs_create_subpanel(
        parent,
        0x488,
        kEnbStr_CLAMP,
        kEnbStr_CLAMP_2,
        &kEnbDebugGsClampPanel_Vtable
    );
}

/* 0x00133500 */
EnbDebugGsSubPanel *EnbDebugGsReg_CreateAlphaPanel(EnbDebugGsRegPanel *parent) {
    return enb_gs_create_subpanel(
        parent,
        0x484,
        kEnbStr_ALPHA,
        kEnbStr_ALPHA_2,
        &kEnbDebugGsAlphaPanel_Vtable
    );
}

/* 0x00133610 */
EnbDebugGsSubPanel *EnbDebugGsReg_CreateTestPanel(EnbDebugGsRegPanel *parent) {
    return enb_gs_create_subpanel(
        parent,
        0x484,
        kEnbStr_TEST,
        kEnbStr_TEST_2,
        &kEnbDebugGsTestPanel_Vtable
    );
}
