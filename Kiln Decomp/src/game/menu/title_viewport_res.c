#include <stdarg.h>
#include "menu/title_viewport_res.h"
#include "game_protos.h"
#include "globals.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

/* External callees not yet in game_protos.h */
extern void *EnbMenuPtrArray_GetSlotPtr(void *arr_raw, s32 index);
extern void EnbMenuTexEntry_BindSlot(void *widget_raw, void *tex_raw, void *meta_raw);

/* 0x00200070 */
void EnbTitleViewport_DispatchListPtmf(void *vp_raw, s32 ptmf_idx, void *arg) {
    EnbSceneResList *vp = vp_raw;
    void *ptmf_raw = kEnbRoData_Table_2352;
    EnbPtmf *ptmf_table = ptmf_raw;
    EnbPtmf *target_ptmf = &ptmf_table[ptmf_idx];
    s32 i;

    for (i = 0; i <= vp->max_res_slot_idx; i++) {
        void **slot = EnbPtrArray_IndexU32(vp->res_slots, i);
        if (*slot != NULL) {
            void **obj_slot = EnbPtrArray_IndexU32(vp->res_slots, i);
            CRT____ptmf_scall(*obj_slot, arg, target_ptmf);
        }
    }
}

/* 0x00200120 */
void EnbTitleViewport_StepUpdate(void *vp_raw, void *pad_input, f32 dt) {
    EnbSceneResList *vp = vp_raw;
    s32 i;

    for (i = 0; i <= vp->max_res_slot_idx; i++) {
        void **slot = EnbPtrArray_IndexU32(vp->res_slots, i);
        if (*slot != NULL) {
            void **obj_slot = EnbPtrArray_IndexU32(vp->res_slots, i);
            EnbTitleElemHeader *elem = *obj_slot;
            elem->vtable->step_res(elem, dt);
        }
    }

    for (i = 0; i < 8; i++) {
        void **slot = EnbTitleViewport_IndexPtrSlot(vp->child_slots, i);
        if (*slot != NULL) {
            void **panel_slot = EnbTitleViewport_IndexPtrSlot(vp->child_slots, i);
            EnbTitlePanelHeader *panel = *panel_slot;
            s32 is_active = (i == vp->active_panel_idx) ? 1 : 0;
            panel->vtable->step_panel(panel, pad_input, is_active, dt);
        }
    }
}

/* 0x00200230 */
void EnbTitleViewport_PollAndStep(void *vp_raw, f32 dt) {
    EnbSceneResList *vp = vp_raw;
    s32 i;

    EnbDebugInput_PollPad(vp->pad_state_510, vp->pad_state_510, dt);

    for (i = 0; i <= vp->max_res_slot_idx; i++) {
        void **slot = EnbPtrArray_IndexU32(vp->res_slots, i);
        if (*slot != NULL) {
            void **obj_slot = EnbPtrArray_IndexU32(vp->res_slots, i);
            EnbTitleElemHeader *elem = *obj_slot;
            elem->vtable->step_res(elem, dt);
        }
    }

    for (i = 0; i < 8; i++) {
        void **slot = EnbTitleViewport_IndexPtrSlot(vp->child_slots, i);
        if (*slot != NULL) {
            void **panel_slot = EnbTitleViewport_IndexPtrSlot(vp->child_slots, i);
            EnbTitlePanelHeader *panel = *panel_slot;
            s32 is_active = (i == vp->active_panel_idx) ? 1 : 0;
            panel->vtable->step_panel(panel, vp->pad_state_510, is_active, dt);
        }
    }
}

/* 0x00200330 */
void *EnbDrawViewport_Construct(void *vp) {
    EnbSceneResList *list = vp;

    CRT__memset(list->res_slots, 0, sizeof(list->res_slots));
    CRT__memset(list->child_slots, 0, sizeof(list->child_slots));
    CRT__memset(list->panel_data, 0, sizeof(list->panel_data));
    CRT__memset(list->widget_slots, 0, sizeof(list->widget_slots));
    list->state_2b4 = 0U;
    list->max_res_slot_idx = -1;
    list->active_panel_idx = -1;
    EnbDrawViewport_ProjInit(&list->proj_sub);
    CRT__memset(list->pad_state_510, 0, sizeof(list->pad_state_510));
    CRT__memset(list->pad_mid_524, 0, 0x10);
    list->proj_sub.mode_148 = list->proj_sub.mode_148;
    list->active_slot_548 = -1;
    gEnbCam_HudScreenLeft = 0;
    gEnbCam_HudScreenTop = 0;
    gEnbCam_HudScaleX = 1.0f;
    gEnbCam_HudScaleY = 1.0f;
    return vp;
}

/* 0x00200400 */
void EnbTitleViewport_AttachEntry(void *vp_raw, s32 slot_idx, void *entry_raw) {
    EnbSceneResList *vp = vp_raw;
    void **slot;
    EnbResEntryNode *entry;

    if (vp->max_res_slot_idx < slot_idx) {
        vp->max_res_slot_idx = slot_idx;
    }

    slot = EnbPtrArray_IndexU32(vp->res_slots, slot_idx);
    *slot = entry_raw;

    slot = EnbPtrArray_IndexU32(vp->res_slots, slot_idx);
    entry = *slot;
    entry->owner_vp = vp_raw;
}

/* 0x00200470 */
void EnbTitlePanel_RegisterWidget(void *panel_raw, s32 slot_idx, void *widget_raw) {
    EnbSceneResList *panel = panel_raw;
    void **slot = EnbMenuPtrArray_GetSlotPtr(panel->widget_slots, slot_idx);
    EnbTitleWidgetSlot *widget;

    *slot = widget_raw;
    slot = EnbMenuPtrArray_GetSlotPtr(panel->widget_slots, slot_idx);
    widget = *slot;
    widget->active_flag = 1U;
}

/* 0x002004D0 */
void EnbTitlePanel_BindChild(void *panel_raw, s32 slot_idx, void *child_raw) {
    EnbSceneResList *panel = panel_raw;
    EnbTitleWidgetSlot *child = child_raw;
    void **slot;

    child->parent_panel = panel_raw;
    slot = EnbTitleViewport_IndexPtrSlot(panel->child_slots, slot_idx);
    *slot = child_raw;
}

/* 0x00200500 */
void EnbSceneResList_Cleanup(void *list_raw) {
    EnbSceneResList *list = list_raw;

    if (list->res_array.owned != 0U) {
        CRT____destroy_new_array3(
            list->res_array.items,
            EnbGhostRegionEntryA_Destroy,
            EnbMi3Obj_DeleteThunk,
            0);
        list->res_array.owned = 0U;
    }

    list->res_array.items = NULL;
    list->res_array.count = 0;
    EnbDrawViewport_ProjCleanup(&list->proj_sub);
    EnbTextureBank_Clear(&list->tex_bank);
    EnbOwnedMemBuf_Clear(&list->dir_buf);
    EnbDrawViewport_Construct(list_raw);
}

/* 0x00200570 */
void EnbSceneResList_LoadFromPath(void *list_raw, const char *path, s32 mode) {
    EnbSceneResList *list = list_raw;
    const void *alloc_tag_raw = kEnbRoData_Table_2349;
    const char *alloc_tag = alloc_tag_raw;
    s32 i;
    s32 count;

    if (EnbSceneResList_LoadFile(list_raw, path, mode) == 0) {
        return;
    }

    EnbSceneResList_AllocEntries(&list->res_array, list->dir_hdr->entry_count, alloc_tag);
    count = list->dir_hdr->entry_count;
    for (i = 0; i < count; i++) {
        u8 *descs_bytes = list->item_descs_ptr;
        void *desc_raw = descs_bytes + (size_t)i * 0x40U;
        EnbResDirItemDesc *desc = desc_raw;
        u8 *meta_bytes = list->meta_ptr;
        void *meta_entry = meta_bytes + (size_t)desc->tex_meta_idx * 0x30U;
        EnbResEntryNode *node = &list->res_array.items[i];
        EnbResMetaInner *inner;
        s32 slot_id;
        void **slot;
        EnbResEntryNode *bound;

        EnbMenuTexEntry_BindSlot(node, meta_entry, desc_raw);

        inner = node->tex_entry;
        slot_id = inner->slot_id;
        if (list->max_res_slot_idx < slot_id) {
            list->max_res_slot_idx = slot_id;
        }

        slot = EnbPtrArray_IndexU32(list->res_slots, slot_id);
        *slot = node;
        slot = EnbPtrArray_IndexU32(list->res_slots, slot_id);
        bound = *slot;
        bound->owner_vp = list_raw;
    }
}

/* 0x002006A0 */
s32 EnbSceneResList_AllocEntries(void *arr_raw, s32 count, const char *fmt, ...) {
    EnbResArray *arr = arr_raw;
    char tag_buf[32];
    va_list ap;
    s32 alloc_bytes;
    void *raw_mem;

    if (arr->owned != 0U) {
        CRT____destroy_new_array3(arr->items, EnbGhostRegionEntryA_Destroy, EnbMi3Obj_DeleteThunk, 0);
        arr->owned = 0U;
    }

    arr->items = NULL;
    arr->count = 0;

    if (count > 0) {
        CRT__strncpy(tag_buf, kEnbStr_Empty, 0x1F);
        tag_buf[0x1F] = '\0';

        if (fmt != NULL) {
            va_start(ap, fmt);
            SCE__vsnprintf(tag_buf, 0x20, fmt, ap);
            va_end(ap);
            tag_buf[0x1F] = '\0';
        } else {
            tag_buf[0] = '\0';
        }

        if (gEnbMemoryArena_Initialized == 0U) {
            EnbMemoryArena_Construct(&gEnbMemoryArena);
            Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, gEnbBss_Buffer_456);
            gEnbMemoryArena_Initialized = 1U;
        }

        alloc_bytes = count * 0x78 + 0x10;
        raw_mem = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, alloc_bytes, tag_buf);
        arr->items = CRT____construct_new_array(
            raw_mem,
            EnbTitleRegionSlot_ResetVtables,
            EnbGhostRegionEntryA_Destroy,
            0x78,
            count);
        arr->count = count;
        arr->owned = 1U;
    }

    return (arr->items != NULL) ? 1 : 0;
}

/* 0x00200880 */
void EnbSceneResList_BindSlotTex(void *list_raw, void *vp_raw, u32 entry_idx) {
    EnbSceneResList *list = list_raw;
    void *bank_ptr = &list->tex_bank;
    EnbSceneResourceEntry *entry = EnbSceneResourceDatabase_GetEntry(bank_ptr, entry_idx);

    if (entry != NULL) {
        void *entry_raw = entry;
        EnbDrawViewport_UploadAndBindTex(vp_raw, entry_raw);
    }
}

/* 0x002008C0 */
void *EnbSceneResList_FindTexByStem(void *list_raw, const char *stem) {
    EnbSceneResList *list = list_raw;
    void *bank_ptr = &list->tex_bank;

    return EnbSceneResourceDatabase_FindByStem(bank_ptr, stem, NULL);
}

/* 0x002008D0 */
s32 EnbSceneResList_RegisterTexFile(void *list_raw, const char *path) {
    EnbSceneResList *list = list_raw;

    return EnbTextureBank_RegisterFile(&list->tex_bank, path);
}

/* 0x002008E0 */
s32 EnbSceneResList_LoadFile(void *list_raw, const char *path, s32 vram_slots) {
    EnbSceneResList *list = list_raw;
    EnbFileSystemObj *fs = *gEnbFileSystem_ActivePtr;
    void *prompt_flag_raw = kEnbRoData_Table_748;
    u8 *prompt_flag = prompt_flag_raw;
    s32 loaded;
    s32 tbp_bytes;
    s32 tbp_page;
    s32 bank_cap;
    s32 i;
    char path_buf[256];

    loaded = fs->vtable->load_file(fs, &list->dir_buf, path, 1);
    if ((loaded & 0xFF) == 0) {
        if (*prompt_flag != 0U) {
            const void *msg_raw = kEnbRoData_Table_2350;
            const char *msg = msg_raw;
            *prompt_flag = (u8)EnbDebug_AssertPrompt(kEnbStr_EN3_MenuSystem_cpp, 0x59, msg, path);
        }
        return 0;
    }

    list->dir_hdr = list->dir_buf.data;
    {
        u8 *hdr_bytes = list->dir_buf.data;
        const void *names_raw = hdr_bytes + list->dir_hdr->name_table_offset;
        list->item_descs_ptr = hdr_bytes + list->dir_hdr->tex_table_offset;
        list->meta_ptr = hdr_bytes + list->dir_hdr->meta_table_offset;
        list->tex_names_ptr = names_raw;
    }

    bank_cap = (vram_slots != 0) ? vram_slots : list->dir_hdr->tex_count;
    tbp_bytes = (s32)EnbGs_CalcDepthBufferSize(512U, 448U, 0x3AU);
    tbp_bytes += (s32)(EnbGs_CalcColorBufferSize(512U, 448U, 0U) * 2U);
    tbp_bytes += EnbGsTex_CalcImageBytes(1024, 1024, 0x14);
    tbp_bytes += EnbGsTex_CalcClutBytes(0x14, 0);
    tbp_page = (tbp_bytes + 0xFF) / 256;

    EnbTextureVramAlloc_FillTbpWords(list->tex_bank.vram_tbp_words, tbp_page);
    EnbTextureBank_ResetAndAlloc(&list->tex_bank, bank_cap);

    for (i = 0; i < list->dir_hdr->tex_count; i++) {
        const char *name = list->tex_names_ptr + (size_t)i * 0x20U;
        EnbPathStatic_Format(path_buf, 1, name);
        EnbTextureBank_RegisterFile(&list->tex_bank, path_buf);
    }

    return 1;
}

/* 0x00200AC0 */
void EnbGhostWorldNodeBase_Clear(void *node) {
    EnbGhostWorldNodeBase *base = node;

    base->dir_hdr_ptr = 0;
    base->item_descs_ptr = 0;
    base->meta_table_ptr = 0;
    base->tex_names_ptr = 0;
    base->res_table_word = 0;
    base->aux_state_a = 0;
    base->aux_state_b = 0;
}

/* 0x00200AE0 */
void EnbSceneResHeader_ResetBuf(void *buf_raw) {
    EnbOwnedMemBuf_Clear(buf_raw);
}

/* 0x00200AF0 */
void *EnbSceneResList_GetSubVecItem(void *obj_raw, s32 idx) {
    u8 *bytes = obj_raw;

    return EnbTitleViewport_IndexVec4Entry(bytes + 0x10, idx);
}

/* 0x00200B00 */
void EnbSceneResList_CopyVecItemZ(void *out_raw, void *obj_raw, s32 idx) {
    u8 *bytes = obj_raw;
    u32 *out_w = out_raw;
    const u32 *item = EnbTitleViewport_IndexVec4Entry(bytes + 0x10, idx);

    *out_w = item[3];
}

/* 0x00200B40 */
s32 EnbSceneResList_LoadPackedBuf(void *buf_raw, const char *path) {
    EnbResPackedBuf *packed = buf_raw;
    EnbFileSystemObj *fs = *gEnbFileSystem_ActivePtr;
    s32 ok;
    ok = fs->vtable->load_file(fs, &packed->buf, path, 1);
    if ((ok & 0xFF) == 0) {
        return 0;
    }

    packed->data_ptr = packed->buf.data;
    packed->entry_count = packed->buf.size >> 4;
    return 1;
}

/* 0x00200BB0 */
void EnbTitleViewport_SetActiveSlotPtr(void *vp_raw, const s32 *slot_ptr) {
    EnbSceneResList *vp = vp_raw;

    vp->active_panel_idx = *slot_ptr;
}

/* 0x00200BC0 */
void *EnbTitleViewport_IndexVec4Entry(void *vec_hdr_raw, s32 idx) {
    void **base_ptr = vec_hdr_raw;
    u8 *base = *base_ptr;

    return base + ((s32)((u32)idx << 4));
}

/* 0x00200BD0 */
void *EnbTitleViewport_IndexPtrSlot(void *slots_raw, s32 idx) {
    u8 *base = slots_raw;

    return base + ((s32)((u32)idx << 2));
}

/* 0x00200BE0 */
void EnbDrawViewport_ProjCleanup(void *sub_raw) {
    EnbMenuProjSub *sub = sub_raw;
    void *gp41_raw = gEnbGp_State_41;
    const f32 *vec_src = gp41_raw;

    CRT__memset(sub->state_block, 0, 0x100);
    sub->cur_time = 0.0f;
    sub->duration = 0.0f;
    sub->target_obj = NULL;
    sub->vec_13c[0] = vec_src[0];
    sub->vec_13c[1] = vec_src[1];
    sub->vec_13c[2] = vec_src[2];
    sub->mode_148 = 0;

    if (sub->owned != 0U) {
        CRT____destroy_new_array3(sub->items, EnbGhostRegionEntryB_Destroy, EnbMi3Obj_DeleteThunk, 0);
        sub->owned = 0U;
    }

    sub->items = NULL;
    sub->item_count = 0U;
    EnbOwnedMemBuf_Clear(&sub->mem_buf);
    sub->mem_buf.vtable = NULL;
    sub->reserved_28 = 0U;
    sub->reserved_2c = 0U;
    sub->reserved_04 = 0U;
    sub->reserved_08 = 0U;
}

/* 0x00200C90 */
void EnbDrawViewport_ProjInit(void *sub) {
    EnbMenuProjSub *proj = sub;
    void *gp41_raw = gEnbGp_State_41;
    const f32 *vec_src = gp41_raw;

    CRT__memset(proj->state_block, 0, 0x100);
    proj->cur_time = 0.0f;
    proj->duration = 0.0f;
    proj->target_obj = NULL;
    proj->vec_13c[0] = vec_src[0];
    proj->vec_13c[1] = vec_src[1];
    proj->vec_13c[2] = vec_src[2];
    proj->mode_148 = 0;
}

/* 0x00200CF0 */
void EnbDrawViewport_Noop(void *obj) {
    (void)obj;
}
