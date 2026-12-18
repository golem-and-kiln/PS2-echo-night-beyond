# Echo Night - Beyond — Upfront PS2 Hardware & Call-Graph Atlas (`HARDWARE_ATLAS.md`)

- **Boot ELF:** `SLUS_209.28` (Entry `0x00100008`, `$gp = 0x002ac370`)
- **Functions Indexed:** `4,764` (analyzed in `0.325s`)
- **Data Function-Pointer Tables Indexed:** `378`
- **Static Hardware/DMA Hazards Flagged:** `0`

## 1. Flagged Static Hardware / DMA Hazards

_No static DMA/MMIO hazards flagged._

## 2. Direct Hardware & MMIO Touchpoints

| Hardware Group | Functions Touching MMIO |
| :--- | :--- |
| `DMAC_CTRL` (`10`) | `0x001057c0` (sceDmaReset), `0x001058a0` (sceDmaPutEnv), `0x00105a78` (sceDmaGetEnv), `0x00105dd8` (sceDmaPause), `0x0010c538` (_ch3dmaCSC), `0x0010c680` (_doCSC2), `0x0010c840` (_ch4dma), `0x0010c918` (_csc_storeRefImage) _(+2 more)_ |
| `DMA_FROMIPU` (`12`) | `0x00109400` (_waitBdecOut), `0x0010c388` (receiveDataFromIPU), `0x0010c410` (_doCSC), `0x0010c538` (_ch3dmaCSC), `0x0010c680` (_doCSC2), `0x0010dbb8` (sceMpegInit), `0x0010e848` (_clearEach), `0x0010f2b0` (setD3_CHCR) _(+4 more)_ |
| `DMA_FROMSPR` (`4`) | `0x0010bb08` (_cpr8), `0x001c43d0` (sub_001C43D0), `0x001c52a0` (sub_001C52A0), `0x001c62b0` (sub_001C62B0) |
| `DMA_GIF` (`9`) | `0x00104378` (sceGsPutDrawEnv), `0x001047f0` (sceGsSyncPath), `0x00104e30` (sceGsExecLoadImage), `0x00187970` (sub_00187970), `0x00209150` (sub_00209150), `0x00209780` (sub_00209780), `0x00263f50` (sub_00263F50), `0x00266410` (sub_00266410) _(+1 more)_ |
| `DMA_SIF0` (`1`) | `0x00111e98` (sceSifInitCmd) |
| `DMA_TOIPU` (`17`) | `0x00109400` (_waitBdecOut), `0x0010c840` (_ch4dma), `0x0010c918` (_csc_storeRefImage), `0x0010dbb8` (sceMpegInit), `0x0010e848` (_clearEach), `0x0010e9b0` (_sendDataToIPU), `0x0010ef80` (_setDefaultQM), `0x0010f328` (setD4_CHCR) _(+9 more)_ |
| `DMA_TOSPR` (`8`) | `0x00107690` (_motionComp0), `0x00109958` (_pictureData0), `0x0010bb08` (_cpr8), `0x0010c218` (dmaRefImage), `0x0010e848` (_clearEach), `0x001c43d0` (sub_001C43D0), `0x001c52a0` (sub_001C52A0), `0x001c62b0` (sub_001C62B0) |
| `DMA_VIF0` (`4`) | `0x001c3dc0` (sub_001C3DC0), `0x001c43d0` (sub_001C43D0), `0x001c52a0` (sub_001C52A0), `0x001c62b0` (sub_001C62B0) |
| `DMA_VIF1` (`4`) | `0x001047f0` (sceGsSyncPath), `0x00104fb0` (sceGsExecStoreImage), `0x0013fba0` (sub_0013FBA0), `0x00144790` (sub_00144790) |
| `GIF_CTRL` (`8`) | `0x00103a70` (sceGsResetPath), `0x001047f0` (sceGsSyncPath), `0x00104fb0` (sceGsExecStoreImage), `0x00187970` (sub_00187970), `0x00209150` (sub_00209150), `0x00209780` (sub_00209780), `0x00263f50` (sub_00263F50), `0x00266410` (sub_00266410) |
| `GS_PRIV` (`6`) | `0x001038d0` (sceGsResetGraph), `0x00103f00` (sceGsPutDispEnv), `0x00104758` (sceGsSyncV), `0x00104fb0` (sceGsExecStoreImage), `0x0013fba0` (sub_0013FBA0), `0x002696b0` (sub_002696B0) |
| `INTC` (`4`) | `0x001101b0` (VSync), `0x00110240` (VSync2), `0x0027e898` (sub_0027E898), `0x0027f060` (sub_0027F060) |
| `IPU` (`25`) | `0x001093d8` (_ipuSetMPEG1), `0x00109400` (_waitBdecOut), `0x00109e60` (_decMB0), `0x0010a680` (_sendIpuCommand), `0x0010a6b0` (_waitIpuIdle), `0x0010a758` (_waitIpuIdle64), `0x0010a808` (_ipuVdec), `0x0010a980` (_peepBit) _(+17 more)_ |
| `MMIO_OTHER` (`18`) | `0x00103a70` (sceGsResetPath), `0x00104fb0` (sceGsExecStoreImage), `0x00105dd8` (sceDmaPause), `0x001065e8` (sceDevVif0PutFifo), `0x00107630` (sceVpu0Reset), `0x00109400` (_waitBdecOut), `0x0010dbb8` (sceMpegInit), `0x0010e848` (_clearEach) _(+10 more)_ |
| `SPR` (`1`) | `0x00266a10` (sub_00266A10) |
| `TIMER` (`19`) | `0x001191b0` (InitAlarm), `0x00131350` (sub_00131350), `0x00131700` (sub_00131700), `0x00132da0` (sub_00132DA0), `0x00132e20` (sub_00132E20), `0x00137c30` (sub_00137C30), `0x0013fba0` (sub_0013FBA0), `0x00140a30` (sub_00140A30) _(+11 more)_ |
| `VIF_REGS` (`14`) | `0x00103a70` (sceGsResetPath), `0x001047f0` (sceGsSyncPath), `0x00104fb0` (sceGsExecStoreImage), `0x00106318` (sceDevVif0Reset), `0x00106340` (sceDevVif0Pause), `0x001063a8` (sceDevVif0Continue), `0x001063e8` (sceDevVif0PutErr), `0x00106418` (sceDevVif0Sync) _(+6 more)_ |

## 3. Indirect `JALR` Dispatch Tables Resolved

| Caller | Name | Table Address | Targets |
| :--- | :--- | :--- | :--- |
| `0x0010af88` | `_extensionAndUserData` | `0x0028864c` | `0x0010f060` (_sequenceExtension), `0x0010f190` (_sequenceDisplayExtension), `0x0010b400` (_quantMatrixExtension), `0x0010b5c0` (_copyrightExtension) |
| `0x00201500` | `sub_00201500` | `0x002846e4` | `0x00202470` (sub_00202470), `0x00202460` (sub_00202460) |
| `0x00201690` | `sub_00201690` | `0x002846e4` | `0x00202470` (sub_00202470), `0x00202460` (sub_00202460) |
| `0x00201a50` | `sub_00201A50` | `0x002846e4` | `0x00202470` (sub_00202470), `0x00202460` (sub_00202460) |
| `0x00201b90` | `sub_00201B90` | `0x002846e4` | `0x00202470` (sub_00202470), `0x00202460` (sub_00202460) |
| `0x00201f20` | `sub_00201F20` | `0x002846e4` | `0x00202470` (sub_00202470), `0x00202460` (sub_00202460) |
| `0x002022b0` | `sub_002022B0` | `0x002846e4` | `0x00202470` (sub_00202470), `0x00202460` (sub_00202460) |
| `0x002049c0` | `sub_002049C0` | `0x00284888` | `0x002049c0` (sub_002049C0) |
