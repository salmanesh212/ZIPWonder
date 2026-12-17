<p align="center">
  <img src="design/BRAND_ASSETS/zipwonder-mark.svg" alt="ZipWonder logo" width="104">
</p>

<h1 align="center">ZipWonder</h1>

<p align="center">
  <strong>The archive manager that explains itself.</strong><br>
  Compress and extract ZIP and TAR archives in a calm, modern window — and never let a booby-trapped
  archive write outside the folder you chose.
</p>

<p align="center">
  <a href="https://github.com/salmanesh212/ZIPWonder/actions/workflows/ci.yml"><img alt="CI" src="https://github.com/salmanesh212/ZIPWonder/actions/workflows/ci.yml/badge.svg"></a>
  <img alt="Version" src="https://img.shields.io/badge/version-0.1.0%20pre--release-orange">
  <img alt="Platform" src="https://img.shields.io/badge/platform-Windows%2011-0078D4">
  <img alt="C++20" src="https://img.shields.io/badge/C%2B%2B-20-informational">
  <img alt="Qt 6.10" src="https://img.shields.io/badge/Qt-6.10%20Quick-41CD52">
  <img alt="Licence" src="https://img.shields.io/badge/licence-proprietary-lightgrey">
</p>

<p align="center">
  <img src="design/screenshots/m10/en-light-01-accueil.png" alt="ZipWonder home screen, light theme" width="49%">
  <img src="design/screenshots/m10/en-dark-02-archive.png" alt="ZipWonder archive browser, dark theme" width="49%">
</p>
<p align="center"><sub>Real screenshots of the compiled application — not mock-ups.</sub></p>

---

> [!NOTE]
> **Pre-release 0.1.0, Windows 11 only.** Everything described below works and is covered by tests. The
> installer is not code-signed yet, Windows 10 has not been tried, and Linux is **planned, not
> implemented**. See [What's next](#whats-next).

## Contents
- [At a glance](#at-a-glance)
- [Features](#features)
- [Right-click in Explorer](#right-click-in-explorer)
- [Safe extraction](#safe-extraction)
- [Supported formats](#supported-formats)
- [Install](#install)
- [Screenshots](#screenshots)
- [Architecture](#architecture)
- [Build and test](#build-and-test)
- [Project layout](#project-layout)
- [What's next](#whats-next)
- [Clean-room policy](#clean-room-policy) · [Licence](#licence)

## At a glance

|   |   |
|---|---|
| 🎯 **Two clear actions** | *Compress* and *Extract*, each accepting dropped files. Everything else is one `Ctrl K` away. |
| 🛡️ **Plans before it writes** | Every entry is checked before a single byte reaches the disk. Risky entries are shown, never silently written. |
| 🖱️ **Lives in Explorer** | *Extract here*, *Extract to "name"*, *Compress*, *Open with ZipWonder* — right from the context menu. |
| 🌍 **Three languages** | French, English and Arabic, with a true right-to-left layout. |
| 🎨 **Designed, not decorated** | Light and dark themes, three text sizes, reduced motion, one colour system from design tokens. |
| 🔍 **Honest** | The window only offers what a format really supports, and each supported feature has an automated test. |

## Features

| Area | What you get |
|---|---|
| Home | *Compress* and *Extract*, drag and drop, recent archives |
| Archive browser | Folder tree, sortable table, details panel, a **"To review"** group for risky entries; adapts to narrow windows |
| Extraction | Suggested sub-folder, conflict estimate, a clear warning for unsafe archives (*Cancel* is the default) |
| Conflicts | Both files side by side (size, date, "newer", "larger"); **Keep both** is the default; "apply to all" |
| Progress | Current file, pause / resume / cancel, run in background; speed and time left only when reliable |
| Creation | ZIP, TAR, TAR.GZ, TAR.BZ2 with goals *Smaller*, *Faster*, *Share*; every new archive is re-read, and deleted if the check fails |
| Command palette | `Ctrl K`: every action, plus search inside the open archive |
| Appearance | Light / dark / system theme; text size 100 / 115 / 130 %; reduced motion; title bar merged into the header |
| Windows | Explorer menu, *Open with* for .zip .tar .tgz .gz .bz2 (your default app is left alone), Start menu shortcut |

<details>
<summary><b>Keyboard shortcuts</b></summary>

| Shortcut | Action |
|---|---|
| `Ctrl K` | Command palette |
| `Ctrl O` | Open an archive |
| `Ctrl N` / `Ctrl Shift N` | Compress files / a folder |
| `Ctrl E` | Extract |
| `Ctrl T` | Test the archive |
| `Ctrl W` | Close the archive |
| `Ctrl ,` | Settings |

</details>

## Right-click in Explorer

<p align="center">
  <img src="design/screenshots/m10/windows/explorer-menu-zip.png" alt="Windows 11 context menu on photos.zip showing the ZipWonder submenu: Extract here, Extract to photos, Open with ZipWonder" width="560">
</p>

The entries adapt to what you select: an archive gets *Extract here*, *Extract to "name"* and *Open with
ZipWonder*; files and folders get *Compress with ZipWonder*. Very large selections (tested with 400 files)
are passed through a temporary list file that ZipWonder deletes after reading.

The menu is a small COM DLL with no Qt inside, so Explorer stays fast. With a trusted signature it
appears in the new Windows 11 menu (shown above, captured in Windows Sandbox); without one, the installer
puts the same entries in the classic menu (*Show more options*).

## Safe extraction

ZipWonder never hands the disk to a library. It writes every extracted file itself, in **two phases**:

1. **Plan** — every entry is checked without touching the disk: paths using `..`, absolute paths, drive
   letters, network paths, links, device files, NTFS streams (`name:stream`), reserved names (`CON`,
   `NUL`…) and invalid characters.
2. **Write** — only the entries the plan allows, each under a temporary name, renamed when complete.
   Cancelling or an error leaves no half-written file.

<p align="center">
  <img src="design/screenshots/m10/windows/unsafe-archive-from-explorer.png" alt="ZipWonder showing piege-chemin.zip: one item tries to write outside the extraction folder, marked Outside folder, nothing extracted without consent" width="760">
</p>
<p align="center"><sub>A booby-trapped archive opened from the Explorer menu in Windows Sandbox: the entry
<code>../../Users/Public/zw-piege.bat</code> is flagged before anything is written.</sub></p>

- **Nothing is written outside the chosen folder.** You choose: extract only the safe files, extract
  everything but keep risky files inside the folder, or cancel (the default).
- **Links, device files and hidden NTFS streams are never created**; they are listed and reported.
- **Mark of the Web**: files from an archive downloaded from the Internet keep that mark.
- Modification times stored in the archive are preserved.

Each claim is covered by automated tests (`tests/security/`, `tests/services/`). Booby-trapped archives
were also replayed from the real Explorer menu in **Windows Sandbox** (44 of 44 checks): nothing was
written outside the folder or before consent. ZipWonder is still not called "secure": its protections are
exactly as strong as their tests.

## Supported formats
Formats are detected from their content, not their extension.

| Format | List | Extract | Test | Create | Backend |
|---|:-:|:-:|:-:|:-:|---|
| ZIP (Deflate, Store, bzip2) | ✓ | ✓ | ✓ | ✓ | minizip-ng (zlib licence) |
| TAR | ✓ | ✓ | ✓ | ✓ | written for ZipWonder from the POSIX standard |
| TAR.GZ | ✓ | ✓ | ✓ | ✓ | ZipWonder TAR + zlib |
| TAR.BZ2 | ✓ | ✓ | ✓ | ✓ | ZipWonder TAR + bzip2 |
| 7z, xz, RAR, lone .gz / .bz2 | recognised and refused with a clear message | | | | — |

Not supported yet: encrypted archives. Files larger than 4 GiB have not been tested.

## Install

ZipWonder installs **for the current user only**, without administrator rights, in
`%LOCALAPPDATA%\Programs\ZipWonder`.

| | |
|---|---|
| **Installer** `ZipWonder-0.1.0-setup.exe` | Inno Setup; adds ZipWonder to *Installed apps* so it can be removed from Windows Settings. Tested in Windows Sandbox: install, menu, *Open with*, uninstall (18 of 18 checks). |
| **Scripts** (developers, test machines) | `Install-ZipWonder.ps1` / `Uninstall-ZipWonder.ps1` in the prepared folder. |

> [!IMPORTANT]
> The installer is **not code-signed** in 0.1.0. Windows SmartScreen will warn on first launch, and the
> right-click entries go to the classic menu (*Show more options*). See
> [ADR-0009](docs/decisions/ADR-0009-livraison-v1.md).

## Screenshots
66 captures of the compiled application — French, English and Arabic, light and dark — are in
[`design/screenshots/m10/`](design/screenshots/m10/).

| Extract | Unsafe archive warning |
|---|---|
| ![Extract dialog](design/screenshots/m10/en-light-03-extraire.png) | ![Unsafe archive warning](design/screenshots/m10/en-light-04-avertissement.png) |
| **Progress** | **Conflict** |
| ![Progress](design/screenshots/m10/en-dark-07-progression.png) | ![Conflict](design/screenshots/m10/en-dark-08-conflit.png) |
| **Create an archive** | **Command palette** |
| ![Create](design/screenshots/m10/en-light-06-compresser.png) | ![Command palette](design/screenshots/m10/en-dark-05-palette.png) |
| **Arabic, right to left** | **Settings** |
| ![Arabic home](design/screenshots/m10/ar-light-01-accueil.png) | ![Settings](design/screenshots/m10/en-light-10-reglages.png) |

## Architecture

<p align="center">
  <img src="docs/architecture/zipwonder-architecture.svg" alt="ZipWonder architecture: a right-click in Explorer or a click in the Qt Quick UI starts a job on a worker thread; services detect the format, plan every entry, then SafeWriter writes only safe entries into the destination folder" width="100%">
</p>
<p align="center"><sub>From a click to a safely extracted file. Generated with
<a href=".claude/skills/archify/">Archify</a>; every box is traced to the source code (commit
<code>e44b3c5</code>).</sub></p>

```
src/app          entry point (ZipWonder.exe)
src/ui           Qt Quick module ZipWonder.Ui: screens, dialogs, "Signal" design system, launch requests
src/services     jobs: inspect, extract, test, create; progress, pause, cancel
src/security     extraction plan (pure path checks) and safe writer (Windows / POSIX)
src/formats      static format registry, ZIP reader/writer, TAR reader/writer
src/compression  gzip and bzip2 streams
src/core         status codes, cancellation, progress, logging (zw.* categories)
shell/windows    Explorer context-menu DLL (IExplorerCommand, no Qt)
```

- **Stack**: C++20, Qt 6.10 (Qt Quick), CMake presets, vcpkg (zlib, bzip2, minizip-ng), Inno Setup.
- **Design**: colours come only from [`design/tokens/signal.colors.json`](design/tokens/signal.colors.json).
- **Decisions**: recorded as ADRs in [`docs/decisions/`](docs/decisions/); full architecture in
  [`docs/architecture/ARCHITECTURE_M4.md`](docs/architecture/ARCHITECTURE_M4.md).

## Build and test

Requirements (Windows): Visual Studio 2022 Build Tools (C++), Windows SDK, Qt 6.10.3 for MSVC 2022
64-bit, CMake ≥ 3.24, vcpkg. Details in [docs/development/BUILD.md](docs/development/BUILD.md).

```powershell
.\scripts\build.ps1 -Preset msvc-debug     # configure, build, run all tests
.\scripts\build.ps1 -Preset msvc-release   # optimised build
.\scripts\build.ps1 -Preset msvc-asan      # with AddressSanitizer
```

| Test layer | What it covers | Result |
|---|---|---|
| Unit and integration (15 suites) | formats, extraction planner, safe writer, jobs, damaged archives, UI controllers, QML smoke test, contrast, command line, context-menu logic and the real DLL | pass in Debug, Release and ASan |
| CI on GitHub | Windows (MSVC) and Linux (Ubuntu 24.04, GCC, 13 non-Windows suites) | passing |
| Windows Sandbox | real install, Explorer menu, booby-trapped archives, 400-file selection, uninstall | 44 / 44 (scripts), 18 / 18 (setup.exe) |

Sandbox tests run in a throw-away Windows; nothing is installed on your PC:

```powershell
.\packaging\windows\Build-ZipWonderPackage.ps1 -Preset msvc-release -NoSign -Setup
.\tools\sandbox\Start-SandboxTests.ps1           # install scripts + full scenario
.\tools\sandbox\Start-SandboxTests.ps1 -Setup    # the setup.exe installer
```

## Project layout
```
src/        application source (see Architecture)
shell/      Windows context-menu DLL (no Qt)
tests/      automated tests
packaging/  sparse package manifest, Inno Setup installer, install and uninstall scripts
tools/      icon generator, Windows Sandbox integration tests
design/     direction, tokens, components, brand assets, real screenshots
docs/       architecture, decisions (ADR), development guides, licences
scripts/    build script
SPEC.md     approved behavioural specification
```

## What's next
Done: specification, engine, safe extraction, main interface, Windows integration and delivery
(every milestone up to M8, then M10).

**Not implemented yet:**
- **Code signing** — removes the SmartScreen warning and enables the new Windows 11 menu for everyone.
- **Linux (M9, postponed)** — the core already builds and passes its tests on Linux in CI, but there is
  no Linux app yet: AppImage / Flatpak, Nautilus, Dolphin and Nemo integration are planned.
- File preview, update checking, encrypted archives.
- More formats (7z, RAR reading) only after licence and origin checks.

Before a wide release: tests with real users, a native review of the Arabic text, and a screen-reader
(Narrator) pass.

## Clean-room policy
ZipWonder is written without access to the source code, decompilation or binaries of any other archiver.
It relies only on the approved [`SPEC.md`](SPEC.md), public format specifications and official platform
documentation.

## Licence
Proprietary for now. © 2026 Mohamed Salmane SHAME. All rights reserved.
Third-party components (Qt under LGPLv3, minizip-ng, zlib, bzip2, IBM Plex fonts under SIL OFL 1.1) are
listed in [docs/licenses/THIRD_PARTY_NOTICES.md](docs/licenses/THIRD_PARTY_NOTICES.md).
