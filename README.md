<div align="center">

<img src="assets/logo_120.png" alt="Luminous Clown logo" width="120">

# Luminous Clown

Bring your legal PC copy of **Gore Screaming Show** (Black Cyc `GPK` / `SPT`) to **PSP**, **PPSSPP**, **Windows**, and **Linux**.

![Platform](https://img.shields.io/badge/platform-PSP%20%7C%20PPSSPP%20%7C%20Windows%20%7C%20Linux-informational)
![Engine](https://img.shields.io/badge/engine-C%2B%2B17%20%2F%20SDL2-00599C)
![Version](https://img.shields.io/badge/version-v0.1.32-blue)
![Assets](https://img.shields.io/badge/game%20files-not%20included-green)
![License: MIT](https://img.shields.io/badge/license-MIT-green)

</div>

> [!CAUTION]
> **18+ / NSFW & Gore Horror Content Warning**
>
> *Gore Screaming Show* is an adult visual novel (**18+ / NSFW**) containing graphic violence, gore, disturbing horror imagery, and mature themes.
>
**Supported PC version:** *Gore Screaming Show* — PC JAST USA Windows edition (Black Cyc System-nnn `.GPK` / `.SPT`).

> This repository contains **ZERO copyrighted, NSFW, or explicit game content** — only original MIT-licensed engine code, conversion tools, open-source fonts, documentation, and original branding. You must supply your own legally obtained PC copy to build and run it.

---

## Features & Specs

- **Pure-Python Black Cyc extractor (`tools/gpk_extract.py`):** decodes `bg0` (`163`), `ev0` (`573`), `ta0` (`544` RGBA sprites with border flood-fill fallback), `wgq` (`79` direct Ogg copy), `vaw/se` (`216`), and `cdvaw` (`10,093` direct Ogg voice lines)
- **Script compiler (`tools/spt_compile.py`):** compiles `^ 0xFF` `SPTHEADER0` scripts directly to `LRVN v1`
- **24 OST track names** resolved from the user's `nya/listenbgmlist.xtx`
- **Themes:** *Carnival Crimson* & *Porcelain Big-Top* · custom textbox, choice cards & backlog palette
- **36 save slots**, exact choice/flag save/load, backlog w/ voice replay, auto/skip/rollback & Digital Museum
- **Right-aligned XMB art:** `PIC1.PNG` (`480×272`) keeps the left side clear so the PSP XMB game icon never covers the title or logo.

## Quick Setup

Download the latest release from **[GitHub Releases](https://github.com/nikita-crt/LuminousClown/releases/latest)**:

- **Windows:** extract `LuminousClown-Windows-and-PSP.zip` and run **`LuminousClownSetup.exe`** (includes PC player + `EBOOT.PBP`).
- **Linux:** download **`LuminousClownSetup-x86_64.AppImage`**, run `chmod +x LuminousClownSetup-x86_64.AppImage`, and launch it.
- **Update existing PSP install in one click:** use **[Luminous Hub](https://github.com/nikita-crt/LuminousHub/releases/latest)**.

### CLI Conversion

```bash
python3 tools/build_clown_data.py --game-dir "/path/to/Gore Screaming Show" --work "/path/to/work_dir"
```

---

## Luminous Series

| Project | Target | Themes | Latest |
| --- | --- | --- | --- |
| **[Luminous Rabbit](https://github.com/nikita-crt/LuminousRabbit)** | *Yosuga no Sora* (KiriKiri 2) | Sora Summer / Twilight Haruka | `v1.9.25` |
| **[Luminous Rabbits](https://github.com/nikita-crt/LuminousRabbits)** | *Haruka na Sora* (Entis GLS) | Sora Summer / Twilight Haruka | `v0.1.21` |
| **[Luminous Song](https://github.com/nikita-crt/LuminousSong)** | *Saya no Uta* (Nitroplus NPA) | Crimson Song / Saya Mist | `v0.1.21` |
| **[Luminous Milk](https://github.com/nikita-crt/LuminousMilk)** | *Milk inside a bag of milk* (Ren'Py) | Milk Void / Milk Static | `v0.1.17` |
| **[Luminous Prohibited](https://github.com/nikita-crt/LuminousProhibited)** | *euphoria* (YU-RIS v474) | Prohibited Slate / Clinical White | `v0.1.20` |
| **[Luminous Black](https://github.com/nikita-crt/LuminousBlack)** | *Bible Black* (ActiveSoft A98) | Obsidian Gold / Crimson Ritual | `v0.1.22` |
| **[Luminous Agape](https://github.com/nikita-crt/LuminousAgape)** | *Maggot Baits* (YU-RIS v481) | Agape Amber / Amber Parchment | `v0.1.21` |
| **[Luminous Dead](https://github.com/nikita-crt/LuminousDead)** | *Dead Days* (YU-RIS v500) | Dead Ash / Overcast Mist | `v0.1.21` |
| **[You Me and Luminous](https://github.com/nikita-crt/YouMeAndLuminous)** | *You and Me and Her* (Nitroplus NPK3) | Miyuki Rose / Sakura Daylight | `v0.3.7` |
| **[Luminous Muramasa](https://github.com/nikita-crt/LuminousMuramasa)** | *Full Metal Daemon Muramasa* (Nitroplus NPK3) | Forged Crimson / Ivory Washi | `v0.1.22` |
| **[Luminous Clown](https://github.com/nikita-crt/LuminousClown)** | *Gore Screaming Show* (Black Cyc GPK/SPT) | Carnival Crimson / Porcelain Big-Top | `v0.1.21` |
| **[Luminous Hub](https://github.com/nikita-crt/LuminousHub)** | All-in-one PSP `EBOOT.PBP` Updater | Detects PSP, update status & self-update | `v0.1.23` |

---

## License & Credits

MIT License (`LICENSE`). *Gore Screaming Show* is © Black Cyc. MIT-licensed fan engine/preservation project.
