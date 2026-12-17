# Echo Night - Beyond â€” Explorer's Guide

A plain-English map of the **Echo Night - Beyond** semantic C99 codebase for researchers, modders, and contributors.

## Quick Stats

- **Source Units:** `361` C99 files (`139,330` lines, `0` readability lint findings)
- **Functions & Symbols:** `5,386` lifted functions / `6,319` named symbols
- **Recovered Types:** `2,673` structs, `16,117` named fields, `5,482` named globals

## Where to Find Things (`src/game/`)

| Subsystem | Files | What It Controls | Example Entry Points |
|---|---:|---|---|
| [`actor/`](../src/game/actor/) | 34 | Actor allocation, movement weights, hit effects, and entity spawning | `EnbGhostActionHostCtrl_SetRootMatrix`, `EnbGhostActionHostCtrl_Step`, `EnbGhostActionBase_CleanupVtable` |
| [`audio/`](../src/game/audio/) | 19 | Sound banks, SPU2 channels, voice streams, and music playback | `EnbAudioChannelAdapter_Init`, `EnbPlayerHud_DispatchSlotMsg`, `EnbGhostSoundArray_BindFromConfig` |
| [`boot/`](../src/game/boot/) | 13 | Main loop, GS/VIF1 DMA setup, display buffers, and scene submission | `EnbBootConfig_Shutdown`, `EnbBootConfig_Init`, `EnbBootConfig_LoadIni` |
| [`camera/`](../src/game/camera/) | 8 | Camera projection, target tracking, and viewport math | `EnbDramaView_RenderSubThunk`, `EnbTitleSceneWork_DestroySubThunk`, `EnbVisionPolygScene_StopAudioAndResetThunk` |
| [`core/`](../src/game/core/) | 33 | Core engine tasks, draw slots, overlays, and mesh submission | `EnbEcho3App_RequestDebugBreak`, `EnbEcho3App_NoopStep`, `EnbEcho3App_InitDebugMenu` |
| [`event/`](../src/game/event/) | 5 | Event subsystem routines and state | `EnbDebug_AssertPrompt`, `EnbStr_Format1024`, `EnbArrayStorageEventPtr_Reset` |
| [`field/`](../src/game/field/) | 72 | Field exploration, player movement, and area interactions | `EnbEventSceneMgr_CreateShaderBScene`, `EnbEventSceneMgr_CreateShaderAScene`, `EnbEventSceneMgr_CreateShaderCScene` |
| [`math/`](../src/game/math/) | 10 | Vector, matrix, interpolation, and VU0 math helpers | `EnbMath_ClampF32Ptr`, `EnbGeom_CylinderPushCylinder`, `EnbGeom_IntersectSegmentCylinder` |
| [`menu/`](../src/game/menu/) | 52 | Pause menus, inventory UI, status screens, and dialog panels | `EnbArchiveScene_OnFrame`, `EnbArchiveScene_UpdateSelection`, `EnbArchiveScene_Update` |
| [`movie/`](../src/game/movie/) | 4 | FMV / video playback and frame packet streaming | `EnbShaderCScene_ClearFlag`, `EnbShaderCScene_Render`, `EnbShaderCScene_StepAnim` |
| [`player/`](../src/game/player/) | 11 | Player state machine, actions, and movement physics | `EnbHelmetRenderUnit_ResetMesh`, `EnbHelmetRenderUnit_SetAlertLevel`, `EnbHelmetRenderUnit_ResetVisor` |
| [`render/`](../src/game/render/) | 91 | Scene rendering, particle emitters, lighting, and draw queues | `EnbClutGamma_UpdatePalette`, `DmaPacket_WriteRetTag`, `DmaPacket_WriteCntTag` |
| [`save/`](../src/game/save/) | 9 | Save state serialization and memory card integration | `EnbDocument_DestroyBase`, `EnbDocCore_Destroy`, `EnbDocDynArray_Destroy` |

## Repository Layout Explained

- **`src/game/`** â€” The readable C99 game code, organized by subsystem folder. Every file is standard C99 with named functions, structs, and fields.
- **`include/`** â€” Header files (`*.h`) defining recovered game structs, constants, and function prototypes, mirroring `src/game/`.
- **`config/symbol_addrs.txt`** â€” Master address-to-name map (`Symbol = 0xADDR;`) for every function and global variable. Ideal for importing into Ghidra or Binary Ninja.
- **`bridge/`** â€” Auto-generated ABI glue (`semantic_bridge.c` / `.h`) that connects these C99 functions to a local static recompiler. You do **not** need to read or edit these files to understand the game.
- **`docs/`** â€” Progress telemetry (`progress/`), hardware/memory documentation, and this guide.

## Browsing & Local Syntax Check

- **Search a function or global address:** look up any name in `config/symbol_addrs.txt` (or `config/functions_catalog.json`).
- **Compile-check any C file locally** (requires Clang):

```sh
clang -std=gnu99 -fsyntax-only -Wall -Wextra -Werror -Iinclude -Isrc/game src/game/<subsystem>/<file>.c
```

