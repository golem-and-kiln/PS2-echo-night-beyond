# PS2 MIPS R5900 ELF Anatomy Report — `SLUS_209.28`

- **SHA-256:** `d18b025b6f5b93c1e8bf4abf1773a363f9a2e5cedbca4f7c7ef6e818caa947b8`
- **File Size:** `1,721,904` bytes
- **Entry Point (`e_entry`):** `0x00100008`
- **Global Pointer (`$gp`):** `0x002ac370` *(via .reginfo (ri_gp_value))*
- **ELF Flags (`e_flags`):** `0x20924000`
- **Embedded Symbol Table:** `Stripped retail ELF`
- **Fast MIPS Stack-Prologue Count (`addiu $sp, $sp, -N`):** `~3,661` functions

## 1. Loadable Program Segments (`PT_LOAD`)

| # | Virtual Address | File Offset | File Size | Mem Size | Perms |
| :---: | :---: | :---: | ---: | ---: | :---: |
| 0 | `0x00100000` | `0x00000080` | `1,721,344` | `1,866,368` | `RWX` |
| 1 | `0x002c7a80` | `0x001a4480` | `0` | `0` | `RW-` |

## 2. ELF Section Headers

| # | Name | Virtual Address | File Offset | Size (Bytes) |
| :---: | :--- | :---: | :---: | ---: |
| 1 | `.shstrtab` | `0x00000000` | `0x001a4480` | `45` |
| 2 | `.strtab` | `0x00000000` | `0x00000000` | `0` |
| 3 | `.symtab` | `0x00000000` | `0x00000000` | `0` |
| 4 | `` | `0x00100000` | `0x00000080` | `1,721,344` |
| 6 | `.comment` | `0x00000000` | `0x001a44ad` | `43` |
| 7 | `.reginfo` | `0x00000000` | `0x001a44d8` | `24` |

## 3. Detected Sony EE SDK & Middleware Quarantine Markers

`_start`, `cri`, `free`, `printf`, `sceCd`, `sceGs`, `sceMc`, `sceSd`, `sceSif`

## 4. Sample Disc & Asset Reference Strings

- `[libpad.a = %d.%d, padman.irx = %d.%d]`
- `libmc: too old release of mcserv.irx`
- `libmc: too old release of mcman.irx`
- `SIO2MAN.IRX`
- `PADMAN.IRX`
- `LIBSD.IRX`
- `MODMIDI.IRX`
- `MODHSYN.IRX`
- `MODSEIN.IRX`
- `CDVDSTM.IRX`
- `MCMAN.IRX`
- `MCSERV.IRX`
- `SDRDRV.IRX`
- `FSSD.IRX`
- `FSSDSYTH.IRX`
- `FSSDEVAG.IRX`
- `FSSDADS.IRX`
- `cdrom0:\IOP\IOPRP270.IMG;1`
- `cdrom0:/pss/`
- `cdrom0:/iop/`
- `normal.tm2`
- `move_yuka.tm2`
- `concrete.tm2`
- `ladder_tetu.tm2`
- `carpet.tm2`
