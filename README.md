<div align="center">
  <h1>Echo Night: Beyond (PS2)</h1>
  <h3>Kiln Decomp &amp; Golem PC Port</h3>
  <p>
    <img src="Kiln%20Decomp/docs/progress/badge-progress.svg" alt="Progress Status" />
    <img src="Kiln%20Decomp/docs/progress/badge-named.svg" alt="Named Symbols" />
    <img src="Kiln%20Decomp/docs/progress/badge-structs.svg" alt="Structs" />
  </p>
  <p>Vibe coded by <a href="https://github.com/sheeshfr"><b>SheeshFr</b></a></p>
  <p><a href="https://github.com/Golem-and-Kiln/golem"><b>Play it via Golem NOW!</b></a></p>
</div>

---

**`enbps2`** splits the clean vanilla decompilation and the native PC port / mods into two unmistakable top-level folders for **Echo Night: Beyond** (PS2, `SLUS_209.28`):

| Folder | Purpose |
|---|---|
| **[`Kiln Decomp/`](Kiln%20Decomp/)** | Clean-room vanilla semantic C99 decompilation (`src/`, `include/`, `config/`, `docs/`, `bridge/`) &mdash; kept strictly separate from PC port changes and mods so researchers can inspect or appraise the vanilla decomp directly. |
| **[`Golem PC Port/`](Golem%20PC%20Port/)** | Native PC port source, HAL, patches, CMake build configuration, and siloed `mods/` built with **Kiln** for **Golem**. |

> **Start Here:** New to the decompilation? Read the **[Explorer's Guide (`Kiln Decomp/docs/GUIDE.md`)](Kiln%20Decomp/docs/GUIDE.md)** to jump straight to gameplay, audio, rendering, or save code.

## Kiln Decomp Progress

- **C99 Source Units:** `361` clean files (`139,330` lines, `0` lint findings)
- **Functions & Symbols:** `5,386` semantic C99 functions / `6,319` named symbols
- **Recovered Types:** `2,673` structs / `16,117` named fields / `5,482` named globals

## Subsystem Map (`Kiln Decomp/src/game/`)

| Folder | Files | Purpose |
|---|---:|---|
| [`Kiln Decomp/src/game/actor/`](Kiln%20Decomp/src/game/actor/) | 34 | actor subsystem routines and state |
| [`Kiln Decomp/src/game/audio/`](Kiln%20Decomp/src/game/audio/) | 19 | audio subsystem routines and state |
| [`Kiln Decomp/src/game/boot/`](Kiln%20Decomp/src/game/boot/) | 13 | boot subsystem routines and state |
| [`Kiln Decomp/src/game/camera/`](Kiln%20Decomp/src/game/camera/) | 8 | camera subsystem routines and state |
| [`Kiln Decomp/src/game/core/`](Kiln%20Decomp/src/game/core/) | 33 | core subsystem routines and state |
| [`Kiln Decomp/src/game/event/`](Kiln%20Decomp/src/game/event/) | 5 | event subsystem routines and state |
| [`Kiln Decomp/src/game/field/`](Kiln%20Decomp/src/game/field/) | 72 | field subsystem routines and state |
| [`Kiln Decomp/src/game/math/`](Kiln%20Decomp/src/game/math/) | 10 | math subsystem routines and state |
| [`Kiln Decomp/src/game/menu/`](Kiln%20Decomp/src/game/menu/) | 52 | menu subsystem routines and state |
| [`Kiln Decomp/src/game/movie/`](Kiln%20Decomp/src/game/movie/) | 4 | movie subsystem routines and state |
| [`Kiln Decomp/src/game/player/`](Kiln%20Decomp/src/game/player/) | 11 | player subsystem routines and state |
| [`Kiln Decomp/src/game/render/`](Kiln%20Decomp/src/game/render/) | 91 | render subsystem routines and state |
| [`Kiln Decomp/src/game/save/`](Kiln%20Decomp/src/game/save/) | 9 | save subsystem routines and state |

## Golem PC Port Contents (`Golem PC Port/`)

Native Windows x64 PS2 PC port source (`port/`, `game/`, `tests/`, `CMakeLists.txt`). Clone `Arntzen-Software/parallel-gs` into `Golem PC Port/third_party/parallel-gs/` before building.

## Legal & Clean-Room Notice

This repository contains **no copyrighted game assets, retail ROMs/ISOs, retail binaries, raw disassembly, static recompilation output, or console SDK files**. Supply your own lawfully dumped copy locally to build or play.