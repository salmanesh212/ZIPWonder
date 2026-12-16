<p align="center">
  <img src="design/BRAND_ASSETS/zipwonder-mark.svg" alt="ZipWonder logo" width="112">
</p>

<h1 align="center">ZipWonder</h1>

<p align="center">
  <strong>A design-first, cross-platform archive manager built with C++20 and Qt 6.</strong><br>
  Beautiful UX · safe extraction · extensible archive formats
</p>

<p align="center">
  <img alt="Status" src="https://img.shields.io/badge/status-early%20development-orange">
  <img alt="Milestone" src="https://img.shields.io/badge/milestone-M8%20(Windows%20integration)-blue">
  <img alt="C++20" src="https://img.shields.io/badge/C%2B%2B-20-informational">
  <img alt="Qt 6.10" src="https://img.shields.io/badge/Qt-6.10-41CD52">
  <img alt="Licence" src="https://img.shields.io/badge/licence-proprietary-lightgrey">
</p>

<p align="center">
  <img src="design/screenshots/m7/en-light-01-accueil.png" alt="ZipWonder home screen, light theme" width="49%">
  <img src="design/screenshots/m7/en-dark-02-archive.png" alt="ZipWonder archive browser, dark theme" width="49%">
</p>
<p align="center"><sub>Real screenshots from the compiled application (not mock-ups).</sub></p>

---

> **Status: early development.** ZipWonder can open, browse, extract, test and create ZIP, TAR, TAR.GZ
> and TAR.BZ2 archives from its own interface, on **Windows 11**. It is not packaged yet.
> Everything listed under [Roadmap](#roadmap) is **not implemented**.

## Contents
- [Why ZipWonder](#why-zipwonder)
- [Features](#features)
- [Supported formats](#supported-formats)
- [Safe extraction](#safe-extraction)
- [Screenshots](#screenshots)
- [Architecture](#architecture)
- [Build and test](#build-and-test)
- [Project layout](#project-layout)
- [Roadmap](#roadmap)
- [Clean-room policy](#clean-room-policy)
- [Licence](#licence)

## Why ZipWonder
Archive tools are often powerful but dated and confusing. ZipWonder aims to feel modern and trustworthy:
two clear main actions (**Compress** and **Extract**), honest information about what the app can and cannot
do, and protection against booby-trapped archives explained in plain words.

## Features
What works today, on Windows 11:

| Area | What you get |
|---|---|
| Home | Two big actions, *Compress* and *Extract*, each accepting dropped files; recent archives |
| Archive browser | Folder tree, sortable table, details panel, a **"To check"** group for risky entries, status bar; adapts to narrow windows |
| Extraction | Destination folder with suggested sub-folder, conflict estimate, warning dialog for unsafe archives (*Cancel* is the default) |
| Conflicts | Both files compared side by side (size, date, "newer", "larger"); **Keep both** is the default, "apply to all" checkbox |
| Progress | Percentage, current file, pause / resume / cancel, run in background; speed and time left shown only when reliable |
| Creation | ZIP, TAR, TAR.GZ, TAR.BZ2; goals *Smaller*, *Faster*, *Share*; every new archive is re-read and deleted if the check fails |
| Command palette | `Ctrl K` for actions and for searching inside the open archive |
| Appearance | Light, dark and system themes; text size 100 / 115 / 130 %; reduced motion |
| Languages | French, English and Arabic with full right-to-left layout (Arabic still needs a native review) |

**Keyboard shortcuts**

| Shortcut | Action |
|---|---|
| `Ctrl K` | Command palette |
| `Ctrl O` | Open an archive |
| `Ctrl N` / `Ctrl Shift N` | Compress files / a folder |
| `Ctrl E` | Extract |
| `Ctrl T` | Test the archive |
| `Ctrl W` | Close the archive |
| `Ctrl ,` | Settings |

## Supported formats
Formats are detected from their content, not their extension. The interface only shows what is really
supported, and every declared capability is proven by an automated test.

| Format | List | Extract | Test | Create | Backend |
|---|:-:|:-:|:-:|:-:|---|
| ZIP (Deflate, Store, bzip2) | ✓ | ✓ | ✓ | ✓ | minizip-ng (zlib licence) |
| TAR | ✓ | ✓ | ✓ | ✓ | written for ZipWonder from the POSIX standard |
| TAR.GZ | ✓ | ✓ | ✓ | ✓ | ZipWonder TAR + zlib |
| TAR.BZ2 | ✓ | ✓ | ✓ | ✓ | ZipWonder TAR + bzip2 |
| 7z, xz, RAR, lone .gz / .bz2 | recognised, refused with a clear message | | | | — |

Encrypted archives are not supported yet; files larger than 4 GiB are not tested yet.

## Safe extraction
ZipWonder writes every extracted file itself, in two phases: first a complete **plan** with no disk
access, then a **safe write**.

- **Nothing is written outside the chosen folder**, ever. Entries using `..`, absolute paths, drive letters
  or network paths are flagged before anything is written. The user chooses: extract only the safe files,
  extract everything but keep risky files inside the folder, or cancel (default).
- **Links, device files and hidden NTFS streams** (`name:stream`) are never created; they are listed and reported.
- **Reserved Windows names** (`CON`, `NUL`, `COM1`…) and invalid characters are renamed and reported.
- **Atomic writes**: each file is written under a temporary name and renamed when complete; cancelling or
  an error leaves no partial file.
- **Mark of the Web**: if the archive came from the Internet, every extracted file inherits that mark.
- Modification times stored in the archive are preserved.

Each of these claims is covered by automated tests (`tests/security/`, `tests/services/`), so far on
Windows only. ZipWonder is not described as "secure": its protections are only as strong as their tests,
and archives built to attack it have not yet been replayed in an isolated virtual machine.

## Screenshots
All images come from the compiled application, in French, English and Arabic, light and dark
(66 captures in [`design/screenshots/m7/`](design/screenshots/m7/)).

| Extract | Unsafe archive warning |
|---|---|
| ![Extract dialog](design/screenshots/m7/en-light-03-extraire.png) | ![Unsafe archive warning](design/screenshots/m7/en-light-04-avertissement.png) |
| **Progress** | **Conflict** |
| ![Progress](design/screenshots/m7/en-dark-07-progression.png) | ![Conflict](design/screenshots/m7/en-dark-08-conflit.png) |
| **Create an archive** | **Arabic, right to left** |
| ![Create](design/screenshots/m7/en-light-06-compresser.png) | ![Arabic home](design/screenshots/m7/ar-light-01-accueil.png) |

## Architecture
<p align="center">
  <img src="docs/architecture/zipwonder-architecture.svg" alt="ZipWonder architecture: the Qt Quick UI starts a job on a worker thread; services detect the format, plan every entry, then SafeWriter writes only safe entries into the destination folder" width="100%">
</p>
<p align="center"><sub>From a click to a safely extracted file. Each box is traced to the source code (commit 70b40ff).</sub></p>

```
src/app          entry point (ZipWonder.exe)
src/ui           Qt Quick module ZipWonder.Ui: screens, dialogs, "Signal" design system
src/services     jobs: inspect, extract, test, create; progress, pause, cancel
src/security     extraction plan (pure path checks) and safe writer (Windows / POSIX)
src/formats      static format registry, ZIP reader/writer, TAR reader/writer
src/compression  gzip and bzip2 streams
src/core         status codes, cancellation, progress, logging (zw.* categories)
```
- Stack: **C++20**, **Qt 6.10 (Qt Quick)**, CMake + presets, vcpkg (zlib, bzip2, minizip-ng).
- Colours come only from the design tokens in [`design/tokens/signal.colors.json`](design/tokens/signal.colors.json).
- Decisions are recorded as ADRs in [`docs/decisions/`](docs/decisions/); the full architecture is in
  [`docs/architecture/ARCHITECTURE_M4.md`](docs/architecture/ARCHITECTURE_M4.md).

## Build and test
Requirements (Windows): Visual Studio 2022 Build Tools (C++), Windows SDK, Qt 6.10.3 for MSVC 2022 64-bit,
CMake ≥ 3.24, vcpkg. Details in [docs/development/BUILD.md](docs/development/BUILD.md).

```powershell
.\scripts\build.ps1 -Preset msvc-debug     # configure, build, run all tests
.\scripts\build.ps1 -Preset msvc-release   # optimised build
.\scripts\build.ps1 -Preset msvc-asan      # with AddressSanitizer
```

The test suite has 15 suites (formats, security planner, safe extraction, jobs, robustness against damaged
archives, UI controllers, QML smoke test, palette contrast, command-line launch, context-menu logic, and the
real context-menu DLL). All pass in Debug, Release and ASan on Windows.
Linux presets exist but have not been compiled yet.

## Project layout
```
design/     direction, tokens, components, brand assets, mock-ups, real screenshots
docs/       architecture, decisions (ADR), development guides, licences
src/        application source (see Architecture)
shell/      Windows context-menu DLL (no Qt)
packaging/  Windows sparse package manifest, signing, install and uninstall scripts
tests/      automated tests
scripts/    build script
SPEC.md     approved behavioural specification
```

## Roadmap
- **Windows 11 integration (M8)**: built and tested on the development PC (context-menu DLL, sparse
  package, per-user install scripts, integrated title bar). Still to do: tests in the Windows VM
  (`docs/testing/VM_M8.md`).

Not implemented yet:
- **Linux (M9)**: AppImage / Flatpak, Nautilus, Dolphin and Nemo integration.
- File preview, update checking, encrypted archives.
- More formats (7z, RAR reading) only after licence and origin checks.

## Clean-room policy
ZipWonder is written without access to the source code, decompilation or binaries of any other archiver.
The implementation relies only on the approved [`SPEC.md`](SPEC.md), public format specifications and
official platform documentation.

## Licence
Proprietary for now. © 2026 Mohamed Salmane SHAME. All rights reserved.
Third-party components (Qt under LGPLv3, minizip-ng, zlib, bzip2, IBM Plex fonts under SIL OFL 1.1) are
listed in [docs/licenses/THIRD_PARTY_NOTICES.md](docs/licenses/THIRD_PARTY_NOTICES.md).
