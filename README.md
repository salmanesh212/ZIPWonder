# ZipWonder

A design-first, cross-platform archive manager built with C++ and Qt6, focused on beautiful UX, secure
extraction and extensible archive format support.

> **Status: early development (milestone M7, main interface).** ZipWonder can open, browse, extract, test
> and create ZIP, TAR, TAR.GZ and TAR.BZ2 archives from its own interface, on Windows 11. It is not
> packaged yet. Nothing below the "Planned" line is implemented.

## What works today (Windows 11)
- ZIP (via minizip-ng) and TAR, TAR.GZ, TAR.BZ2 (TAR code written for ZipWonder from the POSIX standard):
  list, extract, test integrity, create. Formats are detected from their content, not their extension.
- Extraction checks every path before writing anything. Entries that try to leave the destination folder
  (`..`, absolute paths, drive letters, network paths) are refused by default; links and device entries
  are never created; reserved Windows names are renamed and reported. Each claim is covered by an automated
  test (see `tests/security/` and `tests/services/`), on Windows only for now.
- Files are written under a temporary name and renamed when complete; cancelling leaves no partial file.
- The project builds with MSVC 2022 and Qt 6.10.3; all tests pass in Debug, Release and AddressSanitizer.
- A Qt Quick interface: home screen (Compress / Extract), archive browser with a "to check" group for
  risky entries, extraction, warning, conflict, progress (pause, resume, cancel) and creation dialogs,
  a `Ctrl K` command palette, drag and drop, recent archives.
- Light, dark and system themes; text size 100 / 115 / 130 %; reduced motion.
- French, English and Arabic (right-to-left). The Arabic text still needs a native review.

## Planned (not implemented)
- File preview and update checking.
- Encrypted archives. 7z, xz and RAR are recognised but not supported.
- Windows 11 context menu, then Linux file managers.
- Windows installer (MSIX) and a custom title bar.

## Build
See [docs/development/BUILD.md](docs/development/BUILD.md).

## Licence
Proprietary for now. All rights reserved. Third-party components are listed in
[docs/licenses/THIRD_PARTY_NOTICES.md](docs/licenses/THIRD_PARTY_NOTICES.md).
