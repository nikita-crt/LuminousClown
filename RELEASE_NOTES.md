# Luminous Clown Release Notes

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
