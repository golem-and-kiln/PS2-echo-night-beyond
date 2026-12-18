/* Ghost render group constructor, VMD controller setup, and render node destructors. */

#include <stdarg.h>

#include "render/ghost_render_group.h"
#include "game_protos.h"
#include "globals.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

static void enb_ghost_render_ensure_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, &gEnbWorld_ArenaAtexitNode);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void enb_init_owned_buf_null(EnbOwnedMemBuf *buf) {
    const void *vt_cursor = kEnbSceneLinkCursor_Vtable;
    const void *vt_base = kEnbPrintOwnedBufBase_Vtable;
    const void *vt_sub = kEnbPrintOwnedBufSub_Vtable;

    buf->vtable = vt_cursor;
    buf->data = NULL;
    buf->size = 0U;
    buf->owned = 0U;
    buf->vtable = vt_base;
    buf->vtable = vt_sub;
}

static void *enb_vmd_ctrl_construct(void *ctrl_raw, const void *final_vt) {
    EnbVmdCtrlObject *ctrl = ctrl_raw;
    const void *vt_mi_base = &kEnbMiBase_Vtable;
    const void *vt_temp = kEnbVmdTempObject_Vtable;

    ctrl->vtable = vt_mi_base;
    ctrl->vtable = vt_temp;
    ctrl->packet_cursor.base_ptr = NULL;
    ctrl->packet_cursor.write_ptr = NULL;
    ctrl->packet_cursor.limit_ptr = NULL;
    ctrl->packet_cursor.owned = 0U;
    ctrl->bone_matrices = NULL;
    ctrl->bone_count = 0;
    ctrl->owned_bones = 0U;
    enb_init_owned_buf_null(&ctrl->scratch_buf_38);
    ctrl->mesh_packets = NULL;
    ctrl->mesh_packet_count = 0;
    ctrl->owned_mesh_packets = 0U;
    EnbVmd_InitDefaultRenderOpts(&ctrl->vu1);
    ctrl->dry_run_flag = 1U;
    ctrl->vtable->reset_state(ctrl);
    ctrl->vtable = final_vt;
    return ctrl;
}

static void enb_ghost_effect_obj_construct(EnbGhostRenderEffectSlot *effect) {
    const void *vt_effect_base = kEnbSceneVmdEffect_BaseVtable;

    EnbVmdEffectPrefix_Init(effect);
    enb_vmd_ctrl_construct(&effect->vmd_ctrl, vt_effect_base);
}

static void *enb_draw_node_destroy_pair(void *self_raw, s16 delete_flag, const void *derived_vt) {
    EnbBaseSceneObject *obj = self_raw;

    if (obj != NULL) {
        obj->vtable_address = derived_vt;
        obj->vtable_address = kEnbDrawBase_Vtable;
        if (delete_flag > 0) {
            EnbMemoryArena_DeleteArray(obj);
        }
    }
    return obj;
}

static s32 enb_ghost_render_group_alloc_v(EnbArrayStorage *arr, s32 count, const char *fmt, va_list ap) {
    EnbGhostRenderGroup_DestroyArray(arr);
    if (count > 0) {
        EnbName32 tag_name;
        const char *tag_str;
        void *raw_mem;

        EnbName32_InitEmpty(&tag_name);
        EnbName32_VFormat(&tag_name, fmt, ap);
        tag_str = EnbName32_Self(&tag_name)->text;
        raw_mem = EnbMemoryArena_AllocSlot0Tagged((u32)((count * (s32)sizeof(EnbGhostRenderGroupLayout)) + 16), tag_str);
        arr->data = CRT____construct_new_array(
            raw_mem,
            EnbGhostRenderGroup_Construct,
            EnbGhostRenderGroup_Destroy,
            (s32)sizeof(EnbGhostRenderGroupLayout),
            count);
        arr->capacity = count;
        arr->owned = 1U;
    }
    return arr->data != NULL;
}

/* 0x001833A0 */
void EnbMapEnvLayer_AllocLinkNodes(void *layer_unused, EnbArrayStorage *render_groups, void *ini_parser, const char *section_name) {
    s32 count;
    s32 i;

    (void)layer_unused;
    if (EnbIniParser_SelectSection(ini_parser, section_name, 0) == 0) {
        return;
    }

    count = (s32)EnbIniParser_GetU8(ini_parser, NULL, kEnbStr_DATANUM_2);
    EnbGhostRenderGroup_AllocArray(render_groups, count, section_name);
    for (i = 0; i < count; i++) {
        char key_buf[8];
        char rel_path[64];
        char full_path[272];
        const char *entry_name;
        EnbGhostRenderGroupLayout *groups = render_groups->data;
        EnbGhostRenderGroupLayout *group = &groups[i];

        CRT__strncpy(key_buf, kEnbStr_EmptyName8, 7);
        key_buf[7] = '\0';
        CRT__strncpy(rel_path, kEnbStr_EmptyDebugLabel, 63);
        rel_path[63] = '\0';
        EnbFileIni_FormatKey8(key_buf, kEnbStr_DATA_d_2, i);
        entry_name = EnbIniParser_GetString(ini_parser, kEnbStr_SceneDebugEmpty, key_buf);
        if (entry_name != NULL) {
            CRT__strncpy(rel_path, entry_name, 63);
            rel_path[63] = '\0';
        } else {
            rel_path[0] = '\0';
        }
        EnbPathStatic_Format(full_path, 1, rel_path);
        {
            const EnbGhostSceneObjVtable *vt = group->vtable;
            vt->load_file(group, full_path);
        }
    }
}

/* 0x00183540 */
s32 EnbGhostRenderGroup_AllocArray(EnbArrayStorage *arr, s32 count, const char *fmt, ...) {
    va_list ap;
    s32 ok;

    va_start(ap, fmt);
    ok = enb_ghost_render_group_alloc_v(arr, count, fmt, ap);
    va_end(ap);
    return ok;
}

/* 0x00183630 */
void *EnbGhostRenderGroup_Construct(void *group_raw) {
    EnbGhostRenderGroupLayout *group = group_raw;
    s32 i;

    EnbApp_SetMiBaseVtable(group);
    group->vtable = &kEnbSceneDataLoader_BaseVtable;
    for (i = 0; i < 4; i++) {
        EnbSceneLinkCursor_Init(&group->cursors[i]);
    }
    EnbHitEmptyHeaderRef_Init(&group->hit_header);
    EnbSceneArchiveSlot_Construct(&group->archive_48);
    EnbGhostRenderSub78_Construct(&group->sub_78);
    for (i = 0; i < 4; i++) {
        EnbModelEmptyResSlot_Construct(&group->slots_b8[i]);
    }

    EnbVmdCtrlTemp_Construct(&group->vmd_ctrls[0]);
    EnbVmdCtrlAltObj_Construct(&group->vmd_ctrls[1]);
    EnbVmdCtrlTemp_Construct(&group->vmd_ctrls[2]);
    EnbVmdCtrlAlt3_Construct(&group->vmd_ctrls[3]);
    EnbVmdCtrlMapObj_Construct(&group->vmd_ctrls[4]);
    EnbVmdCtrlAltMesh_Construct(&group->vmd_ctrls[5]);
    EnbVmdCtrlObj_Construct(&group->vmd_ctrls[6]);
    EnbVmdCtrlMain_Construct(&group->vmd_ctrls[7]);

    group->active_vmd_word = 0U;
    group->vtable = kEnbGhostRenderGroup_Vtable;

    enb_ghost_effect_obj_construct(&group->effect_970);
    enb_ghost_effect_obj_construct(&group->effect_c08);
    return group;
}

/* 0x00183870 */
void *EnbGhostVmdEffect_Destroy(void *self_raw, s16 delete_flag) {
    EnbSceneVmdEffectObj *obj = self_raw;

    if (obj != NULL) {
        obj->vtable = kEnbSceneVmdEffect_BaseVtable;
        obj->vtable = kEnbVmdTempObject_Vtable;
        EnbVmdMeshPktList_Destroy(&obj->body_48, -1);
        EnbPrintOwnedBufSub_Destroy(&obj->anim_slot_38, -1);
        EnbVmdMeshPktArray_Destroy(&obj->track_container_2c, -1);
        EnbMi3Obj_BaseDestroy(obj, 0);
        if (delete_flag > 0) {
            enb_ghost_render_ensure_arena();
            EnbMemoryArena_FreeInSlot(&gEnbMemoryArena, 0U, obj);
        }
    }
    return obj;
}

/* 0x00183960 */
void *EnbVmdCtrlMain_Construct(void *ctrl_raw) {
    return enb_vmd_ctrl_construct(ctrl_raw, kEnbVmdStreamSlotMain_Vtable);
}

/* 0x00183A20 */
void *EnbVmdCtrlObj_Construct(void *ctrl_raw) {
    return enb_vmd_ctrl_construct(ctrl_raw, &kEnbVmdObject_Vtable);
}

/* 0x00183AE0 */
void *EnbVmdCtrlAltMesh_Construct(void *ctrl_raw) {
    return enb_vmd_ctrl_construct(ctrl_raw, kEnbVmdAltMesh_Vtable);
}

/* 0x00183BA0 */
void *EnbVmdCtrlMapObj_Construct(void *ctrl_raw) {
    return enb_vmd_ctrl_construct(ctrl_raw, &kEnbVmdMapObject_Vtable);
}

/* 0x00183C60 */
void *EnbVmdCtrlAlt3_Construct(void *ctrl_raw) {
    enb_vmd_ctrl_construct(ctrl_raw, &kEnbVmdObject_Vtable);
    {
        EnbVmdCtrlObject *ctrl = ctrl_raw;
        const void *vt_alt3 = kEnbVmdStreamSlotAlt3_Vtable;

        ctrl->vtable = vt_alt3;
    }
    return ctrl_raw;
}

/* 0x00183D30 */
void *EnbVmdCtrlAltObj_Construct(void *ctrl_raw) {
    return enb_vmd_ctrl_construct(ctrl_raw, &kEnbVmdAltObject_Vtable);
}

/* 0x00183DF0 */
void *EnbVmdCtrlTemp_Construct(void *ctrl_raw) {
    return enb_vmd_ctrl_construct(ctrl_raw, kEnbVmdTempObject_Vtable);
}

/* 0x00183EB0 */
void *EnbModelEmptyResSlot_Construct(void *slot_raw) {
    EnbModelEmptyResSlot *slot = slot_raw;

    slot->vtable = &gEnbModel_EmptyResSentinel;
    slot->data = NULL;
    slot->owned = 1U;
    return slot;
}

/* 0x00183ED0 */
void *EnbGhostRenderSub78_Construct(void *sub_raw) {
    EnbGhostRenderSub78 *sub = sub_raw;

    sub->entry_count = 0U;
    sub->entries_addr = 0U;
    sub->entry_capacity = 0U;
    sub->owned = 0U;
    sub->buf_vtable = kEnbSceneLinkCursor_Vtable;
    sub->buf_data = NULL;
    sub->buf_size = 0U;
    sub->buf_owned = 0U;
    return sub;
}

/* 0x00183F00 */
void *EnbSceneArchiveSlot_Construct(void *slot_raw) {
    EnbSceneArchiveSlotView *slot = slot_raw;
    const void *vt_mi = &kEnbMiBase_Vtable;
    const void *vt_arc = kEnbSceneArchive_Vtable;

    slot->vtable = vt_mi;
    slot->vtable = vt_arc;
    slot->motion_slot_word_a = 0U;
    slot->motion_slot_word_b = 0U;
    slot->cim_count = 0U;
    slot->group_masks_word = 0U;
    slot->group_mask_count = 0U;
    slot->clip_entries_word = 0U;
    slot->clip_count = 0U;
    slot->plpm_table_word = 0U;
    slot->plpm_count = 0U;
    {
        void *ani_raw = slot;

        EnbMi2AniFile_ResetChunkRefs(ani_raw);
    }
    return slot;
}

/* 0x00183F70 */
void *EnbHitEmptyHeaderRef_Init(void *slot_raw) {
    const void **slot = slot_raw;

    *slot = &gEnbHit_DefaultEmptyHeader;
    return slot;
}

/* 0x00183F90 */
void *EnbMemoryArena_AllocSlot0Tagged(u32 size, const char *tag) {
    enb_ghost_render_ensure_arena();
    return EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 0U, (s32)size, tag);
}

/* 0x00184020 */
void EnbGhostRenderGroup_DestroyArray(EnbArrayStorage *arr) {
    if (arr->owned != 0U) {
        CRT____destroy_new_array3(arr->data, EnbGhostRenderGroup_Destroy, EnbMi3Obj_DeleteThunk, 0);
        arr->owned = 0U;
    }
    arr->data = NULL;
    arr->capacity = 0;
}

/* 0x00184070 */
void EnbRenderMatrixCallback_Apply(void *cb_raw, void *ctx_raw) {
    EnbRenderMatrixCallbackObj *cb = cb_raw;
    EnbRenderMatrixCtx *ctx = ctx_raw;
    EnbMat44 mat_a;
    EnbMat44 mat_b;
    f32 z_offset = cb->z_offset;

    sceVu0UnitMatrix(mat_a.m);
    mat_a.m[3][0] = 0.0f;
    mat_a.m[3][1] = 0.0f;
    mat_a.m[3][2] = -z_offset;
    mat_a.m[3][3] = 1.0f;

    mat_a.m[0][2] *= -1.0f;
    mat_a.m[1][2] *= -1.0f;
    mat_a.m[2][2] *= -1.0f;
    mat_a.m[3][2] *= -1.0f;

    sceVu0UnitMatrix(mat_b.m);
    mat_b.m[3][0] = 0.0f;
    mat_b.m[3][1] = 0.0f;
    mat_b.m[3][2] = z_offset;
    mat_b.m[3][3] = 1.0f;

    sceVu0MulMatrix(mat_a.m, mat_b.m, mat_a.m);
    ctx->target->matrix_ptr = &mat_a;

    if (cb->target != NULL) {
        CRT____ptmf_scall(cb->target, ctx_raw, &cb->callback);
    }
}

/* 0x00184160 */
void *EnbSceneDrawSlotA_Destroy(void *self_raw, s16 delete_flag) {
    return enb_draw_node_destroy_pair(self_raw, delete_flag, kEnbSceneDrawSlotA_Vtable);
}

/* 0x001841C0 */
void *EnbSceneDrawSlotB_Destroy(void *self_raw, s16 delete_flag) {
    return enb_draw_node_destroy_pair(self_raw, delete_flag, kEnbSceneDrawSlotB_Vtable);
}

/* 0x00184220 */
void *EnbGhostDefaultRendererSub_Destroy(void *self_raw, s16 delete_flag) {
    return enb_draw_node_destroy_pair(self_raw, delete_flag, kEnbGhostDefaultRenderer_SubVtable);
}

/* 0x00184280 */
void *EnbTitleEffectNode_Destroy(void *self_raw, s16 delete_flag) {
    return enb_draw_node_destroy_pair(self_raw, delete_flag, kEnbTitleEffectNode_Vtable);
}

/* 0x001842E0 */
void *EnbTitleOverlayNode_Destroy(void *self_raw, s16 delete_flag) {
    return enb_draw_node_destroy_pair(self_raw, delete_flag, kEnbTitleOverlayNode_Vtable);
}

/* 0x00184340 */
void EnbReverbController_ClearSceneSfxThunk(void *sub_raw) {
    u8 *sub_bytes = sub_raw;
    void *ctrl_raw = sub_bytes - sizeof(const void *);

    EnbReverbController_ClearSceneSfx(ctrl_raw);
}

/* 0x00184350 */
void EnbReverbController_PlaySfxThunk(void *sub_raw, s32 mode) {
    u8 *sub_bytes = sub_raw;
    void *ctrl_raw = sub_bytes - sizeof(const void *);

    EnbReverbController_PlaySfx(ctrl_raw, mode);
}

/* 0x00184360 */
s32 EnbEcho3App_RunMainLoop(s32 argc, char **argv) {
    void *app_raw = &gEnbScene_TaskVm;

    (void)argc;
    (void)argv;
    Crt_InternalHelper_096();
    EnbEcho3App_InitSubsystems(app_raw);
    EnbEcho3App_RunStep(app_raw);
    Crt_InternalHelper_095();
    return 0;
}
