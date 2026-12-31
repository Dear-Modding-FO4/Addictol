<div align="center">

<img src="Pics/logo.png" alt="Addictol" width="640">

# Addictol

**Engine fixes, crash fixes, and performance patches for Fallout 4 in one F4SE plugin.**

Addictol consolidates proven work from Buffout 4, X-Cell, Mentats, Escape Freeze Fix,
Baka MaxPapyrusOps, Interior NavCut Fix, and Faster Workshop alongside fixes developed here.

<br>

[![CI](https://img.shields.io/github/actions/workflow/status/Dear-Modding-FO4/Addictol/xmake.yml?branch=master&style=for-the-badge&label=CI&logo=githubactions&logoColor=white)](https://github.com/Dear-Modding-FO4/Addictol/actions/workflows/xmake.yml)
[![Release](https://img.shields.io/github/v/release/Dear-Modding-FO4/Addictol?style=for-the-badge&label=release&color=orange)](https://github.com/Dear-Modding-FO4/Addictol/releases/latest)
[![License](https://img.shields.io/badge/license-GPL--3.0%20with%20exception-blue?style=for-the-badge)](LICENSE)

[![Fallout 4](https://img.shields.io/badge/Fallout%204-OG%20%C2%B7%20NG%20%C2%B7%20AE-3a7d44?style=for-the-badge)](#requirements)
[![C++23](https://img.shields.io/badge/C%2B%2B-23-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)](xmake.lua)
[![Platform](https://img.shields.io/badge/platform-Windows%20x64-0078D6?style=for-the-badge&logo=windows&logoColor=white)](#building)

<sub>[Requirements](#requirements) · [Features](#features) · [Changelog](CHANGELOG.md) · [Installation](#installation) · [Configuration](#configuration) · [Menu](#menu) · [Building](#building) · [Contributing](#contributing) · [License](#license)</sub>

</div>

---

## Requirements

| Requirement | Details |
|---|---|
| **Fallout 4** | OG **1.10.163**, NG **1.10.984**, or AE **1.11.240**. One DLL supports all three. |
| **[Fallout 4 Script Extender (F4SE)](https://f4se.silverlock.org/)** | Required for the matching game runtime. |
| **[Address Library for F4SE](https://www.nexusmods.com/fallout4/mods/47327)** | Required for the matching game runtime. Addictol will refuse to load without it. |
| **[DearModdingUI](https://github.com/Dear-Modding-FO4/DearModdingUI)** | Install version **0.3.0** or newer separately for the in-game menu. Addictol runs without the menu when the host is absent or older. |

---

## Features

Most modules can be toggled independently; a small set of core modules is mandatory.

| Capability | Implementation |
|---|---|
| **Stability and crash fixes** | Guards invalid engine state, repairs shutdown and loading faults, and fixes known crashes across gameplay, rendering, animation, and UI paths. |
| **Memory, I/O, and compression** | Replaces game allocators, accelerates zlib and save compression, and reduces file and co-save overhead. |
| **Performance and limits** | Optimizes workshop and configuration lookups, raises archive and handle limits, and removes avoidable engine bottlenecks. |
| **Engine and gameplay correctness** | Fixes Papyrus GC, navmesh cuts, input switching, audio state, encounter zones, crafting, and other engine behavior. |
| **Visuals and display** | Corrects facegen, viewmodel shading and depth of field, high-DPI behavior, bloom, local maps, and fullscreen transitions. |
| **Diagnostics and telemetry** | Reports load-order hazards and module outcomes, with optional sampled memory, frame, decompression, stability, and audio telemetry. |

> [!NOTE]
> Crash logging is separate: use [AddictolCrashLogger](https://github.com/Dear-Modding-FO4/AddictolCrashLogger).

---

## Installation

Install with a mod manager, or extract the release archive into the Fallout 4 `Data` directory:

```text
Data\
├─ F4SE\Plugins\
│  └─ Addictol.dll, Addictol_*.ini
└─ Scripts\{Addictol,XCELL}.pex
```

The archive also contains `Addictol.pdb` and Papyrus source files; neither is required to play.

Use the [latest stable release](https://github.com/Dear-Modding-FO4/Addictol/releases/latest) for
normal installations. Development prereleases are published from `master` as
`vMAJOR.MINOR.PATCH-dev.RUN`; they contain newer unpromoted changes and are available from the
[full releases list](https://github.com/Dear-Modding-FO4/Addictol/releases).

---

## Configuration

Addictol ships `Data\F4SE\Plugins\Addictol.toml` with every setting documented and
commented out at its default. Uncomment a line to change it, or use the in-game menu:

```toml
[Fixes]
bUnalignedLoad = false
```

The Settings page saves changes automatically when you finish editing a control.
If `AddictolCustom.toml` exists, menu edits go there and override `Addictol.toml` key by key.
Otherwise, edits go to `Addictol.toml`. A changed setting shows when it needs a restart.

`[Telemetry] bEnabled` is the master switch (off by default). When off, it overrides all other
telemetry options, including operation profiling, and disables `[Warnings] bSlowPlugin`.

Addictol writes `Addictol.log` to `Documents\My Games\Fallout4\F4SE\`. It records which modules
loaded, were disabled, or skipped; check it first when something is not working.

---

## Menu

Press **End** to open the DearModdingUI menu (rebindable in its settings).

| Page | Contents |
|---|---|
| **Home** | Runtime, live module summary, project links, FAQ, and mod evaluation guide. |
| **Settings** | All Addictol settings, grouped by area. The menu search finds each one. |
| **Modules** | Every registration outcome, with search, outcome filters, skip reasons, and a button that opens the setting of a disabled module. |
| **Changelog** | Released versions and their notes from the canonical [changelog](CHANGELOG.md). |
| **Telemetry** | Overview, Memory, Decompression, Stability, and Audio panels when telemetry is enabled. |
| **Facegen Exceptions** | Facegen exception coverage and an editor that saves each change. |
| **Log Control** | Session-only record and flush levels with the live output rate. |

---

## Building

Clone recursively to initialize dependencies:

```powershell
git clone --recurse-submodules https://github.com/Dear-Modding-FO4/Addictol.git
cd Addictol
```

### xmake (recommended)

```powershell
xmake build Addictol
```

To build and run tests:

```powershell
xmake build vmm-tests
.\.Build\Tests\vmm-tests.exe
```

### MSBuild / Visual Studio

Build with Visual Studio 2022 or standalone Build Tools using the pinned `v143` toolset:

```powershell
MSBuild VC/Addictol.sln -p:Configuration=Release -p:Platform=x64
```

### Menu preview

The menu opens without the game in `dmui-preview.exe`, from the
[DearModdingUI releases](https://github.com/Dear-Modding-FO4/DearModdingUI/releases). Copy
`data\Interface\Translations` into the preview's `Data\Interface`, then:

```powershell
xmake build menu-preview
.\dmui-preview.exe .Build\Preview\AddictolMenuPreview.dll
```

Both build systems stage Addictol's DLL and authored payload under `.Build\`. Install DearModdingUI
separately for the in-game menu.

---

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md) for development setup, the module model, cross-runtime
address rules, and pull request requirements.

---

## License

GPL-3.0 with a Modding Exception. See [LICENSE](LICENSE) and [EXCEPTIONS](EXCEPTIONS).
