# Echo Night - Beyond — RDRAM Memory-Location Passthrough Atlas

- **Boot ELF:** `SLUS_209.28` | **`$gp` Base:** `0x002AC370`
- **Indexed `$gp` Scalar Globals:** `0` | **Indexed RDRAM Singletons:** `1235` | **Curated Semantic Locations:** `35`
- **C++20 Passthrough Header:** [`../include/kf4/kf4_rdram_passthrough.h`](../include/kf4/kf4_rdram_passthrough.h)
- **Machine-Readable Index:** [`RDRAM_PASSTHROUGH_ATLAS.json`](RDRAM_PASSTHROUGH_ATLAS.json)

## 1. Curated & High-Traffic RDRAM Singletons (`0x00240000 .. 0x01FFFFFF`)

| Guest Address | Name | Inferred / Verified Type | Subsystem | R / W / Addr | Top Readers / Writers | Semantic Purpose |
| :---: | :--- | :---: | :---: | :---: | :--- | :--- |
| `0x00348ED0` | `g_WorldEventFlagsBuffer` | `uint8_t[8192]` | `World_State_Flags` | `0/0/0` | `` | 8 KB bitfield/byte array storing world switches, doors, chests & boss flags |
| `0x00369970` | `g_SaveDataStagingBuffer` | `uint8_t[0x15400]` | `Save_MemoryCard` | `0/0/0` | `` | 87,040-byte checksummed /BESLES-50920 savegame staging buffer |
| `0x00389970` | `g_BgmStreamController` | `KF4BgmController` | `Audio_SPU2_IOP` | `0/0/0` | `` | 0x28-byte FSIOPSND.IRX BGM sequence transition controller (+0x10 active, +0x14 queued) |
| `0x00389A58` | `g_ActiveMapZoneResource` | `uint32_t` | `World_Disc_Streaming` | `0/0/0` | `` | Active map zone resource pointer & automap state |
| `0x0038C490` | `g_GameSessionController` | `KF4SessionController` | `Core_Engine_Loop` | `0/0/0` | `` | Master game session & modal state controller (+0x24 modal/menu/warp state) |
| `0x0038C560` | `g_ActiveMapSlotTable` | `KF4MapSlot[2]` | `World_Disc_Streaming` | `0/0/0` | `` | Dual-slot active .map streaming table |
| `0x0038C568` | `g_ActiveMapHeaderPtr` | `uint32_t` | `World_Disc_Streaming` | `0/0/0` | `` | Active .map header pointer (+0x60..+0x6C initial spawn XYZ + yaw) |
| `0x003E6600` | `g_EnemyAiBehaviorTable` | `uint32_t[]` | `Combat_Entities_AI` | `0/0/0` | `` | Monster/NPC .chr AI behavior vtable/class table |
| `0x003EEDD0` | `g_PositionalSfxEmitterPool` | `KF4SfxEmitter[128]` | `Audio_SPU2_IOP` | `0/0/0` | `` | 128 positional 3D sound effect emitters |
| `0x003FE5D0` | `g_Vu1CompositeViewProjMatrix` | `float[4][4]` | `GS_VU1_Renderer` | `0/0/0` | `` | Composite 4x4 View*Proj matrix built via sceVu0MulMatrix and uploaded to VU1 VF01..VF04 |
| `0x00413740` | `g_PlayerCharData` | `KF4PlayerCharData` | `Player_Camera_Input` | `0/0/0` | `` | Global player character state (pos XYZ, rot yaw/pitch, HP/MP, stamina, 10 equips, gold, exp, level) |
| `0x00413FB8` | `g_PlayerInventorySlots` | `uint16_t[]` | `UI_Menu_Inventory_HUD` | `0/0/0` | `` | Player inventory item slot array (sorted/filtered against g_ItemEquipParamSheet) |
| `0x00420890` | `g_ItemEquipParamSheet` | `uint32_t` | `Data_Params_Reflection` | `0/0/0` | `` | Loaded param/item_*.prm equipment parameter sheet |
| `0x00425C30` | `g_MenuPanelNodeRing` | `KF4MenuPanelNode[5]` | `UI_Menu_Inventory_HUD` | `0/0/0` | `` | Five 0x50-byte doubly-linked menu panel nodes (0x00425C30..0x00425D70) |
| `0x00431920` | `g_IniReflectionTable` | `KF4IniReflectionEntry[29]` | `Data_Params_Reflection` | `0/0/0` | `` | 29-entry Shift-JIS .ini key-to-setter reflection table |
| `0x004325D0` | `g_BootMenuGsDBuffDc` | `sceGsDBuffDc` | `GS_VU1_Renderer` | `0/0/0` | `` | Boot/Title/Language 640x256 double-buffer descriptor |
| `0x00438330` | `g_MapSlotBufferAllocTable` | `uint32_t[]` | `World_Disc_Streaming` | `0/0/0` | `` | RDRAM arena allocation table for dual .map streaming slots |
| `0x004383E0` | `g_ViewScreenMatrix` | `float[4][4]` | `Player_Camera_Input` | `0/0/0` | `` | Camera view-to-screen projection matrix (Mat4x4f) |
| `0x00438520` | `g_WorldToScreenMatrix` | `float[4][4]` | `Player_Camera_Input` | `0/0/0` | `` | Combined world-to-screen matrix (Mat4x4f) |
| `0x004386E0` | `g_CameraState` | `KF4CameraState` | `Player_Camera_Input` | `0/0/0` | `` | Active first-person camera pose, position, yaw/pitch, walk bob & FOV state |
| `0x00438E60` | `g_DungeonGsDBuffDc` | `sceGsDBuffDc` | `GS_VU1_Renderer` | `0/0/0` | `` | Active 3D dungeon gameplay sceGsDBuffDc double-buffer descriptor |
| `0x00441CB0` | `g_ResidentVU1ShaderA_Map` | `uint128_t[]` | `GS_VU1_Renderer` | `0/0/0` | `` | Resident VU1 microprogram Slot 0 (VMA 0x0000, 292 insns): Static .map & .omd world shader |
| `0x00442600` | `g_ResidentVU1ShaderB_Kick` | `uint128_t[]` | `GS_VU1_Renderer` | `0/0/0` | `` | Resident VU1 microprogram Slot 1 (VMA 0x13B0, 8 insns): Minimal state kick stub |
| `0x00442670` | `g_ResidentVU1ShaderC_Skin` | `uint128_t[]` | `GS_VU1_Renderer` | `0/0/0` | `` | Resident VU1 microprogram Slot 2 (VMA 0x1400, 560 insns): Skinned .chr & .arm shader |
| `0x00443820` | `g_ResidentVU1ShaderD_Fx` | `uint128_t[]` | `GS_VU1_Renderer` | `0/0/0` | `` | Resident VU1 microprogram Slot 3 (VMA 0x2D00, 164 insns): Magic projectile & translucent FX shader |
| `0x00443D70` | `g_ResidentVU1ShaderE_Phong` | `uint128_t[]` | `GS_VU1_Renderer` | `0/0/0` | `` | Resident VU1 microprogram Slot 4 (VMA 0x3800, 206 insns): Specular / environment-mapped shader |
| `0x0044D4C8` | `g_gpVif1ActiveBufferIdx` | `uint32_t` | `GS_VU1_Renderer` | `0/0/0` | `` | Double-buffered VIF1 DMA command ring index (0 or 1), $gp - 0x63A8 |
| `0x0044DD98` | `g_gpVif1ChainHeadPtrs` | `uint32_t[2]` | `GS_VU1_Renderer` | `0/0/0` | `` | Per-buffer VIF1 DMA source-chain head pointers, $gp - 0x5AD8 |
| `0x0044DDA0` | `g_gpVif1ChainTailPtrs` | `uint32_t[2]` | `GS_VU1_Renderer` | `0/0/0` | `` | Per-buffer VIF1 DMA source-chain tail write cursors, $gp - 0x5AD0 |
| `0x0044DDAC` | `g_gpVif1DmaBusyFlag` | `uint32_t` | `GS_VU1_Renderer` | `0/0/0` | `` | Non-zero while VIF1 -> VU1 -> GS FINISH chain is in flight, $gp - 0x5AC4 |
| `0x0044DDBC` | `g_gpVif1SubmissionDisabled` | `uint32_t` | `GS_VU1_Renderer` | `0/0/0` | `` | Non-zero suppresses VIF1 DMA chain submission in 0x00108698, $gp - 0x5AB4 |
| `0x0044E300` | `g_CdArchiveStreamHandles` | `KF4CdStreamHandle[2]` | `World_Disc_Streaming` | `0/0/0` | `` | Two 0x2C-byte DVD LSN stream handles for DATA/KF4_*.DAT (sceCdSeek/sceCdRead) |
| `0x004556B0` | `g_DialogSubtitleController` | `KF4DialogController` | `UI_Menu_Inventory_HUD` | `0/0/0` | `` | Subtitle & NPC dialog box state controller |
| `0x00471AD0` | `g_DynamicHeapArenaAllocator` | `KF4HeapArena` | `Memory_Heap_Allocator` | `0/0/0` | `` | Master dynamic RDRAM heap arena descriptor (~26.6 MB pool) |
| `0x005C64A0` | `g_FsiopsndCommandRingBuffer` | `uint32_t[]` | `Audio_SPU2_IOP` | `0/0/0` | `` | EE -> IOP SIF DMA command staging buffer for FSIOPSND.IRX sound driver |
| `0x002A4D70` | `g_Math_002A4D70` | `uint32_t` | `Math_Vector_MMI` | `312/1052/1881` | `sub_001828A0, sub_001DD540, sub_001660F0` | Auto-recovered static singleton |
| `0x002A4F88` | `g_Math_002A4F88` | `uint8_t` | `Math_Vector_MMI` | `630/632/0` | `sub_001660F0, sub_001BE860, sub_001660F0` | Auto-recovered static singleton |
| `0x002BA4E0` | `g_Combat_002BA4E0` | `float` | `Combat_Entities_AI` | `80/310/214` | `sub_001F5FF0, sub_00237760, sub_001F5FF0` | Auto-recovered static singleton |
| `0x002A5110` | `g_Combat_002A5110` | `float` | `Combat_Entities_AI` | `252/38/79` | `sub_00226AE0, sub_00226940, sub_001F5FF0` | Auto-recovered static singleton |
| `0x002B01AC` | `g_GS_002B01AC` | `uint32_t` | `GS_VU1_Renderer` | `114/174/0` | `sub_0018E910, sub_0018D680, sub_0018E910` | Auto-recovered static singleton |
| `0x0028EF28` | `g_Math_0028EF28` | `float` | `Math_Vector_MMI` | `230/0/0` | `sub_001E6D40, sub_001D4BD0` | Auto-recovered static singleton |
| `0x0028EF20` | `g_Math_0028EF20` | `float` | `Math_Vector_MMI` | `227/0/0` | `sub_001E6D40, CRT::internal_sub_001537C0` | Auto-recovered static singleton |
| `0x0029F300` | `g_Math_0029F300` | `uint8_t` | `Math_Vector_MMI` | `0/20/200` | `sub_001F7F90, sub_00229560, sub_0015E030` | Auto-recovered static singleton |
| `0x0029F318` | `g_Combat_0029F318` | `uint32_t` | `Combat_Entities_AI` | `0/0/208` | `sub_0015E030, sub_001F3A30` | Auto-recovered static singleton |
| `0x002AE108` | `g_Combat_002AE108` | `uint32_t` | `Combat_Entities_AI` | `205/3/0` | `sub_00132B40, sub_00135440, sub_00210910` | Auto-recovered static singleton |
| `0x002B01BC` | `g_GS_002B01BC` | `uint32_t` | `GS_VU1_Renderer` | `68/105/0` | `sub_0018E910, sub_0018D680, sub_0018E910` | Auto-recovered static singleton |
| `0x002ADCAC` | `g_Combat_002ADCAC` | `uint32_t` | `Combat_Entities_AI` | `171/0/0` | `sub_00245C40, sub_00246D20` | Auto-recovered static singleton |
| `0x002B01B8` | `g_GS_002B01B8` | `uint32_t` | `GS_VU1_Renderer` | `12/122/0` | `sub_0018E910, sub_0018F6E0, sub_0018D000` | Auto-recovered static singleton |
| `0x002A7AC0` | `g_Sony_002A7AC0` | `uint32_t` | `Sony_SCE_SDK` | `4/98/31` | `SCE::_sceCallCode, SCE::_sceFs_Rcv_Intr, SCE::_sceCallCode` | Auto-recovered static singleton |
| `0x0029F500` | `g_Math_0029F500` | `uint32_t` | `Math_Vector_MMI` | `0/0/126` | `sub_0017C3D0, sub_00175DE0` | Auto-recovered static singleton |
| `0x002AC6B0` | `g_Math_002AC6B0` | `uint32_t` | `Math_Vector_MMI` | `18/10/81` | `sub_001833A0, sub_001C13F0, sub_001833A0` | Auto-recovered static singleton |
| `0x0028AE58` | `g_Combat_0028AE58` | `uint32_t` | `Combat_Entities_AI` | `0/0/105` | `sub_001660F0, sub_001C52A0` | Auto-recovered static singleton |
| `0x0028EF30` | `g_Combat_0028EF30` | `float` | `Combat_Entities_AI` | `105/0/0` | `sub_00180000, sub_0017FAA0` | Auto-recovered static singleton |
| `0x002AE718` | `g_Combat_002AE718` | `uint32_t` | `Combat_Entities_AI` | `101/1/0` | `sub_00170B90, sub_001AE620, sub_001E5B80` | Auto-recovered static singleton |
| `0x00287EB0` | `g_Math_00287EB0` | `uint32_t` | `Math_Vector_MMI` | `0/0/92` | `sub_00180000, sub_0015ED80` | Auto-recovered static singleton |
| `0x002A2C40` | `g_Math_002A2C40` | `uint32_t` | `Math_Vector_MMI` | `0/0/89` | `sub_00231CB0, sub_00234AB0` | Auto-recovered static singleton |
| `0x002A2C20` | `g_Math_002A2C20` | `uint32_t` | `Math_Vector_MMI` | `0/0/86` | `sub_00231CB0, sub_00234AB0` | Auto-recovered static singleton |
| `0x002BA610` | `g_Combat_002BA610` | `uint32_t` | `Combat_Entities_AI` | `82/2/0` | `sub_00207170, sub_00207170, sub_00206630` | Auto-recovered static singleton |
| `0x002B01A8` | `g_GS_002B01A8` | `uint32_t` | `GS_VU1_Renderer` | `10/69/0` | `sub_0018E910, sub_0018D000, CRT::internal_sub_0018B850` | Auto-recovered static singleton |
| `0x0028AE60` | `g_Combat_0028AE60` | `uint32_t` | `Combat_Entities_AI` | `0/0/78` | `sub_00162BA0, sub_001660F0` | Auto-recovered static singleton |
| `0x0028C680` | `g_Combat_0028C680` | `uint32_t` | `Combat_Entities_AI` | `0/0/71` | `sub_001660F0, sub_00162BA0` | Auto-recovered static singleton |
| `0x002AA700` | `g_Sony_002AA700` | `uint128_t` | `Sony_SCE_SDK` | `29/35/7` | `SCE::_sceSifLoadModule, SCE::sceSifStopModule, SCE::sceSifSearchModuleByAddress` | Auto-recovered static singleton |
| `0x002BA790` | `g_Combat_002BA790` | `uint32_t` | `Combat_Entities_AI` | `50/20/0` | `sub_00208C50, sub_002086D0, sub_00208C50` | Auto-recovered static singleton |
| `0x002AE118` | `g_GS_002AE118` | `uint32_t` | `GS_VU1_Renderer` | `63/2/0` | `sub_001340C0, sub_0013FA70, sub_001C43D0` | Auto-recovered static singleton |
| `0x002ADCA8` | `g_Math_002ADCA8` | `uint32_t` | `Math_Vector_MMI` | `58/0/0` | `sub_00226320, sub_00159A40` | Auto-recovered static singleton |

## 2. High-Traffic `$gp`-Relative Globals (`.sdata` / `.sbss`)

| Guest Address | `$gp` Offset | Name | Type | Subsystem | R / W | Init Value | Top Functions |
| :---: | :---: | :--- | :---: | :---: | :---: | :---: | :--- |
