<p align="center">
  <img src="design/BRAND_ASSETS/zipwonder-mark.svg" alt="ZipWonder logo" width="112">
</p>

<h1 align="center">ZipWonder</h1>

<p align="center">
  <strong>A design-first, cross-platform archive manager built with C++20 and Qt 6.</strong><br>
  Beautiful UX · safe extraction · extensible archive formats
</p>

<p align="center">
  <img alt="Status" src="https://img.shields.io/badge/status-pre--release%200.1.0-orange">
  <img alt="Milestone" src="https://img.shields.io/badge/milestone-M10%20(delivery)-blue">
  <img alt="Platform" src="https://img.shields.io/badge/platform-Windows%2011-0078D4">
  <img alt="C++20" src="https://img.shields.io/badge/C%2B%2B-20-informational">
  <img alt="Qt 6.10" src="https://img.shields.io/badge/Qt-6.10-41CD52">
  <img alt="Licence" src="https://img.shields.io/badge/licence-proprietary-lightgrey">
</p>

<p align="center">
  <img src="design/screenshots/m10/en-light-01-accueil.png" alt="ZipWonder home screen, light theme" width="49%">
  <img src="design/screenshots/m10/en-dark-02-archive.png" alt="ZipWonder archive browser, dark theme" width="49%">
</p>
<p align="center"><sub>Real screenshots from the compiled application (not mock-ups).</sub></p>

---

> **Status: pre-release 0.1.0, Windows only.** ZipWonder can open, browse, extract, test and create ZIP,
> TAR, TAR.GZ and TAR.BZ2 archives, from its own window or from the Explorer right-click menu, on
> **Windows 11** (Windows 10 is not tested yet). The installer is not code-signed yet (see [Install](#install)). Linux is
> **planned**, not implemented. Everything listed under [Roadmap](#roadmap) is **not implemented**.

## Contents
- [Why ZipWonder](#why-zipwonder)
- [Features](#features)
- [Install](#install)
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
| Explorer menu | Right-click: *Compress with ZipWonder*, *Extract here*, *Extract to "name"*, *Open with ZipWonder*; entries depend on the selection (files, folders, several archives) |
| Windows | *Open with* for .zip, .tar, .tgz, .gz, .bz2 without changing your default app; Start menu shortcut; title bar integrated into the header |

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

## Install
ZipWonder installs **for the current user only**, without administrator rights, in
`%LOCALAPPDATA%\Programs\ZipWonder`.

- **Installer** (`ZipWonder-0.1.0-setup.exe`, built with Inno Setup): adds an entry to *Installed apps*,
  so it can be removed from Windows Settings. It is **not code-signed yet**, so Windows SmartScreen shows a
  warning on first launch, and the right-click entries go to the classic menu (*Show more options*).
- **Scripts** (developers and test machines): `Install-ZipWonder.ps1` / `Uninstall-ZipWonder.ps1` in the
  prepared folder. With a trusted certificate, the entries go to the new Windows 11 menu (sparse package).

Building both is described in [docs/development/BUILD.md](docs/development/BUILD.md).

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

Each of these claims is covered by automated tests (`tests/security/`, `tests/services/`), on Windows
only. Booby-trapped archives (a path leaving the folder, a hidden NTFS stream) were also opened from the
real Explorer menu inside **Windows Sandbox**, an isolated throw-away Windows: nothing was written outside
the folder or before consent ([`tools/sandbox/`](tools/sandbox/)). ZipWonder is still not described as
"secure": its protections are only as strong as their tests.

## Screenshots
All images come from the compiled application, in French, English and Arabic, light and dark
(66 captures in [`design/screenshots/m10/`](design/screenshots/m10/)).

| Extract | Unsafe archive warning |
|---|---|
| ![Extract dialog](design/screenshots/m10/en-light-03-extraire.png) | ![Unsafe archive warning](design/screenshots/m10/en-light-04-avertissement.png) |
| **Progress** | **Conflict** |
| ![Progress](design/screenshots/m10/en-dark-07-progression.png) | ![Conflict](design/screenshots/m10/en-dark-08-conflit.png) |
| **Create an archive** | **Arabic, right to left** |
| ![Create](design/screenshots/m10/en-light-06-compresser.png) | ![Arabic home](design/screenshots/m10/ar-light-01-accueil.png) |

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
On Linux (Ubuntu 24.04, GCC), the CI builds the project and runs the 13 non-Windows suites, which pass;
the application window has not been launched on Linux yet.

Integration tests in Windows Sandbox (install, right-click menu, booby-trapped archives, uninstall; nothing
is installed on your PC):

```powershell
.\packaging\windows\Build-ZipWonderPackage.ps1 -Preset msvc-release -NoSign
.\tools\sandbox\Start-SandboxTests.ps1
```

## Project layout
```
design/     direction, tokens, components, brand assets, mock-ups, real screenshots
docs/       architecture, decisions (ADR), development guides, licences
src/        application source (see Architecture)
shell/      Windows context-menu DLL (no Qt)
packaging/  Windows sparse package manifest, installer (Inno Setup), install and uninstall scripts
tests/      automated tests
tools/      icon generator, Windows Sandbox integration tests
scripts/    build script
SPEC.md     approved behavioural specification
```

## Roadmap
- **Windows 11 integration (M8)**: done, tested in Windows Sandbox (44 of 44 checks).
- **Delivery (M10)**: in progress: installer, documentation, screenshots.

Not implemented yet:
- **Code signing** (removes the SmartScreen warning, enables the new Windows 11 menu for everyone).
- **Linux (M9, postponed)**: AppImage / Flatpak, Nautilus, Dolphin and Nemo integration.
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
