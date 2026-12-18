# Echo Night - Beyond — Cold-Boot Bring-Up & Modding Log (`BRINGUP_LOG.md`)

Chronological engineering ledger tracking static recompilation, SDK quarantine, cold-boot blockers, and gameplay upgrades.

---

### [2026-11-28 01:40] Milestone 1 — Vanilla `PS2Recomp` + `PS2_Macro` Baseline Complete
- **Boot ELF:** `SLUS_209.28` (Entry `0x00100008`, `$gp = 0x002ac370`)
- **Static Recomp (`recomp/src/`):** `4,644` function C++ files + `register_functions.cpp` emitted cleanly.
- **Macro Classification (`decomp/symbols.json`):**
  - Studio Engine Functions: **`3,976`** across `9` PS2 subsystems
  - Quarantined Sony SCE SDK: **`488`** (`sceGs*`, `sceSif*`, `sceCd*`, `sceMpeg*`, `sceSd*`)
  - Quarantined Compiler CRT: **`180`**
  - Reconstructed `$a0` Guest-RAM Struct Fields: **`270`** (`decomp/reconstructed_structs.h`)
  - Discovered `$gp` Small-Data Globals: **`129`**
- **Next Target:** Link `ps2EntryRunner` runtime against `recomp/src/` + `decomp/src/` overrides for Cold-Boot Attempt #1.

## 2026-11-28 15:25 UTC — math_and_data.c (`+12` functions)
- **Lifted (`src/game/math_and_data.c`):** `EnbStackVm_PopWord`, `EnbChannelDescriptor_Init`, `EnbStackVm_PushWord`, `EnbMath_MinS32Ptr`, `EnbMath_PackU16Pair`, `EnbStreamTransferWindow_BindTarget`, `EnbQuadWriter_PushTriple`, `EnbByteQueueStorage_Reset`, `EnbMath_ClampS32Ptr`, `EnbMath_MaxS32Ptr`, `EnbWordValue_Assign`, `EnbTextStreamStorage_Reset`
- **Notes:** Lifted all 12 candidate Wave 1 functions from Echo Night - Beyond (PS2) into include/math_and_data.h and src/game/math_and_data.c. Pointer-free structs carry STATIC_ASSERT layout checks while pointer-bearing cursor/VM structs omit them for 64-bit host compatibility. Note: func_00130D90 and func_00139BF0 parameter orders follow the MIPS ABI ($a0, $a1, $a2) rather than first-use disassembly order.

## 2026-11-28 15:27 UTC — engine_helpers.c (`+12` functions)
- **Lifted (`src/game/engine_helpers.c`):** `EnbRenderChainBinding_Init`, `EnbInlineByteStream_Init`, `EnbGs_CalcColorBufferSize`, `EnbTaggedTaskDescriptor_Init`, `EnbGs_CalcDepthBufferSize`, `EnbResourceDirectory_Lookup`, `EnbTypeId_IsDefaultSentinel`, `EnbSceneSlotAccessor_Init`, `EnbSceneSlotContainer_GetRecord`, `EnbQuadWordBlock_Copy`, `EnbQuadStreamWriter_PushRgba`, `EnbRefCountedTarget_Release`
- **Notes:** Lifted all 12 Wave 2 functions from Echo Night - Beyond (PS2) into include/engine_helpers.h and src/game/engine_helpers.c. Overwritten base-class vtable stores in C++ constructors (func_001CDE40, func_001569A0, func_0014AEA0, func_0021BDA0) are collapsed to their final derived vtables. All pointer-free fixed-width structs carry STATIC_ASSERT checks; pointer-bearing structs omit them for 64-bit host compatibility. ABI parameter order ($a0, $a1, $a2) is enforced for func_00187E10, func_00187D60, func_0020A3C0, func_00141C50, and func_001716E0.

## 2026-11-28 15:28 UTC — subsystems.c (`+10` functions)
- **Lifted (`src/game/subsystems.c`):** `EnbProfileScope_Enter`, `EnbSpriteDrawConfig_Init`, `EnbBaseSceneObject_Init`, `EnbSceneLinkCursor_Init`, `EnbParticlePoolController_Init`, `EnbMemCard_ResolveStatus`, `EnbSingletonController_Init`, `EnbAudioChannelAdapter_Init`, `EnbMemCard_UpdateErrorState`, `EnbPaletteLookupBank_GetByByteKey`
- **Notes:** Lifted all 10 Wave 3 functions from Echo Night - Beyond (PS2) into include/subsystems.h and src/game/subsystems.c. Hardware EE Timer 0 register 0x10000000 is macro-wrapped in subsystems.h to keep raw MMIO literals out of .c and avoid 64-bit int-to-pointer cast warnings. Overwritten base-class vtable stores in constructors (func_00136CE0, func_00218950, func_001AFE30) collapse to the final derived vtables. ABI argument order ($a0, $a1, $a2, $a3) is enforced for func_00218950 and func_0023A820.
