/* VMD debug tweaker UI builders, combo-box widgets, and texture preview panel. */

#include "common.h"
#include "types/all_types.h"
#include "globals.h"
#include "hw/ee_regs.h"
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
#include "sdk/ee_sdk.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif
#include "game_protos.h"
#include "menu/vmd_debug_tweaker.h"

static void enb_tweaker_ensure_arena(void *dtor_node) {
    if (gEnbMemoryArena_Initialized == 0U) {
        EnbMemoryArena_Construct(&gEnbMemoryArena);
        Crt_InternalHelper_103(&gEnbMemoryArena, EnbMemoryArena_Destroy, dtor_node);
        gEnbMemoryArena_Initialized = 1U;
    }
}

static void enb_tweaker_add_int(
    EnbTweakerFolder *folder,
    const char *fmt,
    s32 *target_val,
    s32 min_val,
    s32 max_val,
    s32 step,
    s32 flag,
    u32 *dtor_node) {
    void *item;

    enb_tweaker_ensure_arena(dtor_node);
    item = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3, 0x68, kEnbStr_Tweaker_3);
    if (item != NULL) {
        EnbTweakerIntItem_Init(item, fmt, target_val, min_val, max_val, step, flag);
    }
    folder->vtable->add_item(folder, item, 1);
}

static void enb_tweaker_add_float(
    EnbTweakerFolder *folder,
    const char *fmt,
    f32 *target_val,
    s32 precision_flag,
    f32 min_val,
    f32 max_val,
    f32 step,
    u32 *dtor_node) {
    void *item;

    enb_tweaker_ensure_arena(dtor_node);
    item = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3, 0x68, kEnbStr_Tweaker_2);
    if (item != NULL) {
        EnbTweakerFloatItem_Init(item, fmt, target_val, precision_flag, min_val, max_val, step);
    }
    folder->vtable->add_item(folder, item, 1);
}

static void enb_tweaker_add_u8(
    EnbTweakerFolder *folder,
    const char *fmt,
    u8 *target_val,
    s32 min_val,
    s32 max_val,
    s32 step,
    s32 flag,
    u32 *dtor_node) {
    void *item;

    enb_tweaker_ensure_arena(dtor_node);
    item = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3, 0x5C, kEnbStr_Tweaker_6);
    if (item != NULL) {
        EnbTweakerU8Item_Init(item, fmt, target_val, min_val, max_val, step, flag);
    }
    folder->vtable->add_item(folder, item, 1);
}

static void enb_tweaker_add_onoff(EnbTweakerFolder *folder, const char *fmt, s32 *target_val) {
    EnbTweakerComboBox_AddItem(folder, fmt, target_val, kEnbVmdOpt_OffOn, 2, 0);
}

static void enb_tweaker_add_combo_item(
    EnbTweakerFolder *folder,
    const char *fmt,
    void *target_val,
    const EnbTweakerOption *options,
    s32 max_idx,
    const char *alloc_tag,
    const void *vtable_ptr,
    s32 is_u8) {
    EnbTweakerComboBox *box;

    enb_tweaker_ensure_arena(&gEnbVramViewer_ArenaAtexitNode);
    box = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3, 0x74, alloc_tag);
    if (box != NULL) {
        s32 idx;

        EnbTweakerIntItem_Init(box, fmt, &box->selected_idx, 0, max_idx, 1, 0);
        box->base.vtable = vtable_ptr;
        box->target_ptr = target_val;
        box->options = options;

        idx = -1;
        if (box->base.max_val >= 0) {
            s32 i;
            s32 cur;

            if (is_u8 != 0) {
                const u8 *val_u8 = target_val;
                cur = (s32)(*val_u8);
            } else {
                const s32 *val_s32 = target_val;
                cur = *val_s32;
            }
            for (i = 0; i <= box->base.max_val; i++) {
                if (cur == options[i].value) {
                    idx = i;
                    break;
                }
            }
        }
        box->selected_idx = idx;
    }
    folder->vtable->add_item(folder, box, 1);
}

static void enb_tweaker_bind_combo_s32(
    EnbTweakerFolder *folder,
    const char *fmt,
    s32 *target_val,
    const EnbTweakerOption *options,
    s32 count) {
    EnbTweakerComboBox *box = EnbTweakerComboBox_Alloc(0x74U, kEnbStr_ComboBox_3);

    if (box != NULL) {
        EnbTweakerComboBox_Init(box, fmt, target_val, options, count, 0);
    }
    folder->vtable->add_item(folder, box, 1);
}

/* 0x001660F0 */
void EnbMenu_VmdTweaker_Build(void *unused_ctrl, EnbTweakerFolder *root_folder) {
    EnbTweakerFolder *sys_folder;
    EnbTweakerFolder *tex_folder;
    EnbTweakerFolder *scis_folder;
    EnbTweakerFolder *aa_folder;
    EnbTweakerFolder *refl_folder;
    EnbTweakerFolder *dbg_folder;
    EnbTweakerFolder *lmap_folder;
    EnbTweakerFolder *shdw_folder;
    EnbTweakerFolder *lobj_folder;
    EnbTweakerFolder *fog_folder;
    u32 *dtor = gEnbVmd_TweakerComboDtorNode;

    (void)unused_ctrl;

    EnbTweakerComboBox_AddItem(
        root_folder,
        kEnbStr_VmdDbg_MaterialDebugFmt,
        &gEnbVmd_UseBatchPassFlag,
        kEnbVmdOpt_MaterialDebug,
        3,
        0);

    sys_folder = EnbTweakerFolder_Create(root_folder, kEnbStr_VmdDbg_FolderSystem);
    enb_tweaker_bind_combo_s32(
        sys_folder,
        kEnbStr_VmdDbg_SpecCalcFmt,
        &gEnbVmd_EnableSpecLighting,
        kEnbVmdOpt_SpecCalc,
        2);
    enb_tweaker_bind_combo_s32(
        sys_folder,
        kEnbStr_VmdDbg_PolySplitModeFmt,
        &gEnbVmd_PolySplitMode,
        kEnbVmdOpt_PolySplitMode,
        2);
    enb_tweaker_add_int(sys_folder, kEnbStr_VmdDbg_PolySplitDebugFmt, &gEnbVmd_PolySplitDebugCount, 0, 10, 1, 0, dtor);
    enb_tweaker_add_int(sys_folder, kEnbStr_VmdDbg_PolySplitXFmt, &gEnbVmd_PolySplitEnableX, 0, 1, 1, 0, dtor);
    enb_tweaker_add_int(sys_folder, kEnbStr_VmdDbg_PolySplitYFmt, &gEnbVmd_PolySplitEnableY, 0, 1, 1, 0, dtor);
    enb_tweaker_add_int(sys_folder, kEnbStr_VmdDbg_PolySplitZFmt, &gEnbVmd_PolySplitEnableZ, 0, 1, 1, 0, dtor);
    enb_tweaker_add_onoff(sys_folder, kEnbStr_VmdDbg_ObjectClipFmt, &gEnbVmd_EnableObjectClip);
    enb_tweaker_add_onoff(sys_folder, kEnbStr_VmdDbg_StripClipFmt, &gEnbVmd_EnableStripClip);
    enb_tweaker_add_onoff(sys_folder, kEnbStr_VmdDbg_DrawFix250Fmt, &gEnbVmd_DrawFix250PlusFlag);
    enb_tweaker_add_onoff(sys_folder, kEnbStr_VmdDbg_DrawVu1Fmt, &gEnbVmd_EnableVu1Draw);
    enb_tweaker_add_onoff(sys_folder, kEnbStr_VmdDbg_DrawSplitFmt, &gEnbVmd_DrawSplitBatches);
    enb_tweaker_add_int(sys_folder, kEnbStr_VmdDbg_CpuPolySplit0Fmt, &gEnbVmd_CpuPolySplit0, 0, 1, 1, 0, dtor);
    enb_tweaker_add_int(sys_folder, kEnbStr_VmdDbg_CpuPolySplit1Fmt, &gEnbVmd_CpuPolySplit1, 0, 1, 1, 0, dtor);
    enb_tweaker_add_int(sys_folder, kEnbStr_VmdDbg_CpuPolySplit2Fmt, &gEnbVmd_CpuPolySplit2, 0, 1, 1, 0, dtor);
    enb_tweaker_add_onoff(sys_folder, kEnbStr_VmdDbg_LateLightmapUvFmt, &gEnbVmd_CalcLightmapUvLate);

    tex_folder = EnbTweakerFolder_Create(root_folder, kEnbStr_VmdDbg_FolderTexTransfer);
    enb_tweaker_add_onoff(tex_folder, kEnbStr_VmdDbg_TexTransferAllFmt, &gEnbVmd_EnableTexTransferAllFlag);
    enb_tweaker_add_onoff(tex_folder, kEnbStr_VmdDbg_TexTransferReflFmt, &gEnbVmd_EnableAlphaSplit);
    enb_tweaker_add_onoff(tex_folder, kEnbStr_VmdDbg_TexTransferTransFmt, &gEnbVmd_EnableTexTransferTrans);

    scis_folder = EnbTweakerFolder_Create(root_folder, kEnbStr_VmdDbg_FolderScissoring);
    enb_tweaker_add_int(scis_folder, kEnbStr_VmdDbg_DrawOnlyPrimFmt, &gEnbVmd_DebugSinglePrimIdx, -1, 100, 1, 0, dtor);

    aa_folder = EnbTweakerFolder_Create(root_folder, kEnbStr_VmdDbg_FolderAntiAlias);
    EnbTweakerComboBox_AddItem(aa_folder, kEnbStr_VmdDbg_Aa1Fmt, &gEnbVmd_Aa1Mode, kEnbVmdOpt_MaterialDebug, 3, 0);
    enb_tweaker_add_onoff(aa_folder, kEnbStr_VmdDbg_Aa1ZTestOffFmt, &gEnbVmd_Aa1ZTestOff);
    enb_tweaker_add_float(aa_folder, kEnbStr_VmdDbg_Aa1StripDistFmt, &gEnbVmd_Aa1StripDist, 0, 0.0f, 100.0f, 1.0f, dtor);
    enb_tweaker_add_float(aa_folder, kEnbStr_VmdDbg_Aa1VertexClipFmt, &gEnbVmd_Aa1VertexClip, 0, 0.0f, 100.0f, 1.0f, dtor);
    enb_tweaker_add_float(aa_folder, kEnbStr_VmdDbg_Aa1NormalClipFmt, &gEnbVmd_Aa1NormalClip, 0, 0.0f, 100.0f, 0.01f, dtor);

    refl_folder = EnbTweakerFolder_Create(root_folder, kEnbStr_VmdDbg_FolderReflection);
    {
        void *raw_fog_flag = &gEnbVmd_FogOverrideFlag;
        enb_tweaker_add_onoff(refl_folder, kEnbStr_VmdDbg_FresnelDebugFmt, raw_fog_flag);
    }
    enb_tweaker_add_int(refl_folder, kEnbStr_VmdDbg_FresnelStrengthFmt, &gEnbVmd_FresnelStrength, 0, 100, 1, 0, dtor);
    enb_tweaker_add_int(refl_folder, kEnbStr_VmdDbg_ReflMapStrengthFmt, &gEnbVmd_FogOverrideCount, 0, 100, 1, 0, dtor);
    enb_tweaker_add_int(refl_folder, kEnbStr_VmdDbg_ReflMapBlurFmt, &gEnbVmd_ReflMapBlurFlag, 0, 1, 1, 0, dtor);
    enb_tweaker_add_onoff(refl_folder, kEnbStr_VmdDbg_DrawReflMapFmt, &gEnbVmd_DrawReflMapFlag);
    enb_tweaker_add_onoff(refl_folder, kEnbStr_VmdDbg_DrawReflModelFmt, &gEnbVmd_DrawReflModelFlag);
    enb_tweaker_add_onoff(refl_folder, kEnbStr_VmdDbg_AllProcessFmt, &gEnbVmd_ReflAllPassFlag);
    enb_tweaker_add_onoff(refl_folder, kEnbStr_VmdDbg_ShowReflMapFmt, &gEnbVmd_DebugShowReflMapFlag);

    dbg_folder = EnbTweakerFolder_Create(refl_folder, kEnbStr_VmdDbg_FolderDebug);
    enb_tweaker_add_onoff(dbg_folder, kEnbStr_VmdDbg_CopyFrameAlphaFmt, &gEnbVmd_CopyFrameAlphaFlag);
    enb_tweaker_add_int(dbg_folder, kEnbStr_VmdDbg_LowLevelCopyXFmt, &gEnbVmd_LowLevelCopyX, -128, 128, 1, 0, dtor);
    enb_tweaker_add_int(dbg_folder, kEnbStr_VmdDbg_LowLevelCopyYFmt, &gEnbVmd_LowLevelCopyY, -128, 128, 1, 0, dtor);
    enb_tweaker_add_int(dbg_folder, kEnbStr_VmdDbg_LowLevelCopyTXFmt, &gEnbVmd_LowLevelCopyTX, -128, 128, 1, 0, dtor);
    enb_tweaker_add_int(dbg_folder, kEnbStr_VmdDbg_LowLevelCopyTYFmt, &gEnbVmd_LowLevelCopyTY, -128, 128, 1, 0, dtor);
    enb_tweaker_add_int(dbg_folder, kEnbStr_VmdDbg_ReflAlphaCopyXFmt, &gEnbVmd_ReflAlphaCopyX, -128, 128, 1, 0, dtor);
    enb_tweaker_add_int(dbg_folder, kEnbStr_VmdDbg_ReflAlphaCopyYFmt, &gEnbVmd_ReflAlphaCopyY, -128, 128, 1, 0, dtor);
    enb_tweaker_add_int(dbg_folder, kEnbStr_VmdDbg_ReflAlphaCopyTXFmt, &gEnbVmd_ReflAlphaCopyTX, -128, 128, 1, 0, dtor);
    enb_tweaker_add_int(dbg_folder, kEnbStr_VmdDbg_ReflAlphaCopyTYFmt, &gEnbVmd_ReflAlphaCopyTY, -128, 128, 1, 0, dtor);
    enb_tweaker_add_onoff(dbg_folder, kEnbStr_VmdDbg_CreateLowLevelFmt, &gEnbVmd_CreateLowLevelFlag);
    enb_tweaker_add_onoff(dbg_folder, kEnbStr_VmdDbg_CreateLowLevel1Fmt, &gEnbVmd_CreateLowLevel1Flag);
    enb_tweaker_add_onoff(dbg_folder, kEnbStr_VmdDbg_CreateLowLevel2Fmt, &gEnbVmd_CreateLowLevel2Flag);
    enb_tweaker_add_onoff(dbg_folder, kEnbStr_VmdDbg_CreateLowLevel3Fmt, &gEnbVmd_CreateLowLevel3Flag);
    enb_tweaker_add_onoff(dbg_folder, kEnbStr_VmdDbg_CreateLowAlpha1Fmt, &gEnbVmd_CreateLowLevelAlpha1Flag);
    enb_tweaker_add_onoff(dbg_folder, kEnbStr_VmdDbg_CreateLowAlpha2Fmt, &gEnbVmd_CreateLowLevelAlpha2Flag);
    enb_tweaker_add_onoff(dbg_folder, kEnbStr_VmdDbg_CreateLowAlpha3Fmt, &gEnbVmd_CreateLowLevelAlpha3Flag);
    enb_tweaker_add_onoff(dbg_folder, kEnbStr_VmdDbg_CopyLowLevel1Fmt, &gEnbVmd_CopyLowLevel1Flag);
    enb_tweaker_add_onoff(dbg_folder, kEnbStr_VmdDbg_CopyLowLevel2Fmt, &gEnbVmd_CopyLowLevel2Flag);
    enb_tweaker_add_onoff(dbg_folder, kEnbStr_VmdDbg_CopyLowLevel3Fmt, &gEnbVmd_CopyLowLevel3Flag);
    enb_tweaker_add_int(dbg_folder, kEnbStr_VmdDbg_ReflMap2WidthFmt, &gEnbVmd_ReflMap2Width, 0, 128, 1, 0, dtor);
    enb_tweaker_add_int(dbg_folder, kEnbStr_VmdDbg_ReflMap2HeightFmt, &gEnbVmd_ReflMap2Height, 0, 128, 1, 0, dtor);
    enb_tweaker_add_onoff(dbg_folder, kEnbStr_VmdDbg_SpriteSplit0Fmt, &gEnbVmd_SpriteSplitFlag0);
    enb_tweaker_add_onoff(dbg_folder, kEnbStr_VmdDbg_SpriteSplit1Fmt, &gEnbVmd_SpriteSplitFlag1);
    enb_tweaker_add_onoff(dbg_folder, kEnbStr_VmdDbg_SpriteSplit2Fmt, &gEnbVmd_SpriteSplitFlag2);
    enb_tweaker_add_onoff(dbg_folder, kEnbStr_VmdDbg_SpriteSplit3Fmt, &gEnbVmd_SpriteSplitFlag3);
    enb_tweaker_add_onoff(dbg_folder, kEnbStr_VmdDbg_SpriteSplit4Fmt, &gEnbVmd_SpriteSplitFlag4);
    enb_tweaker_add_onoff(dbg_folder, kEnbStr_VmdDbg_SpriteSplit5Fmt, &gEnbVmd_SpriteSplitFlag5);
    enb_tweaker_add_onoff(dbg_folder, kEnbStr_VmdDbg_SpriteSplit6Fmt, &gEnbVmd_SpriteSplitFlag6);
    enb_tweaker_add_onoff(dbg_folder, kEnbStr_VmdDbg_SpriteSplit7Fmt, &gEnbVmd_SpriteSplitFlag7);
    enb_tweaker_add_onoff(dbg_folder, kEnbStr_VmdDbg_ShowVramFmt, &gEnbVmd_ShowVramDebugFlag);

    lmap_folder = EnbTweakerFolder_Create(root_folder, kEnbStr_VmdDbg_FolderLightmap);
    enb_tweaker_add_onoff(lmap_folder, kEnbStr_VmdDbg_LightmapObjClipFmt, &gEnbVmd_ObjClipDebugFlag);
    enb_tweaker_add_onoff(lmap_folder, kEnbStr_VmdDbg_LightmapPrimClipFmt, &gEnbVmd_PrimClipDebugFlag);
    enb_tweaker_add_onoff(lmap_folder, kEnbStr_VmdDbg_DrawStage2Fmt, &gEnbVmd_RenderStage2Flag);
    enb_tweaker_add_onoff(lmap_folder, kEnbStr_VmdDbg_DrawStage3Fmt, &gEnbVmd_RenderStage3Flag);

    shdw_folder = EnbTweakerFolder_Create(root_folder, kEnbStr_VmdDbg_FolderShadowMap);
    enb_tweaker_add_int(shdw_folder, kEnbStr_VmdDbg_ShadowIdFmt, &gEnbVmd_ShadowId, 0, 100, 1, 0, dtor);
    enb_tweaker_add_float(shdw_folder, kEnbStr_VmdDbg_ShadowNearFmt, &gEnbVmd_ShadowNearDist, 0, 0.0f, 100.0f, 0.1f, dtor);
    enb_tweaker_add_float(shdw_folder, kEnbStr_VmdDbg_ShadowFarFmt, &gEnbVmd_ShadowFarDist, 0, 0.0f, 100.0f, 0.1f, dtor);
    enb_tweaker_add_int(shdw_folder, kEnbStr_VmdDbg_ShadowMinZFmt, &gEnbVmd_ShadowMinZ, 0, 255, 1, 0, dtor);
    enb_tweaker_add_int(shdw_folder, kEnbStr_VmdDbg_ShadowMaxZFmt, &gEnbVmd_ShadowMaxZ, 0, 255, 1, 0, dtor);
    enb_tweaker_add_int(shdw_folder, kEnbStr_VmdDbg_ShadowBiasFmt, &gEnbVmd_ShadowBias, 0, 255, 1, 0, dtor);
    enb_tweaker_add_onoff(shdw_folder, kEnbStr_VmdDbg_ShadowVolClipFmt, &gEnbVmd_ShadowVolClipFlag);
    enb_tweaker_add_onoff(shdw_folder, kEnbStr_VmdDbg_ShadowLightClipFmt, &gEnbVmd_ShadowLightVolClip);

    lobj_folder = EnbTweakerFolder_Create(root_folder, kEnbStr_VmdDbg_FolderLightObj);
    enb_tweaker_add_onoff(lobj_folder, kEnbStr_VmdDbg_SearchCalcFmt, &gEnbVmd_CalcSearchLightFlag);
    enb_tweaker_add_onoff(lobj_folder, kEnbStr_VmdDbg_SearchDiffFmt, &gEnbVmd_SearchLightDiffuseFlag);
    enb_tweaker_add_onoff(lobj_folder, kEnbStr_VmdDbg_SearchSpecFmt, &gEnbVmd_SearchLightSpecularFlag);
    enb_tweaker_add_float(lobj_folder, kEnbStr_VmdDbg_SearchDiffRFmt, &gEnbVmd_SearchLightDiffR, 1, 0.0f, 255.0f, 1.0f, dtor);
    enb_tweaker_add_float(lobj_folder, kEnbStr_VmdDbg_SearchDiffGFmt, &gEnbVmd_SearchLightDiffG, 1, 0.0f, 255.0f, 1.0f, dtor);
    enb_tweaker_add_float(lobj_folder, kEnbStr_VmdDbg_SearchDiffBFmt, &gEnbVmd_SearchLightDiffB, 1, 0.0f, 255.0f, 1.0f, dtor);
    enb_tweaker_add_float(lobj_folder, kEnbStr_VmdDbg_SearchSpecRFmt, &gEnbVmd_SearchLightSpecR, 1, 0.0f, 255.0f, 1.0f, dtor);
    enb_tweaker_add_float(lobj_folder, kEnbStr_VmdDbg_SearchSpecGFmt, &gEnbVmd_SearchLightSpecG, 1, 0.0f, 255.0f, 1.0f, dtor);
    enb_tweaker_add_float(lobj_folder, kEnbStr_VmdDbg_SearchSpecBFmt, &gEnbVmd_SearchLightSpecB, 1, 0.0f, 255.0f, 1.0f, dtor);
    enb_tweaker_add_float(lobj_folder, kEnbStr_VmdDbg_SearchBrightFmt, &gEnbVmd_SearchLightBrightness, 1, 0.0f, 1000.0f, 1.0f, dtor);
    enb_tweaker_add_float(lobj_folder, kEnbStr_VmdDbg_SearchNearStartDFmt, &gEnbVmd_SearchLightNearStartDist, 0, 0.0f, 100.0f, 1.0f, dtor);
    enb_tweaker_add_float(lobj_folder, kEnbStr_VmdDbg_SearchNearEndDFmt, &gEnbVmd_SearchLightNearEndDist, 0, 0.0f, 100.0f, 1.0f, dtor);
    enb_tweaker_add_float(lobj_folder, kEnbStr_VmdDbg_SearchFarStartDFmt, &gEnbVmd_SearchLightFarStartDist, 0, 0.0f, 100.0f, 1.0f, dtor);
    enb_tweaker_add_float(lobj_folder, kEnbStr_VmdDbg_SearchFarEndDFmt, &gEnbVmd_SearchLightFarEndDist, 0, 0.0f, 100.0f, 1.0f, dtor);
    enb_tweaker_add_float(lobj_folder, kEnbStr_VmdDbg_SearchNearStartAFmt, &gEnbVmd_SearchLightNearStartAngle, 0, 0.0f, 1.0f, 0.01f, dtor);
    enb_tweaker_add_float(lobj_folder, kEnbStr_VmdDbg_SearchNearEndAFmt, &gEnbVmd_SearchLightNearEndAngle, 0, 0.0f, 1.0f, 0.01f, dtor);
    enb_tweaker_add_float(lobj_folder, kEnbStr_VmdDbg_SearchFarStartAFmt, &gEnbVmd_SearchLightFarStartAngle, 0, 0.0f, 1.0f, 0.01f, dtor);
    enb_tweaker_add_float(lobj_folder, kEnbStr_VmdDbg_SearchFarEndAFmt, &gEnbVmd_SearchLightFarEndAngle, 0, 0.0f, 1.0f, 0.01f, dtor);

    fog_folder = EnbTweakerFolder_Create(root_folder, kEnbStr_VmdDbg_FolderFog);
    enb_tweaker_add_onoff(fog_folder, kEnbStr_VmdDbg_FogEffectFmt, &gEnbVmd_EnableFogProjScale);
}

/* 0x00168720 */
EnbTweakerComboBox *EnbTweakerComboBox_Init(
    EnbTweakerComboBox *box,
    const char *fmt,
    s32 *target_val,
    const EnbTweakerOption *options,
    s32 option_count,
    s32 flag) {
    s32 idx;

    EnbTweakerIntItem_Init(box, fmt, &box->selected_idx, 0, option_count - 1, 1, flag);
    box->base.vtable = kEnbTweakerComboS32_Vtable;
    box->target_ptr = target_val;
    box->options = options;

    idx = -1;
    if (box->base.max_val >= 0) {
        s32 i;
        s32 cur = *target_val;

        for (i = 0; i <= box->base.max_val; i++) {
            if (cur == options[i].value) {
                idx = i;
                break;
            }
        }
    }
    box->selected_idx = idx;
    return box;
}

/* 0x001687E0 */
void *EnbTweakerComboBox_Alloc(u32 size, const char *tag) {
    enb_tweaker_ensure_arena(gEnbVmd_TweakerComboDtorNode);
    return EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3, (s32)size, tag);
}

/* 0x00168870 */
EnbTweakerComboBox *EnbTweakerComboBox_AddItem(
    EnbTweakerFolder *folder,
    const char *fmt,
    s32 *target_val,
    const EnbTweakerOption *options,
    s32 option_count,
    s32 flag) {
    EnbTweakerComboBox *box;

    enb_tweaker_ensure_arena(gEnbVmd_TweakerComboDtorNode);
    box = EnbMemoryArena_AllocInSlotTagged(&gEnbMemoryArena, 3, 0x74, kEnbStr_ComboBox_3);
    if (box != NULL) {
        s32 idx;

        EnbTweakerIntItem_Init(box, fmt, &box->selected_idx, 0, option_count - 1, 1, flag);
        box->base.vtable = kEnbTweakerComboS32_Vtable;
        box->target_ptr = target_val;
        box->options = options;

        idx = -1;
        if (box->base.max_val >= 0) {
            s32 i;
            s32 cur = *target_val;

            for (i = 0; i <= box->base.max_val; i++) {
                if (cur == options[i].value) {
                    idx = i;
                    break;
                }
            }
        }
        box->selected_idx = idx;
    }
    folder->vtable->add_item(folder, box, 1);
    return box;
}

/* 0x0016F9A0 */
void EnbMenu_TexPreview_InitDefaults(void *panel_raw) {
    EnbTexPreviewTweaker *panel = panel_raw;
    panel->visible = 0U;
    panel->pos_x = 64;
    panel->pos_y = 64;
    panel->disp_w = 128;
    panel->disp_h = 128;
    panel->tex_w = 256;
    panel->tex_h = 256;
    panel->color_r = 0x80U;
    panel->color_g = 0x80U;
    panel->color_b = 0x80U;
    panel->tbp_mode = 0;
    panel->tbp = 0;
    panel->psm = 0;
    panel->color_comp = 1U;
    panel->tex_func = 0U;
    panel->cbp = 0;
    panel->cpsm = 0;
    panel->clut_mode = 0U;
    panel->clut_load_ctrl = 1U;
    panel->csa = 0U;
}

/* 0x0016FA10 */
void EnbMenu_TexPreview_BuildTweaker(void *panel_raw) {
    EnbTexPreviewTweaker *panel = panel_raw;
    EnbTweakerFolder *panel_folder;
    EnbTweakerFolder *tex_folder;
    EnbTweakerFolder *clut_folder;
    EnbTweakerFolder *spr_folder;
    void *dtor = &gEnbVramViewer_ArenaAtexitNode;

    EnbMenu_TexPreview_InitDefaults(panel);
    panel_folder = panel_raw;

    enb_tweaker_add_combo_item(
        panel_folder,
        kEnbStr_TexDbg_ShowFmt,
        &panel->visible,
        kEnbDebug_OnOffOptions,
        1,
        kEnbStr_ComboBox,
        &kEnbDebugComboBox_Vtable,
        1);

    tex_folder = EnbTweakerFolder_Create(panel_folder, kEnbStr_TexDbg_FolderTexInfo);
    enb_tweaker_add_combo_item(
        tex_folder,
        kEnbStr_TexDbg_TbpModeFmt,
        &panel->tbp_mode,
        kEnbTexOpt_TbpMode,
        2,
        kEnbStr_ComboBox_3,
        kEnbTweakerComboS32_Vtable,
        0);
    enb_tweaker_add_int(tex_folder, kEnbStr_TBP_d, &panel->tbp, 0, 0x1FFC0, 32, 1, dtor);
    enb_tweaker_add_combo_item(
        tex_folder,
        kEnbStr_TexDbg_PixelStorageFmt,
        &panel->psm,
        kEnbTexOpt_PixelFormat,
        12,
        kEnbStr_ComboBox_3,
        kEnbTweakerComboS32_Vtable,
        0);
    enb_tweaker_add_combo_item(
        tex_folder,
        kEnbStr_TexDbg_ColorCompFmt,
        &panel->color_comp,
        kEnbTexOpt_ColorComponent,
        1,
        kEnbStr_ComboBox_4,
        kEnbTweakerComboU8_Vtable,
        1);
    enb_tweaker_add_combo_item(
        tex_folder,
        kEnbStr_TexDbg_TexFuncFmt,
        &panel->tex_func,
        kEnbTexOpt_TexFunction,
        3,
        kEnbStr_ComboBox_4,
        kEnbTweakerComboU8_Vtable,
        1);
    enb_tweaker_add_int(tex_folder, kEnbStr_TexDbg_TexSizeXFmt, &panel->tex_w, 64, 1008, 4, 0, dtor);
    enb_tweaker_add_int(tex_folder, kEnbStr_TexDbg_TexSizeYFmt, &panel->tex_h, 64, 1008, 4, 0, dtor);

    clut_folder = EnbTweakerFolder_Create(tex_folder, kEnbStr_TexDbg_FolderClutInfo);
    enb_tweaker_add_int(clut_folder, kEnbStr_CBP_d, &panel->cbp, 0, 0x1FFC0, 1, 1, dtor);
    enb_tweaker_add_combo_item(
        clut_folder,
        kEnbStr_TexDbg_ClutStorageFmt,
        &panel->cpsm,
        kEnbTexOpt_ClutFormat,
        2,
        kEnbStr_ComboBox_3,
        kEnbTweakerComboS32_Vtable,
        0);
    enb_tweaker_add_combo_item(
        clut_folder,
        kEnbStr_TexDbg_ClutModeFmt,
        &panel->clut_mode,
        kEnbTexOpt_ClutStorageMode,
        1,
        kEnbStr_ComboBox_4,
        kEnbTweakerComboU8_Vtable,
        1);
    enb_tweaker_add_combo_item(
        clut_folder,
        kEnbStr_TexDbg_LoadCtrlFmt,
        &panel->clut_load_ctrl,
        kEnbTexOpt_ClutLoadCtrl,
        5,
        kEnbStr_ComboBox_4,
        kEnbTweakerComboU8_Vtable,
        1);
    enb_tweaker_add_u8(clut_folder, kEnbStr_CSA_d, &panel->csa, 0, 31, 1, 1, dtor);

    spr_folder = EnbTweakerFolder_Create(panel_folder, kEnbStr_TexDbg_FolderSpriteInfo);
    enb_tweaker_add_int(spr_folder, kEnbStr_TexDbg_DispPosXFmt, &panel->pos_x, -2047, 2048, 16, 0, dtor);
    enb_tweaker_add_int(spr_folder, kEnbStr_TexDbg_DispPosYFmt, &panel->pos_y, -2047, 2048, 16, 0, dtor);
    enb_tweaker_add_int(spr_folder, kEnbStr_TexDbg_DispSizeXFmt, &panel->disp_w, 16, 1024, 16, 1, dtor);
    enb_tweaker_add_int(spr_folder, kEnbStr_TexDbg_DispPosYFmt, &panel->disp_h, 16, 1024, 16, 1, dtor);
    enb_tweaker_add_u8(spr_folder, kEnbStr_TexDbg_ColorRFmt, &panel->color_r, 0, 255, 1, 1, dtor);
    enb_tweaker_add_u8(spr_folder, kEnbStr_TexDbg_ColorGFmt, &panel->color_g, 0, 255, 1, 1, dtor);
    enb_tweaker_add_u8(spr_folder, kEnbStr_TexDbg_ColorBFmt, &panel->color_b, 0, 255, 1, 1, dtor);
}
