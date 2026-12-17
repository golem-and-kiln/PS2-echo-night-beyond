# PS2 Project — Echo Night - Beyond (`SLUS-20928`)

- **Engine:** Custom PS2 R5900 Engine
- **Developer / Publisher:** Unknown / Unknown (Unknown)
- **Regional Build:** `Echo Night - Beyond` (`NTSC`, Version `1.02`)
- **Primary ELF:** [`../../recomp/disc/SLUS_209.28`](../../recomp/disc/SLUS_209.28) (`1,721,904` bytes | SHA-256: `d18b025b6f5b93c1e8bf4abf1773a363f9a2e5cedbca4f7c7ef6e818caa947b8`)
- **MIPS R5900 Entry / `$gp`:** Entry `0x00100008` | `$gp = 0x002ac370` *(via .reginfo (ri_gp_value))*
- **Estimated Function Count:** `~3,661` MIPS functions (`426` pre-seeded SDK/symtab symbols)
- **Vanilla Static Recomp (`recomp/src/`):** `4,647` generated C++/H files via `PS2Recomp` (`analyzer=OK`, `recomp=OK`)

---

## Folder Contract (`Vanilla` vs `Modded`)

| Folder | Role | Contents |
| :--- | :--- | :--- |
| **[`../../recomp/`](../../recomp/)** | **Vanilla Baseline** *(Do Not Hand-Edit `src/`)* | `disc/` (Boot ELF, `SYSTEM.CNF`, `.IRX` modules), `config.toml`, and untouched `ps2_recomp` C++ output in `src/` |
| **[`../`](../)** (`decomp/`) | **Modded / Semantic C99** *(Active Workspace)* | `baserom/`, `config/`, `include/common.h`, `src/game/`, `bridge/`, `tools/decomp_tools.py`, and `docs/` (`ELF_ANATOMY_REPORT.md`, `BOOTSTRAP_REPORT.md`, `progress/summary.json`) |
