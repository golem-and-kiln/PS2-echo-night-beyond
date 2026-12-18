# Bootstrap Report — Echo Night - Beyond (`SLUS_209.28`)

- **Mode:** `semantic`
- **Boot ELF:** `baserom/SLUS_209.28` (`0x00100008`, `_gp=0x002AC370`)
- **ROM bytes (`PT_LOAD`):** `baserom/echo_night_beyond.rom` (`1,721,344` B, SHA-1 `8d0f712552caf903ae04d5d8b3c25568526cfca0`)
- **IOPRP:** IOPRP270.IMG
- **Target Compiler:** MW MIPS C Compiler (2.4.1.01)
- **Pre-seeded symbols:** `426` (`symtab=0`, `klib=138`, `sdk22=273`, `sdk_ico=281`, `fromsoft=2`)
- **Middleware:** none

## Next Steps
1. Split with `splat split config/echo_night_beyond.us.yaml` (when lifting ASM).
2. Run `python tools/decomp_tools.py namepack --top 25` to rank highest-signal unnamed functions.
3. Run `python tools/decomp_tools.py fields --all-globals --top 20` to inspect multi-field structs.
4. Run `python tools/decomp_tools.py fnpack <func> --with-m2c` to draft C99 in `src/game/`.
5. Run `python tools/decomp_tools.py verify --observer` to lint, Clang-check, and update Decomp Observer.
