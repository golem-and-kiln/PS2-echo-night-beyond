/* Debug menu panels, folder nodes, child lists, and breadcrumb rendering. */

#include <stdarg.h>

#include "common.h"
#include "types/all_types.h"
#include "globals.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

#include "game_protos.h"
#include "menu/tweaker_panels.h"

static void enb_ensure_echo3_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, &gEnbEcho3_MemoryArenaAtexitNode);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void enb_ensure_panel_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, &gEnbDebugPanel_ArenaAtexitNode);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void enb_init_panel_label_empty(char *label_dst) {
    if (kEnbStr_EmptyDebugLabel[0] != '\0') {
        CRT__strncpy(label_dst, kEnbStr_EmptyDebugLabel, 0x3F);
        *EnbStr_OffsetPtr(label_dst, 0x3F) = '\0';
    } else {
        *EnbStr_OffsetPtr(label_dst, 0) = '\0';
    }
}

static void enb_init_subpanel_fields(EnbDebugPanelView *view) {
    const void *base_vt = &kEnbDebugPanelChildBase_Vtable;
    const void *sub_vt = &kEnbDebugPanelChildSub_Vtable;

    view->vtable.widget = &kEnbDebugMenuItem_Vtable;
    view->vtable.widget = &kEnbDebugCommandItemBase_Vtable;
    view->visible_flag = 0U;
    view->parent_node = NULL;
    view->prev_node = NULL;
    view->next_node = NULL;
    view->vtable.widget = &kEnbDebugSubPanel_Vtable;
    enb_init_panel_label_empty(view->label);
    view->children.vtable = base_vt;
    view->children.items = view->children.inline_items;
    view->children.count = 0;
    view->children.capacity = 0x100;
    view->children.vtable = sub_vt;
    view->selected_index = -1;
}

static void enb_build_debug_alloc_tag(EnbName32 *tag_out, const char *prefix, const char *fmt) {
    const char *scan = fmt;

    EnbName32_FormatArg(tag_out, prefix);
    while (*scan != '\0' && *scan != '%') {
        s32 ch = *scan;
        s32 cur_len = (s32)strlen(tag_out->text);

        if (cur_len + 1 < 0x20) {
            char *slot = Crt_InternalHelper_091(tag_out->text, cur_len);
            char *nul = Crt_InternalHelper_091(tag_out->text, cur_len + 1);

            *slot = (char)ch;
            *nul = '\0';
        }
        scan++;
    }
}

static void enb_clear_children_list(EnbDebugPanelView *view) {
    s32 i;

    for (i = 0; i < view->children.count; i++) {
        EnbDebugPanelView *child = view->children.items[i];

        if (child != NULL && child->visible_flag != 0U) {
            child->vtable.widget->destroy(child, 1);
        }
    }
    view->children.count = 0;
    view->selected_index = -1;
}

static void enb_print_separator(void *print_sys) {
    u32 select_rgba = 0U;
    u32 normal_rgba = 0U;

    EnbWordValue_Assign(&select_rgba, &gEnbDebugMenu_SelectTextRgba);
    EnbDrawColor_SetRgba(print_sys, &select_rgba);
    EnbPrintSystem_Printf(print_sys, kEnbStr_DoubleDash);
    EnbWordValue_Assign(&normal_rgba, &gEnbDebugMenu_NormalTextRgba);
    EnbDrawColor_SetRgba(print_sys, &normal_rgba);
}

/* 0x00138060 */
void *EnbDebugPanelLink_BaseDestroy(void *self_raw, s16 delete_flag) {
    EnbDebugWidgetBase *node = self_raw;

    if (node != NULL) {
        node->vtable = &kEnbDebugPanelBase_Vtable;
        node->vtable = &kEnbDebugCommandItemBase_Vtable;
        node->vtable = &kEnbDebugMenuItem_Vtable;
        if (delete_flag > 0) {
            enb_ensure_echo3_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 3U, node);
        }
    }
    return node;
}

/* 0x001392A0 */
void *EnbDebugPanel_Destroy(void *self_raw, s16 delete_flag) {
    EnbDebugPanelView *view = self_raw;

    if (view != NULL) {
        const void *sub_vt = &kEnbDebugPanelChildSub_Vtable;
        const void *base_vt = &kEnbDebugPanelChildBase_Vtable;

        view->vtable.widget = &kEnbDebugPanel_Vtable;
        view->vtable.widget = &kEnbDebugSubPanel_Vtable;
        view->vtable.widget->slot_20(view);
        view->children.vtable = sub_vt;
        view->children.vtable = base_vt;
        view->vtable.widget = &kEnbDebugCommandItemBase_Vtable;
        view->vtable.widget = &kEnbDebugMenuItem_Vtable;
        if (delete_flag > 0) {
            enb_ensure_panel_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 3U, view);
        }
    }
    return view;
}

/* 0x00139760 */
void EnbDebugPanel_Draw(void *panel_raw, void *draw_ctx) {
    EnbDebugPanelView *view = panel_raw;

    if (view->active_panel == view) {
        EnbDebugPanel_RenderItems(view, draw_ctx);
    } else {
        view->active_panel->vtable.dispatch->draw(view->active_panel, draw_ctx);
    }
}

/* 0x001397B0 */
void EnbDebugPanel_UpdateInput(void *panel_raw, void *root_panel, void *input_raw) {
    EnbDebugPanelView *view = panel_raw;

    if (view->active_panel == view) {
        EnbDebugPanel_HandleInput(view, root_panel, input_raw);
    } else {
        view->active_panel->vtable.dispatch->handle_input(view->active_panel, root_panel, input_raw);
    }
}

/* 0x001397F0 */
void EnbDebugPanel_SelectAndRemove(void *panel_raw, void *target_raw) {
    EnbDebugPanelView *view = panel_raw;

    if (view->active_panel != target_raw) {
        if (EnbDebugWidget_HasAncestor(view->active_panel, target_raw) == 0) {
            view->active_panel = view;
        }
    }
    EnbDebugPanel_RemoveChild(view, target_raw);
}

/* 0x00139850 */
void EnbDebugPanel_ClearChildren(void *panel_raw) {
    EnbDebugPanelView *view = panel_raw;

    view->active_panel = view;
    enb_clear_children_list(view);
}

/* 0x001398F0 */
EnbDebugPanel *EnbDebugPanel_Construct(EnbDebugPanel *panel) {
    void *raw = panel;
    EnbDebugPanelView *view = raw;

    enb_init_subpanel_fields(view);
    EnbDebugPanel_SetTitle(view, kEnbStr_Text_12);
    view->vtable.widget = &kEnbDebugPanel_Vtable;
    view->active_panel = view;
    view->active_flag = 0U;
    return panel;
}

/* 0x001399E0 */
void EnbDebugTree_Print(const void *node_raw, void *print_sys) {
    const EnbDebugPanelView *node = node_raw;
    const EnbDebugPanelView *parent = node->parent_node;

    if (parent != NULL) {
        const EnbDebugPanelView *grandparent = parent->parent_node;

        if (grandparent != NULL) {
            const EnbDebugPanelView *greatgrandparent = grandparent->parent_node;

            if (greatgrandparent != NULL) {
                void *ancestor = EnbDebugNode_GetParent(greatgrandparent);

                if (ancestor != NULL) {
                    EnbDebugTree_Print(ancestor, print_sys);
                    enb_print_separator(print_sys);
                }
                EnbPrintSystem_Printf(print_sys, EnbDebugWidget_GetLabel(greatgrandparent));
                enb_print_separator(print_sys);
            }
            EnbPrintSystem_Printf(print_sys, EnbDebugNode_IdentityAlt(grandparent->label));
            enb_print_separator(print_sys);
        }
        EnbPrintSystem_Printf(print_sys, EnbDebugNode_Identity(parent->label));
        enb_print_separator(print_sys);
    }
    EnbPrintSystem_Printf(print_sys, node->label);
}

/* 0x00139BC0 */
const char *EnbDebugNode_Identity(const char *str) {
    return str;
}

/* 0x00139BD0 */
const char *EnbDebugNode_IdentityAlt(const char *str) {
    return str;
}

/* 0x00139BE0 */
const char *EnbDebugWidget_GetLabel(const void *node_raw) {
    const EnbDebugPanelView *node = node_raw;
    return node->label;
}

/* 0x00139C00 */
void *EnbDebugNode_GetParent(const void *node_raw) {
    const EnbDebugPanelView *node = node_raw;
    return node->parent_node;
}

/* 0x00139C10 */
s32 EnbDebugPanel_AssignActive(void *self_raw, void *target_raw) {
    const EnbDebugPanelView *view = self_raw;
    EnbDebugPanelView *target = target_raw;

    if (view->parent_node == NULL) {
        return 0;
    }
    target->active_panel = view->parent_node;
    return 1;
}

/* 0x00139C40 */
s32 EnbDebugPanel_AssignSelf(void *self_raw, void *target_raw) {
    EnbDebugPanelView *target = target_raw;

    target->active_panel = self_raw;
    return 1;
}

/* 0x00139C50 */
void EnbDebugPanel_RenderItems(void *panel_raw, void *draw_ctx) {
    EnbDebugPanelView *view = panel_raw;
    EnbDebugDrawCtx *ctx = draw_ctx;
    void *print_sys = gEnbPrint_SystemPtr;
    u32 color;
    s32 i;

    if (ctx->root_panel->active_panel == view) {
        EnbDebugTree_Print(view, print_sys);
        for (i = 0; i < view->children.count; i++) {
            EnbDebugPanelView *child = view->children.items[i];

            color = (i == view->selected_index) ? gEnbDebugMenu_SelectTextRgba : gEnbDebugMenu_NormalTextRgba;
            EnbDrawColor_SetRgba(print_sys, &color);
            child->vtable.dispatch->draw(child, ctx);
        }
    } else {
        EnbDebugPanel_DrawLine(ctx, kEnbStr_s, view->label);
    }

    color = gEnbDebugMenu_NormalTextRgba;
    EnbDrawColor_SetRgba(print_sys, &color);
}

/* 0x00139D60 */
s32 EnbDebugPanel_HandleInput(void *panel_raw, void *root_panel, void *input_raw) {
    EnbDebugPanelView *view = panel_raw;
    EnbDebugPanelView *root = root_panel;
    const EnbDebugInputState *input = input_raw;
    EnbDebugPanelView *selected_child = NULL;
    s32 max_idx;

    if (root->active_panel != view) {
        return 0;
    }

    if ((input->repeat_buttons & 0xA0U) == 0U) {
        s32 step = ((input->repeat_buttons & 0x400U) != 0U) ? 10 : 1;

        if ((input->pressed_buttons & 0x10U) != 0U) {
            view->selected_index -= step;
        }
        if ((input->pressed_buttons & 0x40U) != 0U) {
            view->selected_index += step;
        }
    }

    max_idx = view->children.count - 1;
    view->selected_index = *EnbMath_ClampS32Ptr(&kEnbDebugPanel_ClampMinZero, &view->selected_index, &max_idx);

    if ((u32)view->selected_index < (u32)view->children.count) {
        selected_child = view->children.items[view->selected_index];
    }

    if ((input->pressed_buttons & 0x2000U) != 0U) {
        return view->vtable.dispatch->back_action(view, root, input_raw);
    }
    if ((input->alt_buttons & 0x4000U) != 0U) {
        if (selected_child != NULL) {
            return selected_child->vtable.dispatch->confirm_action(selected_child, root, input_raw);
        }
        return 0;
    }
    if (selected_child != NULL) {
        return selected_child->vtable.dispatch->handle_input(selected_child, root, input_raw);
    }
    return 0;
}

/* 0x00139EF0 */
void EnbDebugPanel_RemoveChild(void *panel_raw, void *target_raw) {
    EnbDebugPanelView *view = panel_raw;
    EnbDebugPanelView *target = target_raw;
    s32 i;

    for (i = 0; i < view->children.count; i++) {
        EnbDebugPanelView *child = view->children.items[i];

        if (child == target) {
            target->parent_node = NULL;
            if (target->visible_flag != 0U && target != NULL) {
                target->vtable.widget->destroy(target, 1);
            }
            EnbDebugWidgetList_RemoveAt(&view->children, i);
            if (view->selected_index == i && view->selected_index >= view->children.count) {
                view->selected_index = view->children.count - 1;
            }
            break;
        }
        child->vtable.dispatch->remove_child(child, target);
    }
}

/* 0x00139FF0 */
void EnbDebugPanel_AddChild(void *panel_raw, void *child_raw, s32 visible) {
    EnbDebugPanelView *view = panel_raw;
    EnbDebugPanelView *child = child_raw;

    child->visible_flag = (u8)visible;
    view->vtable.widget->attach_subpanel(view, child);
}

/* 0x0013A010 */
void EnbDebugPanel_AttachSubPanel(void *panel_raw, void *subpanel_raw) {
    EnbDebugPanelView *view = panel_raw;
    EnbDebugPanelView *subpanel = subpanel_raw;

    if (subpanel->parent_node != NULL) {
        subpanel->parent_node->vtable.dispatch->remove_child(subpanel->parent_node, subpanel);
    }
    subpanel->parent_node = view;

    if (view->children.count < view->children.capacity) {
        view->children.items[view->children.count] = subpanel;
        view->children.count++;
    }
    if (view->selected_index < 0) {
        view->selected_index = 0;
    }
}

/* 0x0013A0B0 */
EnbDebugPanel *EnbDebugPanel_AddSubPanel(EnbDebugPanel *parent, const char *title) {
    void *parent_raw = parent;
    EnbDebugPanelView *parent_view = parent_raw;
    EnbDebugPanelView *subpanel = EnbVramViewer_Create();
    void *ret = subpanel;

    if (title != NULL) {
        CRT__strncpy(subpanel->label, title, 0x3F);
        *EnbStr_OffsetPtr(subpanel->label, 0x3F) = '\0';
    } else {
        *EnbStr_OffsetPtr(subpanel->label, 0) = '\0';
    }
    parent_view->vtable.widget->add_child(parent_view, subpanel, 1);
    return ret;
}

/* 0x0013A180 */
void *EnbTweakerFolder_Create(void *parent_folder, const char *fmt, ...) {
    EnbDebugPanelView *parent_view = parent_folder;
    EnbName32 tag_name;
    EnbDebugPanelView *folder;
    va_list args;

    enb_build_debug_alloc_tag(&tag_name, kEnbStr_DbNode, fmt);
    enb_ensure_panel_arena();
    folder = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x468, tag_name.text);
    if (folder != NULL) {
        enb_init_subpanel_fields(folder);
        EnbDebugPanel_SetTitle(folder, kEnbStr_Text_12);
    }

    va_start(args, fmt);
    if (fmt != NULL) {
        SCE__vsnprintf(folder->label, 0x40, fmt, args);
        *EnbStr_OffsetPtr(folder->label, 0x3F) = '\0';
    } else {
        *EnbStr_OffsetPtr(folder->label, 0) = '\0';
    }
    va_end(args);

    parent_view->vtable.widget->add_child(parent_view, folder, 1);
    return folder;
}

/* 0x0013A3F0 */
void EnbTweakerFolder_AddSeparator(EnbTweakerFolder *folder, const char *fmt, ...) {
    void *folder_raw = folder;
    EnbDebugPanelView *folder_view = folder_raw;
    EnbName32 tag_name;
    EnbDebugWidgetBase *item;
    va_list args;

    enb_build_debug_alloc_tag(&tag_name, kEnbStr_DbLabel, fmt);
    enb_ensure_panel_arena();
    item = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3U, 0x54, tag_name.text);
    if (item != NULL) {
        item->vtable = &kEnbDebugMenuItem_Vtable;
        item->vtable = &kEnbDebugCommandItemBase_Vtable;
        item->visible_flag = 0U;
        item->parent_node = 0;
        item->prev_node = 0;
        item->next_node = 0;
        item->vtable = &kEnbDebugCommandBase_Vtable;
        enb_init_panel_label_empty(item->label);
    }

    va_start(args, fmt);
    if (fmt != NULL) {
        SCE__vsnprintf(item->label, 0x40, fmt, args);
        *EnbStr_OffsetPtr(item->label, 0x3F) = '\0';
    } else {
        *EnbStr_OffsetPtr(item->label, 0) = '\0';
    }
    va_end(args);

    folder_view->vtable.widget->add_child(folder_view, item, 1);
}

/* 0x0013A610 */
s32 EnbDebugPanel_SetTitle(void *panel_raw, const char *fmt, ...) {
    EnbDebugPanelView *view = panel_raw;
    va_list args;

    va_start(args, fmt);
    if (fmt != NULL) {
        SCE__vsnprintf(view->label, 0x40, fmt, args);
        *EnbStr_OffsetPtr(view->label, 0x3F) = '\0';
    } else {
        *EnbStr_OffsetPtr(view->label, 0) = '\0';
    }
    va_end(args);
    return 0;
}

/* 0x0013A6B0 */
void EnbDebugSubPanel_Slot20(void *panel_raw) {
    EnbDebugPanelView *view = panel_raw;
    enb_clear_children_list(view);
}

/* 0x0013A750 */
void *EnbDebugPanel_ConstructFormatted(void *panel_raw, const char *fmt, ...) {
    EnbDebugPanelView *view = panel_raw;
    va_list args;

    enb_init_subpanel_fields(view);
    va_start(args, fmt);
    if (fmt != NULL) {
        SCE__vsnprintf(view->label, 0x40, fmt, args);
        *EnbStr_OffsetPtr(view->label, 0x3F) = '\0';
    } else {
        *EnbStr_OffsetPtr(view->label, 0) = '\0';
    }
    va_end(args);
    return view;
}

/* 0x0013A8A0 */
EnbDebugGsRegPanel *EnbDebugGsRegPanel_Construct(EnbDebugGsRegPanel *panel) {
    void *raw = panel;
    EnbDebugPanelView *view = raw;

    enb_init_subpanel_fields(view);
    EnbDebugPanel_SetTitle(view, kEnbStr_Text_12);
    return panel;
}
