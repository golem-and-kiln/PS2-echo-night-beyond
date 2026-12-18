/* Ghost VMD effect prefix setup, render-group dry-run/cleanup, and VMD debug tweaker menu. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

#include "game_protos.h"
#include "render/vmd_effect_group.h"

static const char *enb_ghost_ro_str(const u32 *ro) {
    const void *raw = ro;
    return raw;
}

static void enb_ghost_tweaker_ensure_arena(void) {
    if (gEnbMemoryArena_Initialized == 0U) {
        void *dtor_fn = EnbMemoryArena_Destroy;
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, dtor_fn, gEnbBss_Buffer_238);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void enb_ghost_tweaker_add_combo(
    EnbTweakerFolder *folder,
    const u32 *fmt_ro,
    const void *target_ro,
    const void *options_raw,
    s32 max_idx,
    const char *alloc_tag,
    const void *vtable_ptr) {
    EnbTweakerComboBox *box;
    const EnbTweakerOption *options = options_raw;
    EnbGhostEffectRoPtr target_ptr;

    target_ptr.ro = target_ro;
    enb_ghost_tweaker_ensure_arena();
    box = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3, 0x74, alloc_tag);
    if (box != NULL) {
        s32 idx = -1;

        EnbTweakerIntItem_Init(box, enb_ghost_ro_str(fmt_ro), &box->selected_idx, 0, max_idx, 1, 0);
        box->base.vtable = vtable_ptr;
        box->target_ptr = target_ptr.rw;
        box->options = options;

        if (box->base.max_val >= 0) {
            const u8 *cur_u8 = target_ro;
            u32 cur_val = (u32)(*cur_u8);
            s32 i;

            for (i = 0; i <= box->base.max_val; i++) {
                if (cur_val == ((u32)options[i].value & 0xFFU)) {
                    idx = i;
                    break;
                }
            }
        }
        box->selected_idx = idx;
    }
    folder->vtable->add_item(folder, box, 1);
}

static void enb_ghost_tweaker_add_int(
    EnbTweakerFolder *folder,
    const u32 *fmt_ro,
    const void *target_ro,
    s32 min_val,
    s32 max_val,
    s32 step,
    s32 flags,
    const char *alloc_tag) {
    void *item;
    EnbGhostEffectRoPtr target_ptr;

    target_ptr.ro = target_ro;
    enb_ghost_tweaker_ensure_arena();
    item = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3, 0x68, alloc_tag);
    if (item != NULL) {
        EnbTweakerIntItem_Init(item, enb_ghost_ro_str(fmt_ro), target_ptr.rw, min_val, max_val, step, flags);
    }
    folder->vtable->add_item(folder, item, 1);
}

static void enb_ghost_tweaker_add_float(
    EnbTweakerFolder *folder,
    const u32 *fmt_ro,
    const void *target_ro,
    s32 precision_flag,
    f32 min_val,
    f32 max_val,
    f32 step) {
    void *item;
    EnbGhostEffectRoPtr target_ptr;

    target_ptr.ro = target_ro;
    enb_ghost_tweaker_ensure_arena();
    item = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3, 0x68, kEnbStr_Tweaker_2);
    if (item != NULL) {
        EnbTweakerFloatItem_Init(item, enb_ghost_ro_str(fmt_ro), target_ptr.rw, precision_flag, min_val, max_val, step);
    }
    folder->vtable->add_item(folder, item, 1);
}

/* 0x001BE560 */
void EnbVmdEffectPrefix_Init(void *effect_raw) {
    EnbVmdEffectPrefix *fx = effect_raw;
    const void *base_vmd_vt = kEnbVmdTempObject_Vtable;
    const void *buf_vt = kEnbPrintOwnedBufSub_Vtable;
    const void *obj_vt = kEnbSceneVmdEffectObj_Vtable;
    const void *mem_vt = kEnbSceneLinkCursor_Vtable;
    char *term;

    fx->vmd_ctrl.vtable = base_vmd_vt;
    fx->vmd_ctrl.packet_cursor.base_ptr = NULL;
    fx->vmd_ctrl.packet_cursor.write_ptr = NULL;
    fx->vmd_ctrl.packet_cursor.limit_ptr = NULL;
    fx->vmd_ctrl.packet_cursor.owned = 0U;
    fx->vmd_ctrl.bone_matrices = NULL;
    fx->vmd_ctrl.bone_count = 0;
    fx->vmd_ctrl.owned_bones = 0U;
    fx->vmd_ctrl.scratch_buf_38.vtable = buf_vt;
    fx->vmd_ctrl.scratch_buf_38.data = NULL;
    fx->vmd_ctrl.scratch_buf_38.size = 0U;
    fx->vmd_ctrl.scratch_buf_38.owned = 0U;
    fx->vmd_ctrl.mesh_packets = NULL;
    fx->vmd_ctrl.mesh_packet_count = 0;
    fx->vmd_ctrl.owned_mesh_packets = 0U;
    EnbVmd_InitDefaultRenderOpts(&fx->vmd_ctrl.vu1);
    fx->vmd_ctrl.dry_run_flag = 1U;
    if (fx->vmd_ctrl.vtable != NULL && fx->vmd_ctrl.vtable->reset_state != NULL) {
        fx->vmd_ctrl.vtable->reset_state(&fx->vmd_ctrl);
    }

    fx->vmd_ctrl.vtable = obj_vt;
    fx->res_entry.vtable = kEnbSceneResourceEntry_Vtable;
    fx->res_entry.raw_data_ptr = NULL;
    fx->res_entry.width = 0;
    fx->res_entry.height = 0;
    fx->res_entry.tbw = 0;
    fx->res_entry.psm = -1;
    fx->res_entry.mem_buf.vtable = mem_vt;
    fx->res_entry.mem_buf.data = NULL;
    fx->res_entry.mem_buf.size = 0U;
    fx->res_entry.mem_buf.owned = 0U;

    if (kEnbStr_Empty[0] != '\0') {
        CRT__strncpy(fx->res_entry.name, kEnbStr_Empty, 0x1FU);
        term = Crt_InternalHelper_091(fx->res_entry.name, 0x1FU);
        *term = '\0';
    } else {
        term = Crt_InternalHelper_091(fx->res_entry.name, 0);
        *term = '\0';
    }
}

/* 0x001BE6C0 */
s32 EnbGhostRenderGroup_CalcVramBaseBlock(void *group_raw) {
    s32 total_bytes;
    s32 rounded;

    (void)group_raw;

    total_bytes = (s32)EnbGs_CalcDepthBufferSize(512U, 448U, 0x3AU);
    total_bytes += (s32)(EnbGs_CalcColorBufferSize(512U, 448U, 0U) * 2U);
    total_bytes += (s32)EnbGs_CalcColorBufferSize(320U, 224U, 0U);
    total_bytes += (s32)EnbGs_CalcDepthBufferSize(320U, 256U, 0x3AU);
    total_bytes += (s32)EnbGs_CalcColorBufferSize(320U, 224U, 0U);

    rounded = total_bytes + 255;
    if (rounded >= 0) {
        return rounded >> 8;
    }
    return (rounded + 255) >> 8;
}

/* 0x001BE760 */
void EnbGhostRenderGroup_DryRunPasses(void *group_raw) {
    EnbGhostRenderGroupLayout *grp = group_raw;
    EnbSceneModelUnit *unit = group_raw;
    const void *slot0_raw = grp->slots_b8[0].vtable;
    const EnbModelResData *slot0_res = slot0_raw;
    void *fx0_prefix = &grp->effect_970.prefix_00[0];
    void *fx1_prefix = &grp->effect_c08.prefix_00[0];

    EnbSceneModelUnit_PrepareDrawSlots(unit);
    if (*slot0_res->type_tag_ptr != 5U) {
        return;
    }

    EnbVmd_DryRunWithOptions(fx0_prefix, &grp->slots_b8[0], &grp->sub_78, 0);
    EnbVmd_DryRunWithOptions(&grp->effect_970.vmd_ctrl, &grp->slots_b8[0], &grp->sub_78, 0);

    if (grp->slots_b8[2].vtable != &gEnbModel_EmptyResSentinel) {
        EnbVmd_DryRunWithOptions(fx1_prefix, &grp->slots_b8[2], &grp->sub_78, 0);
        EnbVmd_DryRunWithOptions(&grp->effect_c08.vmd_ctrl, &grp->slots_b8[2], &grp->sub_78, 0);
    } else {
        EnbVmd_DryRunWithOptions(fx1_prefix, &grp->slots_b8[0], &grp->sub_78, 0);
        EnbVmd_DryRunWithOptions(&grp->effect_c08.vmd_ctrl, &grp->slots_b8[0], &grp->sub_78, 0);
    }
}

/* 0x001BE810 */
void EnbGhostRenderGroup_Cleanup(void *group) {
    EnbGhostRenderGroupLayout *grp = group;
    void *fx0_prefix = &grp->effect_970.prefix_00[0];
    void *fx1_prefix = &grp->effect_c08.prefix_00[0];

    EnbVmdCtrl_CleanupOwned(fx0_prefix);
    EnbVmdCtrl_CleanupOwned(&grp->effect_970.vmd_ctrl);
    EnbVmdCtrl_CleanupOwned(fx1_prefix);
    EnbVmdCtrl_CleanupOwned(&grp->effect_c08.vmd_ctrl);
    EnbSceneDataLoader_BaseCleanup(group);
}

/* 0x001BE860 */
void EnbGhostVmdDebug_BuildTweakerMenu(void *unused_arg, s32 unused_flag) {
    static const EnbGhostTweakerBoolDesc kRootOnOffItems[] = {
        { kEnbRoData_Table_1972, kEnbRoData_Table_425 },
        { kEnbRoData_Table_1973, kEnbRoData_Table_426 },
        { kEnbRoData_Table_1974, kEnbRoData_Table_427 },
        { kEnbRoData_Table_1975, kEnbRoData_Table_428 },
        { kEnbRoData_Table_1976, kEnbRoData_Table_429 }
    };
    static const EnbGhostTweakerBoolDesc kSubOnOffPreItems[] = {
        { kEnbRoData_Table_1979, kEnbRoData_Table_400 },
        { kEnbRoData_Table_1980, kEnbRoData_Table_401 },
        { kEnbRoData_Table_1981, kEnbRoData_Table_402 },
        { kEnbRoData_Table_1982, kEnbRoData_Table_403 },
        { kEnbRoData_Table_1983, kEnbRoData_Table_404 },
        { kEnbRoData_Table_1984, kEnbRoData_Table_406 },
        { kEnbRoData_Table_1985, kEnbRoData_Table_405 },
        { kEnbRoData_Table_1986, kEnbRoData_Table_407 },
        { kEnbRoData_Table_1987, kEnbRoData_Table_408 },
        { kEnbRoData_Table_1988, kEnbRoData_Table_409 },
        { kEnbRoData_Table_1989, kEnbRoData_Table_410 },
        { kEnbRoData_Table_1990, kEnbRoData_Table_411 },
        { kEnbRoData_Table_1991, kEnbRoData_Table_412 },
        { kEnbRoData_Table_1992, kEnbRoData_Table_413 }
    };
    static const EnbGhostTweakerIntDesc kSubIntItems[] = {
        { kEnbRoData_Table_1993, kEnbRoData_Table_415, 0, 1, 1, 0 },
        { kEnbRoData_Table_1994, kEnbRoData_Table_416, 0, 3, 1, 0 },
        { kEnbRoData_Table_1995, kEnbRoData_Table_417, 0, 100, 1, 1 },
        { kEnbRoData_Table_1996, kEnbRoData_Table_418, 0, 100, 1, 1 }
    };
    static const EnbGhostTweakerBoolDesc kSubOnOffPostItems[] = {
        { kEnbRoData_Table_2002, kEnbRoData_Table_421 },
        { kEnbRoData_Table_2005, kEnbRoData_Table_422 },
        { kEnbRoData_Table_2007, kEnbRoData_Table_423 },
        { kEnbRoData_Table_2010, kEnbRoData_Table_424 }
    };
    void *init_flag_raw = kEnbRoData_Table_414;
    u8 *init_flag = init_flag_raw;
    EnbTweakerFolder *root_folder;
    EnbTweakerFolder *sub_folder;
    EnbTweakerFolder *env_folder;
    const void *env_raw;
    const EnbGhostEnvView *ghost_env;
    void *tweaker_root_raw;
    u8 *tweaker_root_bytes;
    u32 i;

    (void)unused_arg;
    (void)unused_flag;

    if (*init_flag != 0U) {
        return;
    }

    root_folder = EnbTweakerFolder_Create(gEnbMenu_VmdDebugRootPtr, enb_ghost_ro_str(kEnbRoData_Table_1969));

    enb_ghost_tweaker_add_combo(
        root_folder,
        kEnbRoData_Table_1970,
        kEnbRoData_Table_398,
        kEnbRoData_Table_1965,
        6,
        kEnbStr_ComboBox_5,
        gEnbData_Table_281);

    enb_ghost_tweaker_add_float(
        root_folder,
        kEnbRoData_Table_1971,
        kEnbRoData_Table_399,
        0,
        0.0f,
        10.0f,
        0.1f);

    for (i = 0U; i < (u32)(sizeof(kRootOnOffItems) / sizeof(kRootOnOffItems[0])); i++) {
        enb_ghost_tweaker_add_combo(
            root_folder,
            kRootOnOffItems[i].label_ro,
            kRootOnOffItems[i].target_ro,
            kEnbDebug_OnOffOptions,
            1,
            kEnbStr_ComboBox,
            &kEnbDebugComboBox_Vtable);
    }

    enb_ghost_tweaker_add_int(
        root_folder,
        kEnbRoData_Table_1977,
        kEnbRoData_Table_430,
        -1,
        100,
        1,
        0,
        kEnbStr_Tweaker_3);

    sub_folder = EnbTweakerFolder_Create(root_folder, enb_ghost_ro_str(kEnbRoData_Table_1978));

    for (i = 0U; i < (u32)(sizeof(kSubOnOffPreItems) / sizeof(kSubOnOffPreItems[0])); i++) {
        enb_ghost_tweaker_add_combo(
            sub_folder,
            kSubOnOffPreItems[i].label_ro,
            kSubOnOffPreItems[i].target_ro,
            kEnbDebug_OnOffOptions,
            1,
            kEnbStr_ComboBox,
            &kEnbDebugComboBox_Vtable);
    }

    for (i = 0U; i < (u32)(sizeof(kSubIntItems) / sizeof(kSubIntItems[0])); i++) {
        enb_ghost_tweaker_add_int(
            sub_folder,
            kSubIntItems[i].label_ro,
            kSubIntItems[i].target_ro,
            kSubIntItems[i].min_val,
            kSubIntItems[i].max_val,
            kSubIntItems[i].step,
            kSubIntItems[i].flags,
            kEnbStr_Tweaker_3);
    }

    for (i = 0U; i < (u32)(sizeof(kSubOnOffPostItems) / sizeof(kSubOnOffPostItems[0])); i++) {
        enb_ghost_tweaker_add_combo(
            sub_folder,
            kSubOnOffPostItems[i].label_ro,
            kSubOnOffPostItems[i].target_ro,
            kEnbDebug_OnOffOptions,
            1,
            kEnbStr_ComboBox,
            &kEnbDebugComboBox_Vtable);
    }

    env_folder = EnbTweakerFolder_Create(root_folder, enb_ghost_ro_str(kEnbRoData_Table_2011));
    env_raw = gEnbScene_DefaultEnvRootPtr->env_view;
    ghost_env = env_raw;
    tweaker_root_raw = gEnbDebugMenu_TweakerRoot;
    tweaker_root_bytes = tweaker_root_raw;
    {
        EnbGhostEffectRoPtr metrics_ptr;
        metrics_ptr.ro = ghost_env->metrics_134;
        EnbTweakerFolder_Cleanup(tweaker_root_bytes + 0x214, env_folder, metrics_ptr.rw, 0x100);
    }

    *init_flag = 1U;
}
