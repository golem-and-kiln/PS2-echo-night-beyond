#include "menu/gs_reg_debug_panels.h"
#include "game_protos.h"
#include "globals.h"
#include "sdk/ee_sdk.h"

static void enb_gs_panel_ensure_arena_init(void) {
    if (!gEnbMemoryArena_Initialized) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbBss_Buffer_303);
        gEnbMemoryArena_Initialized = 1U;
    }
}

void *EnbDebugGsRegPanel_Destroy(void *self_raw, s16 delete_flag) {
    EnbDebugGsRegPanel *panel = self_raw;
    EnbDebugPanelView *view = self_raw;

    if (self_raw == NULL) {
        return NULL;
    }

    panel->vtable = &kEnbDebugGsRegPanel_Vtable;
    {
        const void *vt_list_sub = kEnbDebugGsListDerived_Vtable;
        const void *vt_list_base = kEnbDebugGsListBase_Vtable;
        panel->subpanel_list.vtable = vt_list_sub;
        panel->subpanel_list.vtable = vt_list_base;
    }

    panel->vtable = &kEnbDebugSubPanel_Vtable;
    panel->vtable->slot_20(panel);

    {
        const void *vt_child_sub = kEnbDebugPanelChildSub_Vtable;
        const void *vt_child_base = kEnbDebugPanelChildBase_Vtable;
        view->children.vtable = vt_child_sub;
        view->children.vtable = vt_child_base;
    }

    panel->vtable = &kEnbDebugCommandItemBase_Vtable;
    panel->vtable = &kEnbDebugMenuItem_Vtable;

    if (delete_flag > 0) {
        enb_gs_panel_ensure_arena_init();
        EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 3U, self_raw);
    }
    return self_raw;
}

void EnbDebugGsRegPanel_RemoveChild(EnbDebugGsRegPanel *panel, void *target_raw) {
    s32 i;
    s32 count = panel->subpanel_list.count;
    void **items = panel->subpanel_list.items;

    for (i = 0; i < count; i++) {
        if (items[i] == target_raw) {
            EnbDebugGsSubPanelList_EraseAt(&panel->subpanel_list, i);
            break;
        }
    }
    EnbDebugPanel_RemoveChild(panel, target_raw);
}

s32 EnbDebug_DrawSceneOverlay(void *debug_state, void *render_ctx) {
    EnbDebugGsRegPanel *panel = debug_state;
    s32 i;

    for (i = 0; i < panel->subpanel_list.count; i++) {
        void *item_raw = panel->subpanel_list.items[i];
        EnbDebugGsSubPanelEntry *entry = item_raw;

        if (entry->draw_mode == 0) {
            entry->vtable->slot_34(entry, render_ctx);
        } else if (entry->draw_mode == 1) {
            entry->vtable->slot_38(entry, render_ctx);
        }
    }
    return 0;
}

static void enb_gs_scissor_apply_rect(const EnbDebugGsScissorPanel *panel, EnbDrawViewport *viewport) {
    EnbRect4i rect;

    rect.x0 = panel->x;
    rect.y0 = panel->y;
    rect.x1 = panel->x + panel->width;
    rect.y1 = panel->y + panel->height;
    EnbDrawViewport_SetScissorRect(viewport, &rect);
}

void EnbDebugGsScissorPanel_ApplyDraw(EnbDebugGsScissorPanel *panel, EnbDrawViewport *viewport) {
    enb_gs_scissor_apply_rect(panel, viewport);
}

void EnbDebugGsScissorPanel_ApplyPreview(EnbDebugGsScissorPanel *panel, EnbDrawViewport *viewport) {
    enb_gs_scissor_apply_rect(panel, viewport);
}

void EnbDebugGsScissorPanel_Init(void *panel_raw) {
    EnbDebugGsScissorPanel *panel = panel_raw;

    panel->x = 0;
    panel->y = 0;
    panel->width = 0x200;
    panel->height = 0x1C0;
}

void EnbDebugGsScissorPanel_BuildTweaker(EnbDebugGsScissorPanel *panel) {
    static const s32 min_vals[4] = { 0, 0, 1, 1 };
    static const s32 max_vals[4] = { 0x1FF, 0x1BF, 0x200, 0x1C0 };
    const u32 *label_tables[4] = {
        kEnbRoData_Table_2064,
        kEnbRoData_Table_2065,
        kEnbRoData_Table_2066,
        kEnbRoData_Table_2067,
    };
    s32 *targets[4];
    s32 i;

    targets[0] = &panel->x;
    targets[1] = &panel->y;
    targets[2] = &panel->width;
    targets[3] = &panel->height;

    for (i = 0; i < 4; i++) {
        void *item;
        const void *fmt_raw;
        const char *fmt;

        enb_gs_panel_ensure_arena_init();
        item = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x68, kEnbStr_Tweaker_3);
        if (item != NULL) {
            fmt_raw = label_tables[i];
            fmt = fmt_raw;
            EnbTweakerIntItem_Init(item, fmt, targets[i], min_vals[i], max_vals[i], 1, 0);
        }
        panel->vtable->add_child(panel, item, 1);
    }
}
