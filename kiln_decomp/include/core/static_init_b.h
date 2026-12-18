#ifndef CORE_STATIC_INIT_B_H
#define CORE_STATIC_INIT_B_H

#include "common.h"
#include "types/all_types.h"

/* 12-byte C++ pointer-to-member-function slot (PS2 EE ABI layout). */
typedef struct EnbSinitPtmfSlot {
    s32 delta;
    s32 vtable_offset;
    u32 fn_addr;
} EnbSinitPtmfSlot;

/* 12-byte memory-card slot timestamp entry. */
typedef struct EnbSinitMcSlotTimestamp12 {
    u8 bytes[0x0C];
} EnbSinitMcSlotTimestamp12;

void EnbSinit_InitGallerySubPresets(void); /* 0x0029BCF0 */
void EnbSinit_InitMenuGridStepHandlers(void); /* 0x0029BDF0 */
void EnbSinit_InitMenuFallbackBoxAndPtmf(void); /* 0x0029BF30 */
void EnbSinit_InitMenuWidgetLayoutHandlers(void); /* 0x0029BFE0 */
void EnbSinit_InitOverlayFontCamPresets(void); /* 0x0029C270 */
void EnbSinit_InitHelmetAndVisorHandlers(void); /* 0x0029C320 */
void EnbSinit_InitCharaCmdHandler(void); /* 0x0029C660 */
void EnbSinit_InitPlayerCoordHandlers(void); /* 0x0029C690 */
void EnbSinit_InitPlayerActManipulator(void); /* 0x0029C880 */
void EnbSinit_InitSmallItemMenuCmd(void); /* 0x0029C8C0 */
void EnbSinit_InitVoiceSceneHandlers(void); /* 0x0029C8F0 */
void EnbSinit_InitPreviewSceneHandlers(void); /* 0x0029C950 */
void EnbSinit_InitMapMdlNoop(void); /* 0x0029C9B0 */
void EnbSinit_InitTitleSceneChoiceHandlers(void); /* 0x0029C9C0 */
void EnbSinit_InitVisionPolygFadeHandlers(void); /* 0x0029CB70 */
void EnbSinit_InitSceneScriptCmdHandlers(void); /* 0x0029CC10 */
void EnbSinit_InitGhostCamPresetThunks(void); /* 0x0029CD80 */
void EnbSinit_InitSolarPanelSceneState(void); /* 0x0029D0D0 */
void EnbSinit_InitGhostModelObjHandlers(void); /* 0x0029D1D0 */
void EnbSinit_InitGhostStrategyHandlers(void); /* 0x0029D250 */
void EnbSinit_InitGhostScriptCmdHandlers(void); /* 0x0029D310 */
void EnbSinit_InitSuitVisorAngles(void); /* 0x0029D650 */
void EnbSinit_InitVmdPolySplitFallbacks(void); /* 0x0029D720 */
void EnbSinit_InitVoiceBankIdentityArray(void); /* 0x0029D8C0 */
void EnbSinit_InitGhostAimIkBasisAndHandlers(void); /* 0x0029D8E0 */
void EnbSinit_InitPastVisionTaskHandlers(void); /* 0x0029DA60 */
void EnbSinit_InitPastVisionDebugHandlers(void); /* 0x0029E0F0 */
void EnbSinit_InitGhostFilterSubState(void); /* 0x0029E150 */
void EnbSinit_InitWaterTankSceneHandlers(void); /* 0x0029E230 */
void EnbSinit_InitEventSceneMenuHandlers(void); /* 0x0029E290 */
void EnbSinit_InitGhostFilterFrameLut(void); /* 0x0029E310 */
void EnbSinit_InitElevatorSceneHandlers(void); /* 0x0029E3C0 */
void EnbSinit_InitPlantSceneHandlers(void); /* 0x0029E420 */
void EnbSinit_InitPcMonitorSceneNoop(void); /* 0x0029E480 */
void EnbSinit_InitMainGameSubHandlers(void); /* 0x0029E490 */
void EnbSinit_InitPssSyncMemCardState(void); /* 0x0029EA30 */
void EnbSinit_InitCapacitorAndShaderPrng(void); /* 0x0029EB50 */
void EnbSinit_InitShaderBSceneHandlers(void); /* 0x0029EB90 */
void EnbSinit_InitScriptVmNoopHandlers(void); /* 0x0029ECA0 */
void EnbSinit_InitPssMovieSubHandlers(void); /* 0x0029EDE0 */
void EnbSinit_InitEndingSceneHandlers(void); /* 0x0029EE60 */
void EnbSinit_InitWorldCamPrngAndAngles(void); /* 0x0029F020 */

#endif /* CORE_STATIC_INIT_B_H */
