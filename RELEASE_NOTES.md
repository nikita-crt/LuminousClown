## v0.1.32

- **Prologue `X`-advance latency fix (`tools/spt_compile.py`, `src/vn_vm.cpp`):**
  - Added `_dedup_visual_waits()` (with full `OP_IF`/`OP_JUMP` target remapping, `0` bad jumps across all 16 scenarios) to collapse redundant consecutive `CLR`/`CG`/`CHAR`/`WAIT` sequences showing the exact same `ev0601a + taopmesXX` card into a single load & single `WAIT` (capped at `3.6 s`), and dropped dead `WAIT` pauses right before dialogue on the same BG.
  - `OP_CG` now skips `clear_char_textures()` when the background stem matches `bg_name_`, avoiding redundant sprite reloads from Memory Stick.
  - **Result on `cl_op1`:** cuts per-line prologue delay from **`~10 s` (4 `WAIT`s totaling `7.04 s` + 3 redundant sprite reloads)** down to a single crisp card beat (`WAIT`s reduced to `54`).
- **Upgrade tip:** Update **`EBOOT.PBP`** and run **Rebuild Scripts** in Luminous Hub (no need to re-extract images or voices).

---

## v0.1.31

- **Authentic prologue captions (`taopmes01..13`) & PC timing (`tools/spt_compile.py`, `tools/build_clown_data.py`, `src/vn_vm.cpp`, `src/vn_render.cpp`):**
  - Restores the glowing italic serif caption overlays (`taopmes01..13`) centered over `ev0601a` in `cl_op1` (`order=12`, allowed even over event CGs), scaled cleanly to the `362 px` `4:3` stage.
  - Raised `DRAW` / `OP_WAIT` cap from `120` frames (`1.8 s`) to `260` frames (`4.2 s`) so `DRAW frames=240` beats hold for their real PC duration instead of flashing by too fast.
- **Smooth PSP prologue & FX performance (`src/vn_render.cpp`, `tools/spt_compile.py`):**
  - Replaced per-frame `SDL_LockTexture()` + `32×18` float CPU loop in `TRANS "noise"` with a pre-baked GU-aligned `64×36` film-grain texture rendered via hardware `SDL_SetTextureAlphaMod` + `SDL_RenderCopy` (eliminates VRAM bus stalls on 333 MHz MIPS).
  - Skips redundant `bg_fade` dual-BG blending while `trans_active_` is running and caps `bg_fade_dur_` to `0.28 s`.
  - Fixed `EFFECT_FLASH (mode 17)` with dark RGB `(0, 0, 0)` so it emits a subtle dark fade instead of a blinding white `640 ms` flash.
- **Upgrade tip:** Update **`EBOOT.PBP`**, run **Rebuild Scripts**, and re-extract `char/` (or **Convert & Prepare**) to get `taopmes01..13` overlays and smooth PSP FX.

---

## v0.1.30

- **Post-audit verification & critical fixes across Lotes A–E:**
  - **Retroactive `SETEFFECTRECT (0x33330016)` patching (`tools/spt_compile.py`):** because System-nnn emits `SETEFFECTRECT` immediately *after* `LOADDWQ` (`696:0` in `01.spt`), `compile_spt()` now patches the just-emitted `OP_CHAR` with the exact `(to_x, to_y)` instead of inheriting stale coordinates from the previous sprite on that layer.
  - **Clean `NEXT (0x55560006)` handling & `op1` polish (`tools/spt_compile.py`, `src/vn_engine.cpp`):** `NEXT` now jumps straight to scenario exit (so `"Skip"` in `op1` skips cleanly and `"Watch"` never plays twice), `OP_TONE("none")` clears `sepia` after `EFFECT_OLDFILM` / `CLEARALLEFFECT`, `bgk*` cloud strips and `EFFECT_BUFFER (mode 66)` preloads no longer overwrite visible BGs, `CLEAREFFECTLAYER (0x33330014)` selectively removes sprites, and `set_bg()` resets `cam_zoom`/`cam` cleanly between scenes.
  - **Fixed `vars_` double-counting on save load (`src/vn_saves.cpp`):** `load_state_file()` no longer re-executes `OP_SET_VAR` during replay on top of restored `saved.vars` (verified identical `save_1.dat` vs `save_2.dat` variable state).
  - **4:3 crop for all 66 panning BGs/CGs (`src/vn_render.cpp`):** `draw_bg_layer()` now computes a clean `4:3` `SDL_Rect` source crop for tall/wide panning assets (`bg000000` `341×512`, `bg070401` `512×192`, etc.) instead of squashing them into `362×272`, and respects `effects_speed` on BG fades, shakes, and zooms.
  - **Authentic Choice panel, `▼` cursor, fast Backlog & VRAM guard (`src/vn_render.cpp`, `src/vn_engine.cpp`):** bottom-anchored `"Select Your Future"` choice panel inside the `4:3` stage, downward triangle `▼` advance cursor in `Original`, flat-rect Backlog (`668 → <30` draw calls/frame), and `prev_bg_` crossfade skip when `>=3` sprites are active.
  - **Complete 16-chapter Flowchart & final cleanup (`src/main.cpp`, `src/vn_engine.cpp`, `tools/setup_gui.py`):** Flowchart now includes all 16 chapters (`Prologue`–`Day 8 (Night)` + all 6 heroine routes `Akane`, `Aoi`, `Kiika`, `Yamiko`, `Yuka`, `Yuka II`) with aligned wires; removed dead *Bible Black* / *Yosuga no Sora* helpers and updated `setup_gui.py` install checks + parallel `build_se(..., workers)`.
- **Upgrade tip:** Update **`EBOOT.PBP`** and run **Rebuild Scripts** in Luminous Hub (or **Convert & Prepare** if upgrading from `<v0.1.29`).

---

## v0.1.29

- **Fixed `PACKTYPE=0` BMP RGB/orientation (`tools/gpk_extract.py`):** System-nnn uncompressed BMPs (`ev0.gpk` event CGs and `PACKTYPE=0` BGs) are stored top-down in BGR byte order; fixed channel swap and vertical flip so all event CGs render upright with authentic RGB colors (verified on `ev0101a`).
- **Real `LoadMask` RLE+XOR decoder (`tools/gpk_extract.py`):** implemented `CPicture::LoadMask` / `LoadPackedDWQData` for `PACKTYPE=2A` (522/522), `PACKTYPE=7A` (19/19), and `PACKTYPE=3A` (3/3) — **544/544 sprites decoded (`fail=0`, ~36s single-thread)** with clean alpha edges and zero trapped background holes.
- **4:3 BGs, GU-safe panning & main-loop BGM (`tools/build_clown_data.py`, `tools/spt_compile.py`):** saves `4:3` BGs/CGs as `368×272` (16 px GU stride, halves PSP pow2 VRAM), keeps exact aspect ratio `<=512×512` for panning BGs/CGs, parallelizes 216 SE conversions, and resolves BGM `_2` main loops instead of `_1` intros.
- **Prologue `cl_op1`, NVL text, speakers & true branching (`src/vn_vm.cpp`, `src/vn_render.cpp`, `src/vn_engine.hpp`, `src/vn_saves.cpp`, `tools/spt_compile.py`):**
  - `VnEngine::start()` launches `scenarios_.front()` (`cl_op1`) instead of skipping straight to `cl_01`.
  - Fixed `op1` pitch-black beats (`mode 10` `EFFECT_FADEIN` no longer emits `OP_BLACKOUT`; `_coalesce_beat_ops()` drops prior blackouts superseded by `OP_CG`), and added `OP_WAIT` for standalone `DRAW` title cards (`cl_op1`: `BLK=0`, `WAIT=78`).
  - Compiled `LPRINT`/`APPEND` (+375 NVL lines; total `39,114` lines, `12,364` voices), normalized `???` and JP parent speakers (`113` `???` restored), fixed `SELECT` prompt headers (`48` choices), and added integer `vars_` + RPN `OP_SET_VAR (36)` / `OP_END (37)` / compound `OP_IF` (`437` `OP_IF`, `311` `OP_SET_VAR`, `16` `OP_END`, `SCRIPTJUMP` to `cl_yuka`/`cl_yamiko`/`cl_yuka2`, live `cl_082` route dispatch, `0` bad jumps).
- **Accurate System-nnn FX & `SETEFFECTRECT` (`tools/spt_compile.py`, `src/vn_render.cpp`, `src/vn_vm.cpp`, `src/vn_engine.cpp`):** fixed `mode 8` (no longer shakes), `mode 17` (`OP_FLASH`), `mode 100` (real `EFFECT_HAIKEIYURE` shake: `176`), `mode 65` (fixed swapped `xStart`/`xEnd`), `mode 55` (sepia tone), `0x33330011` (`PREPAREOVERRAP` preserves sprites), real `fade` transition branch, `SDL_RenderSetClipRect()` on 4:3 stage, FX clock resets, `expr swap` without invisible blink, and `SETEFFECTRECT` sprite coordinates (`2,125/5,556` non-zero).
- **PSP Memory Stick I/O & gallery jump optimizations (`src/main.cpp`, `src/vn_engine.cpp`):** stopped `sync_breadcrumb()` from writing on every voiced line, cached `SaveLoad` slot metadata (no more 360 `fopen()/s`), and made `jump_to_cg()` simulate replay in RAM with zero intermediate `IMG_Load()` calls.
- **Identity cleanup & tests (`src/main.cpp`, `src/vn_render.cpp`, `src/music_player.cpp`, `src/vn_engine.hpp`, `tools/setup_gui.py`, `tests/test_spt_compile.py`):** replaced remaining *Bible Black* labels/colors, updated `kTotalScriptLines = 39114`, and expanded unit tests (`7/7` passing).
- **Upgrade tip:** Update **`EBOOT.PBP`** AND re-run **Convert & Prepare** (`build_clown_data.py` / setup launcher) to get clean `LoadMask` sprites, upright RGB event CGs, `368×272` BGs, `_2` BGM loops, and all Lote A–E script fixes.

---

## v0.1.28

- **Real System-nnn Story-VM compiler (`tools/spt_compile.py`):** compiles recursively from `story[0]` (`hdr[8]`/`hdr[9]` table), following `CALL_STORY (0x55560009)`, `SELECT (0x22220006)` / `CASE (0x55560008)`, `ASSIGN (cmd=5)`, and `IF/ELSIF/ELSE/ENDIF` with deterministic cross-day flags (`0x2bc..0x320`) and heroine route flags (`501..503` for Akane / Aoi / Kiika). Unlocks **38 real choices**, **289 `OP_IF`**, **210 `OP_JUMP`** (`0` invalid jumps across all 16 SPT scenarios) and eliminates duplicate uncalled prologue/replay blocks in `op1.spt`.
- **Verified System-nnn FX (`tools/spt_compile.py`):** compiles `0x0013` mode `8` -> `OP_SHAKE` (21 shakes), mode `20` -> `OP_FLASH` (286 flashes), and mode `52` -> `OP_TRANSITION` (323 fades).
- **Converter sprite width cap (`tools/build_clown_data.py`):** `_save_char()` now caps width via `min(272/h, 480/w)` for PSP GU safety.
- **Authentic em-dash rendering (`tools/spt_compile.py`, `src/vn_engine.cpp`):** preserves UTF-8 em-dash `—` (`U+2014`/`U+2015`) from script compilation through runtime rendering.
- **Upgrade tip:** Update **`EBOOT.PBP`** and run **Rebuild Scripts** in Luminous Hub (`v0.2.5+`) to unlock real story branching, clean `op1` prologue flow, and bytecode FX!

---

## v0.1.27

- **Deferred FX clocks & responsive transitions (`src/vn_engine.cpp`, `src/vn_vm.cpp`, `src/vn_render.cpp`):** defers `bg_fade`, `flash`, `camera`, `zoom`, `shake`, `char_fade`, `move_char`, and `trans_start` until the first rendered frame (`-1.f`/`-2.f`) so Memory Stick I/O never eats animations; pauses typewriter/Auto Mode during active transitions and lets Confirm (`X`) finish transitions immediately without skipping unread dialogue.
- **GU-aligned 32×18 streaming noise/mosaic transition (`src/vn_render.cpp`, `src/vn_engine.hpp`, `src/vn_engine.cpp`):** replaced the 46-rect per-frame noise fallback loop with a single cached `32×18` streaming texture (1 draw call, 2.3 KB VRAM), freed cleanly in `release_vram()` and `~VnEngine()`.
- **`SoftText` VRAM halving & `wrap_px` LRU cache (`src/soft_ui.hpp`, `src/soft_ui.cpp`):** renders pure-white glyph textures once and tints via hardware `SDL_SetTextureColorMod`/`AlphaMod` (cuts outlined/shadowed dialogue VRAM in half and stops fading alpha from thrashing cache), lowers PSP glyph cap to `48`, and caches the last 16 `wrap_px()` layouts to eliminate per-frame `TTF_SizeUTF8()` storms on 333 MHz MIPS.
- **Reduced Memory Stick FAT32 wear (`src/vn_vm.cpp`, `src/vn_render.cpp`):** raised periodic autosave interval from every `10` to every `25` lines (scenario transitions, choices, and pause/exit still save immediately).
- No script rebuild required — just update **`EBOOT.PBP`** (via Luminous Hub or GitHub Releases).
- Synced `kVersion` and `APP_VERSION` to **`0.1.27`**.

---

## v0.1.26

- **Instant memory-only Save/Load replay (`src/vn_engine.hpp`, `src/vn_saves.cpp`):** rewritten `load_state_file()` replays `0..saved.pc` in RAM with zero intermediate Memory Stick I/O, saves/restores `C <last_select>` (backward-compatible) for `OP_IF`/`OP_JUMP`, clears sprites on `OP_BLACKOUT`, and restores `plaque_date_`/`plaque_location_`, camera, zoom, CRT, and tone state.
- **Deterministic sprite Z-order (`src/vn_engine.cpp`):** switched sprite sorting to `std::stable_sort`.
- No script rebuild required — just update **`EBOOT.PBP`** (via Luminous Hub or GitHub Releases).
- Synced `kVersion` and `APP_VERSION` to **`0.1.26`**.

---

## v0.1.25

- **Setup Launcher reliability & Windows/Linux polish (`tools/setup_gui.py`, `tools/setup_base.py`):**
  - Fixed Python 3 `NameError` closure bug in conversion error dialogs.
  - Fixed **Play on PC** inside Linux AppImages (auto-injects bundled `usr/lib/player` into `LD_LIBRARY_PATH`) and Windows `pc_bin` DLL lookup, plus checks for `data/scripts` before launch.
  - Enabled **Windows HiDPI awareness** (`SetProcessDpiAwareness`), safe Windows PSP drive detection (`GetLogicalDrives` + `GetDriveTypeW` + `SetErrorMode`, zero "No Disk" popups), silent `CREATE_NO_WINDOW` `ffmpeg` calls, window icon (`iconphoto`), cross-platform fonts (`Segoe UI` / `Noto Sans`), remembered source/output folders, and `--version` CLI flag.
- Synced `kVersion` and `APP_VERSION` to **`0.1.25`**.

> **Note:** No copyrighted game files are included. Supply your own PC copy of the game.

---

# Luminous Clown Release Notes

## v0.1.24

- **Mapped real System-nnn `0x33330013` FX opcodes in `tools/spt_compile.py`:**
  - Mode `10`/`11`: fade/flash (`OP_BLACKOUT` / `OP_FLASH`).
  - Mode `65`: layer zoom (`OP_ZOOM`).
  - Mode `27`: mosaic transition (`OP_TRANSITION("mosaic")`).
  - Mode `55`/`29`: noise/wipe transition (`OP_TRANSITION("noise")`).
  - Mode `17`: horizontal slide transition (`OP_TRANSITION("slide_l")`).
- **Preserved distinct prologue `OP_CG` beats** (up to 3 per beat) in `_coalesce_beat_ops()` while deduplicating consecutive identical frames and throttling repeated FX per beat so PSP performance stays snappy.
- Synced `kVersion` and `APP_VERSION` to **`0.1.24`**.

> **Note:** No copyrighted game files are included. Supply your own PC copy of the game.

---

## v0.1.23

- **Performance optimization from `PERF_OPTIMIZATION_PROTOCOL.md` (`src/vn_engine.cpp`):**
  - Added early-return in `VnEngine::set_char()` when the exact same sprite is already active at the slot (eliminating redundant `IMG_Load()`, `SDL_ConvertSurfaceFormat()`, CPU pixel scans, and VRAM uploads on every `X` advance).
  - Added in-memory `bottom_pad` caching per sprite stem so `measure_surface_bottom_pad()` scans each sprite at most once per session.
- **Documented `op1.spt` prologue audit:** `op1.spt` contains `32` dialogue lines alongside **`689` `0x33330013` FX calls** (currently only `argc==6 && w[5]==54` flashes are mapped) and **`315` `0x33330015` picture loads** (aggressively collapsed by `_coalesce_beat_ops()`). Next step is mapping the remaining `0x33330013` modes (`65`, `55`, `27`, `29`, `66`).
- Synced `kVersion` and `APP_VERSION` to **`0.1.23`**.

> **Note:** No copyrighted game files are included. Supply your own PC copy of the game.

---

## v0.1.22

- **Fixed long-paragraph truncation & unbroken token overflow:** `SoftText::wrap_px()` now breaks long unbroken tokens safely (UTF-8), and the `Original` textbox raises the line cap to `7` so long paragraphs never cut off.
- Synced `kVersion` and `APP_VERSION` to **`0.1.22`**.

> **Note:** No copyrighted game files are included. Supply your own PC copy of the game.

---

## v0.1.21

- **Fixed critical installer bug:** `tools/setup_gui.py` was still an unadapted copy of `LuminousBlack`'s installer (`GITHUB_REPO = "nikita-crt/LuminousBlack"`, `GAME_FOLDER_NAME = "LuminousBlack"`, importing `a98_extract`/`build_black_data`). Rewired it to **`nikita-crt/LuminousClown`**, **`LuminousClown`**, **`dwq/`/`spt/`/`wgq/`/`vaw/`/`cdvaw/`**, and **`build_clown_data.py`**.
- Synced `kVersion` (`0.1.8` → **`0.1.21`**) and `APP_VERSION` (`0.1.18` → **`0.1.21`**).

> **Note:** No copyrighted game files are included. Supply your own PC copy of the game.

---

## v0.1.20

- Connected visual rendering for **`OP_ZOOM`**, **`OP_SHAKE`**, and **`OP_TRANSITION`** (`eyelid`, `slide_*`, `noise`/`mosaic`) inside `LuminousClown`'s centered `4:3` (`362×272`) stage in `src/vn_render.cpp`, including automatic overscan zoom during camera pans/shakes.
- Confirmed `op1.spt`'s `Mashiro` prologue narration (`"It happened once upon a time..."`) is present inside `op1.spt` (`@81606`).

> **Note:** No copyrighted game files are included. Supply your own PC copy of the game.

---

## v0.1.19

- Brought **`LuminousClown`** up to parity with the modern **`LRVN` screen effects opcode set** (`OP_SHAKE = 32`, `OP_ZOOM = 33`, `OP_FX = 34`, `OP_TRANSITION = 35`) in `src/vn_engine.hpp` and `src/vn_vm.cpp`.
- Automatically hides the **dialogue textbox and quick bar** during active BG crossfades and transitions (`bg_fade_active_ || trans_active_`).
- Increased bottom padding above the **`◆` advance diamond** (`12px → 18px`) in the `Original` textbox so 4–5 line paragraphs no longer crowd the indicator.

> **Note:** No copyrighted game files are included. Supply your own PC copy of the game.

---

## v0.1.18

- Restored real interactive **System-nnn `SELECT` (`0x22220006`) choice menus** in `tools/spt_compile.py` (previously `choices: 0` after `v0.1.11` skipped header jump-tables):
  - Deduplicates header `SELECT` blocks by normalized first option (keeping the full option list) and re-inserts each choice directly before its matching dialogue branch line (`15` story choices restored across `01`, `02`, `03`, `04`, `akane`, `kiika`, `yuka`).
  - Automatically skips `op1.spt`'s `"Watch the Prologue?"` menu so gameplay still opens cleanly into the prologue.

> **Note:** No copyrighted game files are included. Supply your own PC copy of the game.

---

## v0.1.17

- **Massive PSP advance-speed fix (`_coalesce_beat_ops()` in `tools/spt_compile.py`):** System-nnn emits up to **26 back-to-back `OP_CG` / `OP_SE` / `OP_BGM` calls** between two dialogue lines (especially in `op1.spt`), forcing the PSP to synchronously decode dozens of discarded PNGs from Memory Stick on every `X` press. Coalescing keeps only the final effective CG, BGM, and sprites per beat (**26 → 1 decode per press**).

> **Note:** No copyrighted game files are included. Supply your own PC copy of the game.

---

## v0.1.16

- **Fixed upside-down & blue-tinted character sprites** (`tools/gpk_extract.py`): Black Cyc `PACKTYPE=2A` BMPs store rows top-down in `BGR` byte order; now swapped `BGR → RGB` and flipped upright (`FLIP_TOP_BOTTOM`) during extraction.
- **Updated Flowchart nodes** (`src/main.cpp`): replaced leftover *Bible Black* node IDs (`bb02`..`bb09`) with *Gore Screaming Show* (`cl_op1` Prologue, `cl_01`..`cl_05`, `cl_akane`, `cl_aoi`, `cl_kiika`).

> **Note:** No copyrighted game files are included. Supply your own PC copy of the game.

---

## v0.1.15

- Added the real **`op1.spt` prologue** to the front of `STORY_ORDER` (`tools/build_clown_data.py`), verified by running `gss.exe` live under headless `Xvfb`.
- Updated the **`Original` textbox** (`src/vn_render.cpp`) to match the real PC `gss.exe` window: clean translucent dark charcoal band flush with the bottom of the `4:3` (`362px`) stage, single glowing silver-white top hairline, zero side borders/corner diamonds, and the speaker name rendered cleanly **inside** the top-left of the band in pure white.

> **Note:** No copyrighted game files are included. Supply your own PC copy of the game.

---

## v0.1.14

- Filtered out non-character **`ta_*` / `taopm*` / `taev*`** UI, BG, and FX overlays (such as `ta_020100h`, `ta_bg070400`, `ta_effe_light01`, `ta_hearteffect05`) in `tools/spt_compile.py` so only real standing character sprites (`ta\d\d*`) emit `OP_CHAR` — fixes the garbled overlay transition right before `"...Oh, drat. I gotta hurry."`.

> **Note:** No copyrighted game files are included. Supply your own PC copy of the game.

---

## v0.1.13

- Added **System-nnn screen flash & fade-to-black cues** (`cmd=7, 0x33330013` with `type=54`: `RGB(255,255,255)` → `OP_FLASH("white", ms)`, `RGB(0,0,0)` → `OP_BLACKOUT(ms)`, crimson → `OP_FLASH("red", ms)`) in `tools/spt_compile.py`, restoring the dramatic transitions (such as the flash into/out of `"Welcome home."`).

> **Note:** No copyrighted game files are included. Supply your own PC copy of the game.

---

## v0.1.12

- Dynamic **`Original` textbox height** (`src/vn_render.cpp`): keeps the sleek compact `362×66` frame for short lines and expands cleanly for 4+ line paragraphs (`pad_y + draw_lines * eff_line_h + cursor_pad`) so dialogue never clips off the bottom border.

> **Note:** No copyrighted game files are included. Supply your own PC copy of the game.

---

## v0.1.11

- Fixed bogus choice menu appearing over a black screen at the very start of scenarios (`tools/spt_compile.py`): System-nnn places prologue route/jump-table `0x22220006` `SELECT` blocks before the first real line of dialogue (`stats["lines"] == 0`); these are now skipped so each scenario opens cleanly on its real background and first line.

> **Note:** No copyrighted game files are included. Supply your own PC copy of the game.

---

## v0.1.10

- Tightened the **`Original`** dialogue textbox to align cleanly with the **`362px` `4:3` stage** (`362×66` default, single smooth translucent fill with zero two-tone horizontal seam, crisp crimson/gold hairline frame, and compact bottom-center advance diamond).

> **Note:** No copyrighted game files are included. Supply your own PC copy of the game.

---

## v0.1.9

- **Fixed `4:3` aspect ratio (`362×272` centered stage):** *Gore Screaming Show* is natively `800×600` (`4:3`); BGs, CGs, and multi-character sprite spreads now render at true `4:3` proportions centered on the `480×272` PSP screen with clean side pillarboxes (no horizontal stretching, zero re-extraction needed).
- **Removed black gap below the `Original` textbox:** box now sits flush at the bottom edge (`by = kScreenH - bh`), and the bottom quick bar is themed in matching blood-velvet & antique-gold instead of the leftover blue pill.
- **Redesigned choice menu (`render_choices()`):** crisp `342px` *Gore Screaming Show*-styled box fitted inside the `4:3` stage with gold/crimson selection bars.
- **Smoothstep BG crossfades:** replaced harsh linear fading with smoothstep easing (`0.26s` max) and clean `blackout_` fade-out.

> **Note:** No copyrighted game files are included. Supply your own PC copy of the game.

---

## v0.1.8

- Replaced the custom harlequin/tent XMB artwork with the **cohesive Luminous Series bunny branding** matching *Luminous Song* & *Luminous Muramasa*:
  - **`assets/logo_120.png`** & **`src/logo_data.h`**: Luminous stitched bunny recolored in a **Carnival Crimson → Antique Gold** gradient.
  - **`assets/ICON0.PNG`** (`144×80`): radial dark crimson vignette, crimson border, centered recolored bunny.
  - **`assets/PIC1.PNG`** (`480×272`): right-aligned sibling layout (crimson hairlines, radial glow, serif typography: `Luminous Clown` / `Gore Screaming Show · PSP` / `Black Cyc GPK/SPT · 18+ NSFW`).

> **Note:** No copyrighted game files are included. Supply your own PC copy of the game.

---

## v0.1.7

- Fixed `game.json` schema (`title`, `desktop_name`, `desktop_comment`, `game_name`, `engine`, `accent`, `min_scripts`, `has_voices`, `has_videos`, `video_source`) so Linux AppImage `gen_desktop.py` succeeds and GitHub Actions publishes the full **`v0.1.7`** release for **Luminous Hub**.

> **Note:** No copyrighted game files are included. Supply your own PC copy of the game.

---

## v0.1.6

- Fixed GitHub Actions Windows & Linux PyInstaller packaging (`tools/gpk_extract.py`, `tools/spt_compile.py`, `tools/build_clown_data.py` replacing leftover `LuminousBlack` `--add-data` entries in `.github/workflows/build.yml` and `packaging/appimage/build.sh`) so GitHub Releases publish cleanly and **Luminous Hub** resolves `LuminousClown` with no `Error`.

> **Note:** No copyrighted game files are included. Supply your own PC copy of the game.

---

## v0.1.5

- Added bespoke original dark-carnival XMB & launcher branding for **Luminous Clown** (zero copyrighted game assets):
  - **`assets/ICON0.PNG`** (`144×80`): crescent harlequin emblem with antique-gold filigree & crimson double border.
  - **`assets/PIC1.PNG`** (`480×272`): right-aligned moody big-top tent background with clean dark left side for the PSP XMB icon.
  - **`assets/logo_120.png`** & **`src/logo_data.h`**: transparent `120×120` launcher logo.

> **Note:** No copyrighted game files are included. Supply your own PC copy of the game.

---

## v0.1.4

- Polished the **`Original`** dialogue text box in `src/vn_render.cpp` to match *Gore Screaming Show*'s authentic Black Cyc PC layout (`800×190 @ y=410` scaled cleanly to `480×84` full-width on PSP):
  - Layered translucent blood-velvet gradient fill with crimson top bar, antique circus-gold double hairline, and harlequin corner accents.
  - Overlapping top-left speaker plaque with gold trim and pulsing **bottom-center** advance cursor (matching PC `printX1=380/800`).

> **Note:** No copyrighted game files are included. Supply your own PC copy of the game.

---

## v0.1.3

- Upgraded `tools/spt_compile.py` from a linear string-pool heuristic to an **exact System-nnn `SPT` bytecode compiler** (`uint32`-length-prefixed VM instructions + `msg_tbl` / `str_tbl` offset tables + `spt/bgmlist.xtx` + `spt/selist.xtx`):
  - **Voice cues:** `0` → **`11,588`** (`0x33330008` → `str_tbl`)
  - **BGM cues:** `0` → **`599`** (`0x33330007` → `bgmlist.xtx`, plus `OP_STOP_BGM`)
  - **SE cues:** `0` → **`1,877`** (`0x33330009` → `selist.xtx`)
  - **Choices (`OP_START_SELECT`):** `0` → **`45`** (`0x22220006` → `str_tbl`)
  - **Event CGs:** `257` → **`1,042`** · **Character sprites:** `1,158` → **`5,937`** · **BGs:** `4,806` → **`5,304`**
  - **Clean dialogue (`msg_tbl`):** **`36,969`** lines across `15` scenarios (`Speaker\r\nDialogue` split cleanly).
- Unit tests (`tests/test_spt_compile.py`): `3/3 OK`.

> **Note:** No copyrighted game files are included. Supply your own PC copy of the game.

---

## v0.1.2

- Added automatic **OST track title mapping** (`build_bgm_titles()` in `tools/build_clown_data.py` reads the user's `nya/listenbgmlist.xtx` and writes `bgm/titles.txt`, mapping `75 / 79` BGM files with zero hardcoded titles).
- Updated **Music Player** (`src/music_player.cpp`) to lazily load `data/bgm/titles.txt` and show the real OST track titles on both the LCD deck and playlist rows.

> **Note:** No copyrighted game files are included. Supply your own PC copy of the game.

---

## v0.1.1

- Added the `kMaxSeOggBytes` (`320 KB`) guard in `src/vn_audio.cpp` before `Mix_LoadWAV()` in `play_file_se()`, `play_se()`, and `play_env_se()` (verified all 216 current SE files are `<= 135.7 KB`).
- Fixed **Gallery** classification in `src/main.cpp` (`is_event_cg_entry()` / `is_utility_bg_entry()`) and synced `is_event_cg_name()` in `src/vn_saves.cpp` for *Gore Screaming Show* (`ev*` = 563 CGs, `01*`/`02*`/`03*` = 10 CGs, `bg*` = 163 scenery; removed *Bible Black*'s `kaisou`/`opscroll` utility filters).

> **Note:** No copyrighted game files are included. Supply your own PC copy of the game.

---

## v0.1.0

Initial native **PSP (480×272)** and **PC (Linux / Windows)** release of **Luminous Clown** (*Gore Screaming Show*).

- Pure-Python Black Cyc converter (`tools/gpk_extract.py`, `tools/spt_compile.py`, `tools/build_clown_data.py`):
  - `dwq/bg0.gpk`, `ev0.gpk`, `ta0.gpk` → `bg/` (`480×272`) & `char/` (cropped `RGBA` sprites)
  - `wgq/*.wgq` → `bgm/*.ogg` (direct copy, zero re-encoding)
  - `vaw/se/*.vaw` → `se/*.ogg`
  - `cdvaw/*.vpk` + `*.vtb` → `voice.pak` (`LRPK v1`, direct Ogg Vorbis copy)
  - `spt/*.spt` (`^ 0xFF`) → `scripts/cl_*.lrvn`
- Built-in `kMaxSeOggBytes` (`320 KB`) guard in `src/vn_audio.cpp` to prevent PSP audio stalls/OOMs.
- Unit tests (`tests/test_spt_compile.py`: `3/3 OK`).

> **Note:** No copyrighted game files are included. Supply your own PC copy of the game.
