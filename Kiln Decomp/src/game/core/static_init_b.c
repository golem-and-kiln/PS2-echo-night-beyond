/* Static C++ global constructors (__sinit) for menu, actor, ghost, render, and save modules (0x0029BCF0..0x0029F020). */

#include "core/static_init_b.h"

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

static void enb_sinit_copy_ptmf(const void *dst_raw, const void *src_raw) {
    EnbSinitPtmfSlot *dst = (EnbSinitPtmfSlot *)(uptr)dst_raw;
    const EnbSinitPtmfSlot *src = src_raw;
    *dst = *src;
}

static void enb_sinit_store_f32(const void *dst_raw, f32 val) {
    f32 *dst = (f32 *)(uptr)dst_raw;
    *dst = val;
}

static void enb_sinit_store_ptr(void *dst_raw, const void *ptr_val) {
    const void **dst = dst_raw;
    *dst = ptr_val;
}

/* 0x0029BCF0: GallerySub state preset PTMFs */
void EnbSinit_InitGallerySubPresets(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_2327, kEnbRoData_Table_723);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2328, kEnbRoData_Table_724);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2329, kEnbRoData_Table_725);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2330, kEnbRoData_Table_726);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2331, kEnbRoData_Table_727);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2332, gEnbGp_State_41);
}

/* 0x0029BDF0: CursorGrid, ListSlot, and GridBox step PTMFs */
void EnbSinit_InitMenuGridStepHandlers(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_2337, kEnbRoData_Table_730);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2338, kEnbRoData_Table_731);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2339, kEnbRoData_Table_732);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2340, kEnbRoData_Table_733);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2341, kEnbRoData_Table_734);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2342, kEnbRoData_Table_735);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2343, kEnbRoData_Table_736);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2344, kEnbRoData_Table_737);
}

/* 0x0029BF30: Fallback menu texture box, atexit dtor, and TitleViewport PTMF */
void EnbSinit_InitMenuFallbackBoxAndPtmf(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_2346, kEnbRoData_Table_747);
    enb_sinit_store_ptr(gEnbBss_Buffer_451, gEnbData_Table_365);
    CRT__memset(gEnbBss_Buffer_452, 0, 0x40U);
    CRT__memset(&gEnbBss_Buffer_451[0xB8], 0, 0x30U);
    EnbMenuTexEntry_BindSlot(gEnbBss_Buffer_451, &gEnbBss_Buffer_451[0xB8], gEnbBss_Buffer_452);
    Crt_InternalHelper_103(gEnbBss_Buffer_451, &EnbMainGameCamScene_Destroy, gEnbBss_Buffer_450);
    enb_sinit_store_ptr(gEnbBss_Buffer_453, gEnbData_Table_381);
}

/* 0x0029BFE0: MenuWidget layout and position PTMFs */
void EnbSinit_InitMenuWidgetLayoutHandlers(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_2352, kEnbRoData_Table_771);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2353, kEnbRoData_Table_772);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2354, kEnbRoData_Table_773);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2355, kEnbRoData_Table_774);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2356, kEnbRoData_Table_775);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2357, kEnbRoData_Table_776);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2358, kEnbRoData_Table_777);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2359, kEnbRoData_Table_778);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2360, kEnbRoData_Table_779);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2361, kEnbRoData_Table_780);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2362, kEnbRoData_Table_781);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2363, kEnbRoData_Table_782);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2364, kEnbRoData_Table_783);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2365, kEnbRoData_Table_784);
}

/* 0x0029C270: OverlayFont GhostCam preset PTMFs */
void EnbSinit_InitOverlayFontCamPresets(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_2367, kEnbRoData_Table_804);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2368, kEnbRoData_Table_805);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2369, kEnbRoData_Table_806);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2370, gEnbGp_State_41);
}

/* 0x0029C320: HelmetRenderUnit, GhostModelNode, and WorldVoiceSub PTMFs plus visor floats */
void EnbSinit_InitHelmetAndVisorHandlers(void) {
    gEnbBss_Buffer_503 = 0;
    gEnbBss_Buffer_506 = 0;
    enb_sinit_store_f32(&gEnbBss_Buffer_507, 1.0f);
    enb_sinit_store_f32(&gEnbBss_Buffer_504, -0.056779f);
    enb_sinit_store_f32(&gEnbBss_Buffer_505, -1.118724f);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2375, kEnbRoData_Table_808);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2376, gEnbGp_State_41);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2377, kEnbRoData_Table_811);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2378, kEnbRoData_Table_812);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2379, kEnbRoData_Table_813);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2380, kEnbRoData_Table_814);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2381, kEnbRoData_Table_815);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2382, kEnbRoData_Table_816);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2383, gEnbGp_State_41);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2385, kEnbRoData_Table_822);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2386, kEnbRoData_Table_823);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2387, kEnbRoData_Table_824);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2388, kEnbRoData_Table_825);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2389, kEnbRoData_Table_826);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2390, gEnbGp_State_41);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2391, gEnbGp_State_41);
}

/* 0x0029C660: Character command default null PTMF */
void EnbSinit_InitCharaCmdHandler(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_2398, gEnbGp_State_41);
}

/* 0x0029C690: PlayerCoord state PTMFs and reset flag */
void EnbSinit_InitPlayerCoordHandlers(void) {
    gEnbBss_Buffer_531 = 0;
    enb_sinit_copy_ptmf(kEnbRoData_Table_2410, kEnbRoData_Table_868);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2411, kEnbRoData_Table_869);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2412, kEnbRoData_Table_870);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2413, kEnbRoData_Table_871);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2414, kEnbRoData_Table_872);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2415, kEnbRoData_Table_873);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2416, kEnbRoData_Table_874);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2417, kEnbRoData_Table_875);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2418, kEnbRoData_Table_876);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2419, kEnbRoData_Table_877);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2420, gEnbGp_State_41);
}

/* 0x0029C880: PlayerActManipulator default PTMF and state flag */
void EnbSinit_InitPlayerActManipulator(void) {
    gEnbBss_Buffer_537 = 0;
    enb_sinit_copy_ptmf(kEnbRoData_Table_2424, gEnbGp_State_41);
}

/* 0x0029C8C0: Small item menu command default null PTMF */
void EnbSinit_InitSmallItemMenuCmd(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_2434, gEnbGp_State_41);
}

/* 0x0029C8F0: VoiceScene slot cleanup PTMF */
void EnbSinit_InitVoiceSceneHandlers(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_2440, kEnbRoData_Table_923);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2441, gEnbGp_State_41);
}

/* 0x0029C950: PreviewScene view-entry PTMF and scale factor */
void EnbSinit_InitPreviewSceneHandlers(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_2448, kEnbRoData_Table_929);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2449, gEnbGp_State_41);
    enb_sinit_store_f32(gEnbBss_Buffer_942, 1.0f);
}

/* 0x0029C9B0: No-op static initializer for map/monitor camera module */
void EnbSinit_InitMapMdlNoop(void) {
    /* Empty static initializer. */
}

/* 0x0029C9C0: TitleSceneMgr choice slot PTMFs */
void EnbSinit_InitTitleSceneChoiceHandlers(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_2490, kEnbRoData_Table_954);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2491, kEnbRoData_Table_955);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2492, kEnbRoData_Table_956);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2493, kEnbRoData_Table_957);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2494, kEnbRoData_Table_958);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2495, kEnbRoData_Table_959);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2496, kEnbRoData_Table_960);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2497, kEnbRoData_Table_961);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2498, kEnbRoData_Table_962);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2499, gEnbGp_State_41);
}

/* 0x0029CB70: VisionPolygScene fade PTMF */
void EnbSinit_InitVisionPolygFadeHandlers(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_2501, gEnbGp_State_41);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2503, kEnbRoData_Table_996);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2504, gEnbGp_State_41);
}

/* 0x0029CC10: Scene script command PTMFs */
void EnbSinit_InitSceneScriptCmdHandlers(void) {
    enb_sinit_copy_ptmf(gEnbBss_Buffer_608, kEnbRoData_Table_999);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_609, kEnbRoData_Table_1000);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_610, kEnbRoData_Table_1001);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_611, kEnbRoData_Table_1002);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_612, kEnbRoData_Table_1003);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_613, kEnbRoData_Table_1004);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_614, kEnbRoData_Table_1005);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_615, kEnbRoData_Table_1006);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_616, kEnbRoData_Table_1007);
}

/* 0x0029CD80: GhostCamView preset thunk PTMFs */
void EnbSinit_InitGhostCamPresetThunks(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_2518, kEnbRoData_Table_1016);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2519, kEnbRoData_Table_1017);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2520, kEnbRoData_Table_1018);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2521, kEnbRoData_Table_1019);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2522, kEnbRoData_Table_1020);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2523, kEnbRoData_Table_1021);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2524, kEnbRoData_Table_1022);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2525, kEnbRoData_Table_1023);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2526, kEnbRoData_Table_1024);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2527, kEnbRoData_Table_1025);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2528, kEnbRoData_Table_1026);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2529, kEnbRoData_Table_1027);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2530, kEnbRoData_Table_1028);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2531, kEnbRoData_Table_1029);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2532, kEnbRoData_Table_1030);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2533, kEnbRoData_Table_1031);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2534, gEnbGp_State_41);
}

/* 0x0029D0D0: SolarPanelScene PTMFs and camera/angle constants */
void EnbSinit_InitSolarPanelSceneState(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_2537, kEnbRoData_Table_1035);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2538, kEnbRoData_Table_1036);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2539, gEnbGp_State_41);
    enb_sinit_store_f32(&gEnbBss_Buffer_623, 1.0f);
    enb_sinit_store_f32(&gEnbBss_Buffer_620, -9.4f);
    enb_sinit_store_f32(&gEnbBss_Buffer_621, -6.4f);
    enb_sinit_store_f32(&gEnbBss_Buffer_622, 22.0f);
    gEnbBss_Buffer_618 = 0;
    gEnbBss_Buffer_619 = -118.7f * kEnbMath_DegToRadF32;
}

/* 0x0029D1D0: GhostModelObj motion and action message PTMFs */
void EnbSinit_InitGhostModelObjHandlers(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_2549, kEnbRoData_Table_1042);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2550, kEnbRoData_Table_1043);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2551, gEnbGp_State_41);
}

/* 0x0029D250: GhostStrategy and GhostGoalFollow PTMFs */
void EnbSinit_InitGhostStrategyHandlers(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_2555, kEnbRoData_Table_1052);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2556, gEnbGp_State_41);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2557, kEnbRoData_Table_1055);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2558, gEnbGp_State_41);
}

/* 0x0029D310: GhostScrCmd and ScriptVm handler PTMFs */
void EnbSinit_InitGhostScriptCmdHandlers(void) {
    enb_sinit_copy_ptmf(gEnbBss_Buffer_641, kEnbRoData_Table_1067);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_642, kEnbRoData_Table_1068);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_643, kEnbRoData_Table_1069);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_644, kEnbRoData_Table_1070);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_645, kEnbRoData_Table_1071);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_646, kEnbRoData_Table_1072);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_647, kEnbRoData_Table_1073);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_648, kEnbRoData_Table_1074);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_649, kEnbRoData_Table_1075);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_650, kEnbRoData_Table_1076);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_651, kEnbRoData_Table_1077);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_652, kEnbRoData_Table_1078);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_653, kEnbRoData_Table_1079);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_654, kEnbRoData_Table_1080);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_655, kEnbRoData_Table_1081);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_656, kEnbRoData_Table_1082);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_657, kEnbRoData_Table_1083);
}

/* 0x0029D650: Suit visor default name and degree-to-radian angles */
void EnbSinit_InitSuitVisorAngles(void) {
    EnbName32 visor_name;
    EnbName32 *formatted;
    EnbName32 *dst_name = (EnbName32 *)(uptr)kEnbRoData_Table_2584;

    formatted = EnbName32_FormatArg(&visor_name, kEnbStr_c_e000);
    *dst_name = *formatted;
    enb_sinit_store_f32(kEnbRoData_Table_2585, 90.0f * kEnbMath_DegToRadF32);
    enb_sinit_store_f32(kEnbRoData_Table_2586, -30.0f * kEnbMath_DegToRadF32);
    enb_sinit_store_f32(kEnbRoData_Table_2587, 30.0f * kEnbMath_DegToRadF32);
}

/* 0x0029D720: VmdScissorRig and VmdPolySplit static fallback instances and atexit dtors */
void EnbSinit_InitVmdPolySplitFallbacks(void) {
    gEnbBss_Buffer_674 = 0U;
    gEnbBss_Buffer_675 = 0U;
    enb_sinit_store_ptr(gEnbBss_Buffer_673, gEnbData_Table_534);
    Crt_InternalHelper_103(gEnbBss_Buffer_673, &EnbVmdScissorRig_Destroy, gEnbBss_Buffer_672);
    gEnbBss_Buffer_678 = 0U;
    gEnbBss_Buffer_679 = 0U;
    enb_sinit_store_ptr(gEnbBss_Buffer_677, gEnbData_Table_532);
    gEnbBss_Buffer_682 = 1U;
    enb_sinit_store_f32(&gEnbBss_Buffer_680, 1.0f);
    enb_sinit_store_f32(&gEnbBss_Buffer_681, 1.0f);
    Crt_InternalHelper_103(gEnbBss_Buffer_677, &EnbVmdPolySplitSubC_Destroy, gEnbBss_Buffer_676);
    gEnbBss_Buffer_685 = 0U;
    gEnbBss_Buffer_686 = 0U;
    enb_sinit_store_ptr(gEnbBss_Buffer_684, gEnbData_Table_531);
    gEnbBss_Buffer_689 = 1U;
    enb_sinit_store_f32(&gEnbBss_Buffer_687, 1.0f);
    enb_sinit_store_f32(&gEnbBss_Buffer_688, 1.0f);
    Crt_InternalHelper_103(gEnbBss_Buffer_684, &EnbVmdPolySplitSubB_Destroy, gEnbBss_Buffer_683);
    gEnbBss_Buffer_692 = 0U;
    enb_sinit_store_ptr(gEnbBss_Buffer_691, gEnbData_Table_529);
    gEnbBss_Buffer_693 = 0U;
    Crt_InternalHelper_103(gEnbBss_Buffer_691, &EnbVmdPolySplitBase_Destroy, gEnbBss_Buffer_690);
    gEnbBss_Buffer_696 = 0U;
    gEnbBss_Buffer_697 = 0U;
    enb_sinit_store_ptr(&gEnbVmd_DebugLightSnapshot, gEnbData_Table_530);
    enb_sinit_store_f32(&gEnbBss_Buffer_698, 1.0f);
    enb_sinit_store_f32(&gEnbBss_Buffer_699, 1.0f);
    gEnbBss_Buffer_700 = 0U;
    Crt_InternalHelper_103(&gEnbVmd_DebugLightSnapshot, &EnbVmdPolySplitSubA_Destroy, gEnbBss_Buffer_694);
}

/* 0x0029D8C0: Construct VoiceBankCtrl identity pointer array */
void EnbSinit_InitVoiceBankIdentityArray(void) {
    CRT____construct_array(gEnbBss_Buffer_704, &EnbVoiceBankCtrl_IdentityPtr, NULL, 0x10, 2);
}

/* 0x0029D8E0: GhostAimIk basis matrices and yaw/pitch evaluator PTMFs */
void EnbSinit_InitGhostAimIkBasisAndHandlers(void) {
    kEnbRoData_Table_2600[0] = 0U;
    kEnbRoData_Table_2601[0] = 0U;
    enb_sinit_store_f32(kEnbRoData_Table_2599, 1.0f);
    kEnbRoData_Table_2602[0] = 0U;
    kEnbRoData_Table_2603[0] = 0U;
    enb_sinit_store_f32(kEnbRoData_Table_2604, 1.0f);
    kEnbRoData_Table_2605[0] = 0U;
    kEnbRoData_Table_2606[0] = 0U;
    kEnbRoData_Table_2607[0] = 0U;
    kEnbRoData_Table_2608[0] = 0U;
    enb_sinit_store_f32(kEnbRoData_Table_2609, 1.0f);
    kEnbRoData_Table_2610[0] = 0U;
    kEnbRoData_Table_2611[0] = 0U;
    kEnbRoData_Table_2612[0] = 0U;
    kEnbRoData_Table_2613[0] = 0U;
    enb_sinit_store_f32(kEnbRoData_Table_2614, 1.0f);
    enb_sinit_store_f32(kEnbRoData_Table_2618, 1.0f);
    kEnbRoData_Table_2615[0] = 0U;
    kEnbRoData_Table_2616[0] = 0U;
    kEnbRoData_Table_2617[0] = 0U;
    enb_sinit_store_f32(kEnbRoData_Table_2622, 1.0f);
    enb_sinit_store_f32(kEnbRoData_Table_2619, 1.0f);
    kEnbRoData_Table_2620[0] = 0U;
    kEnbRoData_Table_2621[0] = 0U;
    enb_sinit_store_f32(kEnbRoData_Table_2626, 1.0f);
    kEnbRoData_Table_2623[0] = 0U;
    enb_sinit_store_f32(kEnbRoData_Table_2624, 1.0f);
    kEnbRoData_Table_2625[0] = 0U;
    enb_sinit_store_f32(kEnbRoData_Table_2630, 1.0f);
    enb_sinit_store_f32(kEnbRoData_Table_2629, 1.0f);
    kEnbRoData_Table_2627[0] = 0U;
    kEnbRoData_Table_2628[0] = 0U;
    enb_sinit_copy_ptmf(gEnbBss_Buffer_707, kEnbRoData_Table_1125);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_708, kEnbRoData_Table_1126);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_709, kEnbRoData_Table_1127);
}

/* 0x0029DA60: PastVisionTask slot-posting PTMFs */
void EnbSinit_InitPastVisionTaskHandlers(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_2640, kEnbRoData_Table_1163);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2641, kEnbRoData_Table_1164);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2642, kEnbRoData_Table_1165);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2643, kEnbRoData_Table_1166);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2644, kEnbRoData_Table_1167);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2645, kEnbRoData_Table_1168);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2646, kEnbRoData_Table_1169);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2647, kEnbRoData_Table_1170);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2648, kEnbRoData_Table_1171);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2649, gEnbGp_State_41);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2650, kEnbRoData_Table_1172);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2651, kEnbRoData_Table_1173);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2652, kEnbRoData_Table_1174);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2653, gEnbGp_State_41);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2654, kEnbRoData_Table_1176);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2655, kEnbRoData_Table_1177);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2656, kEnbRoData_Table_1178);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2657, kEnbRoData_Table_1179);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2658, kEnbRoData_Table_1180);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2659, gEnbGp_State_41);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2660, kEnbRoData_Table_1181);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2661, kEnbRoData_Table_1182);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2662, kEnbRoData_Table_1183);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2663, kEnbRoData_Table_1184);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2664, kEnbRoData_Table_1185);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2665, gEnbGp_State_41);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2666, kEnbRoData_Table_1186);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2667, kEnbRoData_Table_1187);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2668, kEnbRoData_Table_1188);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2669, kEnbRoData_Table_1189);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2670, gEnbGp_State_41);
}

/* 0x0029E0F0: PastVisionDebug cancel command PTMF */
void EnbSinit_InitPastVisionDebugHandlers(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_2677, kEnbRoData_Table_1190);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2678, gEnbGp_State_41);
}

/* 0x0029E150: GhostFilterSub PTMFs and filter parameter floats */
void EnbSinit_InitGhostFilterSubState(void) {
    enb_sinit_store_f32(&gEnbBss_Buffer_728, -0.08f);
    enb_sinit_store_f32(&gEnbBss_Buffer_729, 2.85f);
    enb_sinit_store_f32(&gEnbBss_Buffer_733, 1.0f);
    enb_sinit_store_f32(gEnbBss_Buffer_730, -2.5f);
    enb_sinit_store_f32(gEnbBss_Buffer_731, -2.4f);
    enb_sinit_store_f32(gEnbBss_Buffer_732, 2.6f);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2681, kEnbRoData_Table_1195);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2682, kEnbRoData_Table_1196);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2683, gEnbGp_State_41);
}

/* 0x0029E230: WaterTank GhostFilterAlt reset/cancel PTMF */
void EnbSinit_InitWaterTankSceneHandlers(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_2691, kEnbRoData_Table_1205);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2692, gEnbGp_State_41);
}

/* 0x0029E290: EventSceneMgr menu dispatch/cancel PTMFs */
void EnbSinit_InitEventSceneMenuHandlers(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_2696, kEnbRoData_Table_1209);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2697, kEnbRoData_Table_1210);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2698, gEnbGp_State_41);
}

/* 0x0029E310: GhostFilter framebuffer page metrics and 256-entry ScreenColor LUT */
void EnbSinit_InitGhostFilterFrameLut(void) {
    s32 width = (s32)kEnbRoData_Table_1213[0];
    s32 height = (s32)kEnbRoData_Table_1214[0];
    u32 rem = (u32)width & 0x3FU;
    u32 round_flag = (width < 0 && rem != 0U) ? (u32)(rem - 0x40U) : rem;
    s32 page_w = ((width >= 0) ? (width >> 6) : ((width + 63) >> 6)) + ((round_flag > 0U) ? 1 : 0);
    s32 color_size;
    s32 page_offset;

    gEnbBss_Buffer_741 = page_w;
    color_size = (s32)EnbGs_CalcColorBufferSize((u32)width, (u32)height, (u32)gEnbBss_Buffer_740);
    page_offset = ((color_size + 0x1FFF) >= 0) ? ((color_size + 0x1FFF) >> 13) : ((color_size + 0x3FFE) >> 13);
    gEnbBss_Buffer_742 = (s32)kEnbRoData_Table_1215[0] + page_offset;
    CRT____construct_array(gEnbBss_Buffer_749, &EnbScreenColor_Construct, NULL, 4, 0x100);
}

/* 0x0029E3C0: Elevator GhostRegionScene cancel PTMF */
void EnbSinit_InitElevatorSceneHandlers(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_2709, kEnbRoData_Table_1221);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2710, gEnbGp_State_41);
}

/* 0x0029E420: Plant GhostFilterContainer reset PTMF */
void EnbSinit_InitPlantSceneHandlers(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_2713, kEnbRoData_Table_1225);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2714, gEnbGp_State_41);
}

/* 0x0029E480: No-op static initializer for PC monitor scene module */
void EnbSinit_InitPcMonitorSceneNoop(void) {
    /* Empty static initializer. */
}

/* 0x0029E490: MainGameSub prompt/card/overlay PTMFs */
void EnbSinit_InitMainGameSubHandlers(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_2723, kEnbRoData_Table_1246);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2724, kEnbRoData_Table_1247);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2725, kEnbRoData_Table_1248);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2726, kEnbRoData_Table_1249);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2727, kEnbRoData_Table_1250);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2728, gEnbGp_State_41);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2730, kEnbRoData_Table_1251);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2731, kEnbRoData_Table_1252);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2732, kEnbRoData_Table_1253);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2733, gEnbGp_State_41);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2735, kEnbRoData_Table_1275);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2736, kEnbRoData_Table_1276);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2737, kEnbRoData_Table_1277);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2738, kEnbRoData_Table_1278);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2739, kEnbRoData_Table_1279);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2740, kEnbRoData_Table_1280);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2741, kEnbRoData_Table_1281);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2742, kEnbRoData_Table_1282);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2743, gEnbGp_State_41);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2745, kEnbRoData_Table_1300);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2746, kEnbRoData_Table_1301);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2747, kEnbRoData_Table_1302);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2748, gEnbGp_State_41);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2750, kEnbRoData_Table_1303);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2751, kEnbRoData_Table_1304);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2752, kEnbRoData_Table_1305);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2753, gEnbGp_State_41);
}

/* 0x0029EA30: PssSyncMemCard owned buffers, headers, timestamps, and task hosts */
void EnbSinit_InitPssSyncMemCardState(void) {
    EnbSinitMcSlotTimestamp12 *ts_slots = (EnbSinitMcSlotTimestamp12 *)(void *)gEnbBss_Buffer_788;
    s32 i;

    gEnbBss_Buffer_778 = 0;
    gEnbBss_Buffer_779 = 0;
    enb_sinit_store_ptr(gEnbBss_Buffer_777, kEnbSceneLinkCursor_Vtable);
    gEnbBss_Buffer_780 = 0U;
    Crt_InternalHelper_103(gEnbBss_Buffer_777, &EnbOwnedMemBuf_Destroy, gEnbBss_Buffer_776);
    CRT____construct_array(gEnbBss_Buffer_783, &EnbMcHeader_Init, NULL, 0x120, 2);
    EnbMcDir_Reset(gEnbBss_Buffer_786);
    EnbSceneRenderTint_InitDefaults((EnbSceneRenderTint *)(void *)gEnbBss_Buffer_787);
    for (i = 0; i < 140; i++) {
        EnbMcSlotTimestamp_Reset(&ts_slots[i]);
    }
    EnbMcTaskHost_Construct(gEnbBss_Buffer_791, NULL, NULL);
    Crt_InternalHelper_103(gEnbBss_Buffer_791, &EnbMcTaskHost_Destroy, gEnbBss_Buffer_790);
    EnbMcTaskHost_Construct(gEnbBss_Buffer_794, (const void *)(uptr)1, NULL);
    Crt_InternalHelper_103(gEnbBss_Buffer_794, &EnbMcTaskHost_Destroy, gEnbBss_Buffer_793);
}

/* 0x0029EB50: Shader PRNG seed and capacitor radian constants */
void EnbSinit_InitCapacitorAndShaderPrng(void) {
    gEnbBss_Buffer_796 = 0;
    kEnbRoData_Table_2786 = 100.0f * kEnbMath_DegToRadF32;
    kEnbRoData_Table_2787 = -200.0f * kEnbMath_DegToRadF32;
}

/* 0x0029EB90: ShaderBScene reveal PTMFs and float parameters */
void EnbSinit_InitShaderBSceneHandlers(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_2802, kEnbRoData_Table_1357);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2803, kEnbRoData_Table_1358);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2804, kEnbRoData_Table_1359);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2805, kEnbRoData_Table_1360);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2806, gEnbGp_State_41);
    enb_sinit_store_f32(gEnbBss_Buffer_943, 1.0f);
    enb_sinit_store_f32(gEnbBss_Buffer_798, -0.0f);
    enb_sinit_store_f32(gEnbBss_Buffer_799, -2.4f);
    enb_sinit_store_f32(gEnbBss_Buffer_800, 5.1f);
}

/* 0x0029ECA0: ScriptVm default no-op PTMFs */
void EnbSinit_InitScriptVmNoopHandlers(void) {
    enb_sinit_copy_ptmf(gEnbBss_Buffer_802, kEnbRoData_Table_1373);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_803, kEnbRoData_Table_1374);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_804, kEnbRoData_Table_1375);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_805, kEnbRoData_Table_1376);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_806, kEnbRoData_Table_1377);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_807, kEnbRoData_Table_1378);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_808, kEnbRoData_Table_1379);
    enb_sinit_copy_ptmf(gEnbBss_Buffer_809, kEnbRoData_Table_1380);
}

/* 0x0029EDE0: PssMovieSub active/idle command PTMFs */
void EnbSinit_InitPssMovieSubHandlers(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_2817, kEnbRoData_Table_1387);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2818, kEnbRoData_Table_1388);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2819, gEnbGp_State_41);
}

/* 0x0029EE60: EndingScene and EndingSceneMgr phase PTMFs */
void EnbSinit_InitEndingSceneHandlers(void) {
    enb_sinit_copy_ptmf(kEnbRoData_Table_2822, kEnbRoData_Table_1389);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2823, gEnbGp_State_41);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2825, kEnbRoData_Table_1390);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2826, kEnbRoData_Table_1391);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2827, kEnbRoData_Table_1392);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2828, kEnbRoData_Table_1393);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2829, kEnbRoData_Table_1394);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2830, kEnbRoData_Table_1395);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2831, kEnbRoData_Table_1396);
    enb_sinit_copy_ptmf(kEnbRoData_Table_2832, gEnbGp_State_41);
}

/* 0x0029F020: WorldCam PRNG seed and angular step constants */
void EnbSinit_InitWorldCamPrngAndAngles(void) {
    gEnbBss_Buffer_910 = 0;
    enb_sinit_store_f32(kEnbRoData_Table_1401, 1.8f * kEnbMath_DegToRadF32);
    enb_sinit_store_f32(kEnbRoData_Table_1402, 14.0f * kEnbMath_DegToRadF32);
}
