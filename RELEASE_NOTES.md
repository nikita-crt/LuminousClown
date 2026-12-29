# Luminous Clown Release Notes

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
