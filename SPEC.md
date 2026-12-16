# ZipWonder specification (written in my own words)

> Status: **v1.0 APPROVED by the project owner on 2026-12-14 (end of M3).**
> Once approved, only this file is copied, unchanged, into the `zipwonder/` implementation repository. Nothing else from `zipwonder-analysis/` is transferred.
> This document describes **observable behaviour** and **ZipWonder's own decisions**. It contains no source code, pseudocode, disassembly or excerpt from the reference archiver, and none was consulted to write it.

## Scope and method

- **Where observations come from:** observable behaviour of the official binary of a widely used reference archiver (version 26.06, x64), installed with its default options. Plus public documentation (Windows shell, format specifications).
- **Method:** black box only. Each test was run in a disposable Windows Sandbox (Windows 11, build 22621, en-US interface) with networking disabled.
  - Interaction happened through Explorer's context menu and the program's own dialogs, plus its command-line extractor for Q3.
  - Results were measured with file listings and SHA-256 hashes before and after each action.
- **No reverse engineering** (decompiler, disassembler) was needed or used.
- **Test archives** were built inside the sandbox by the project owner's scripts. None were downloaded.
- **Limits of the observation:**
  - one version and one OS build;
  - English interface only;
  - ZIP and TAR only;
  - only the "extract into the current folder" action was studied for conflicts.
  - Behaviour of other formats, other dialogs and the options panel is not covered (see Unknowns).
- **Reading rule for the implementer:** the observations explain the *problem space*. They are **not** a template. ZipWonder's names, labels, layout, defaults and visual language must be original. Where ZipWonder deliberately differs, the decision table below says so.

## Observed behaviours

| # | Question | Behaviour (paraphrased) | Evidence | Confidence / limit | Replayed? |
|---|---|---|---|---|---|
| O1 | Is the reference archiver in the Windows 11 *new* context menu? | No. For a file, a folder, a multi-selection, a mixed selection and archives, it shows up only in the legacy menu reached through "Show more options". | Q1: 11 screenshots | High, for this build. Reason (no packaged identity) inferred from the registry, not proven. | Yes, after an Explorer restart |
| O2 | How are its shell actions organised? | One cascading submenu with no icon. For non-archives: about 7 actions (add with a dialog, quick-add to two fixed formats, "add and e-mail" variants, a checksum submenu). For archives: 13 actions, adding open, extract with a dialog, extract into the current folder, extract into a sub-folder named after the archive, and test. | Q1 | High | Yes |
| O3 | Which name is proposed for a quick-created archive? | Single file: its base name. Folder: the folder name. Multi or mixed selection: the parent folder's name. If the selection is itself an archive, a numeric suffix is always added to the suggested name, even when no file of that name exists. | Q1, Q2, Q3 | Suffix seen in 3 different folder states | Yes |
| O4 | Extraction into an empty folder | No dialog. The extracted file gets the **modification time stored in the archive**, not the extraction time. The content is byte-identical (SHA-256). | Q2 log | High (1 file, ZIP) | No (single run) |
| O5 | Extraction over an existing file of the same name | A modal confirmation shows **both** versions (path, size, modification time) and offers 6 choices: replace, replace all, keep both (auto-rename), skip, skip all, cancel. There is no checkbox; "for all" choices are separate buttons. | Q2: screenshot + log | High | Yes (3 times) |
| O6 | Default choice in that dialog | **Replace.** Pressing Enter destroyed the locally modified file with no further confirmation. | Q2: log hashes | High | Once |
| O7 | Auto-rename pattern | The incoming file is written as `name_1.ext`; the existing file is untouched. | Q2 | Medium (1 sample) | Once |
| O8 | Entry names with `..` segments (`../x`, `a/../../x`, and the backslash forms in ZIP) | No file is written outside the target. The `..` segments are dropped and the file lands inside the target. **No warning is shown.** | Q3: 32 extractions, witness files hashed before and after | High for ZIP and TAR | Yes (CLI and GUI) |
| O9 | Absolute entry names (drive letter, UNC `\\host\share\…`, leading `/`) | Nothing written outside the target. The drive letter becomes an ordinary folder name; leading root and UNC markers are stripped and the rest is recreated **inside** the target. No warning. | Q3 | High | Yes |
| O10 | Backslash in TAR entry names | Not treated as a separator: it stays part of a single file name, replaced by a substitute character (shown as a bullet). In ZIP, the backslash **is** treated as a separator. | Q3 | High; exact substitute code point not measured | Yes |
| O11 | Listing before extraction | The archive listing shows the raw dangerous path (e.g. a parent-folder prefix or an absolute path). Neutralisation happens only at write time. | Q3 log | High | Yes |

## ZipWonder design decisions

D2 and D5 were explicitly decided by the project owner; the other items come straight from the brief.

| # | Decision | Reason | Authorised source |
|---|---|---|---|
| D1 | **Safety check before any write.** Before writing anything, ZipWonder resolves every entry's final destination: separators of all platforms, `.`/`..`, drive or UNC or root prefixes, links. Any entry whose destination is not strictly inside the chosen folder is classed as **unsafe**. | The brief requires refusing writes outside the target. Checking first avoids half-extracted results. | Brief §5 |
| D2 | **APPROVED BY OWNER (2026-12-14): the user decides, after a short and simple explanation.** If an archive has unsafe entries, nothing is extracted at first. A warning: (a) lists the unsafe entries; (b) explains the risk in **one or two plain sentences, with no jargon** (meaning: "these files try to write outside the folder you chose, for example to replace your own files or system files; that is a typical sign of a booby-trapped archive"); (c) offers the choices: *Extract only the safe files*, *Extract everything but keep the risky files inside the chosen folder* (they are renamed and the result lists the renames), or *Cancel*. **Cancel is the default** (focused) choice. **In every mode, nothing is ever written outside the chosen folder**: no choice can disable that. | O8–O9 show silent rewriting, which protects the disk but hides an attack. The owner wants users to be informed and to choose, simply. The brief's absolute rule (never write outside the target) stays enforced. | Brief §5; O8, O9; owner's decision |
| D3 | **Backslash policy per format.** ZIP: `\` and `/` are both separators. TAR: `\` is an ordinary character in the name; on Windows, where it can't be used in a file name, the entry is extracted under a safe replacement name and **reported** as renamed. | Matches the format specs' intent; avoids TAR names that unexpectedly create folders. | Public ZIP (APPNOTE) and POSIX ustar specs; O10 |
| D4 | **The listing shows a warning badge** on unsafe entries before extraction. The raw stored name is shown, plus a plain-language reason. | O11: the reference listing shows raw paths with no warning. ZipWonder should warn early. | Brief §5, §6 (extraction journey) |
| D5 | **APPROVED: the conflict dialog defaults to the non-destructive choice.** The focused or default action is **Keep both** (rename the incoming file). Replacing needs an explicit click. An "apply to all remaining conflicts" option exists as a checkbox, not as extra buttons. | O6: the reference default (replace) destroyed user data on Enter. | Brief §5, §6 |
| D6 | **The conflict dialog shows both versions side by side** (size, date, and when available a hint such as "newer" or "larger"), using original wording and layout. | O5 shows this information is useful for deciding. Presentation must be original. | Brief §6 |
| D7 | **Renaming pattern for "Keep both":** `name (2).ext`, then `(3)`, and so on. | Familiar to Windows and Linux users. Deliberately different from O7. | Product choice |
| D8 | **Timestamps:** extracted files keep the modification time stored in the archive when there is one. | O4 shows users of archivers expect this; it is also standard ZIP/TAR behaviour. | Format specs; O4 |
| D9 | **Windows 11 integration is a v1 requirement.** ZipWonder appears in the **new** context menu, with a fallback for the legacy menu. Minimum v1 actions: *Compress with ZipWonder* and *Extract here*; for archives, also *Extract to "‹name›"* and *Open with ZipWonder*. | Brief priority #1. O1 shows the gap. The mechanism (Microsoft's current documented route for new-menu entries) is chosen in M4 after reading Microsoft's docs. | Brief §2, §8 |
| D10 | **Short, original context menu.** At most 3–4 entries per selection type, with an icon. No e-mail variants and no checksum submenu in v1. | O2: the reference menu is long. The brief asks for a simpler, modern experience. | Brief §1, §2 |
| D11 | **Quick-archive naming:** same base-name logic as O3 (file → base name; folder → folder name; several items → parent folder name). On a collision ZipWonder adds ` (2)`; it **does not** add a suffix when there is none. | Sensible defaults; O3's always-on suffix is surprising. | Product choice |
| D12 | **Links and special files (v1):** symbolic links, hard links, device or FIFO entries and NTFS alternate streams are **not created** during extraction. They are listed and reported as skipped. A later milestone may allow safe in-target links. | Linked CVEs on link handling; not observed in Q3 (see Unknowns). Safest default. | Brief §2 (security refs), §5 |
| D13 | **Mark-of-the-Web (Windows):** when the source archive carries an internet zone mark, every extracted file inherits it, including files from nested archives. | Brief §2, §5 (CVE-2025-0411). Not observed on the reference. | Microsoft docs on zone identifiers |
| D14 | **Atomic results.** Files are written to a temporary name and renamed when complete. On cancel or error, partial files are removed and the outcome is reported honestly. | Brief §5, acceptance test 6 | Brief |
| D15 | **Reserved and invalid Windows names** (`CON`, `NUL`, `COM1`…, trailing dot or space, forbidden characters) are extracted under a safe replacement name and reported. Over-long paths are handled or reported, never truncated silently. | Brief §5 (unusual names). Not tested on the reference. | Microsoft file-naming docs |

## Formats and capabilities (v1 target, to confirm in M4/M5)

| Format | List | Extract | Create | Encrypt | Backend / licence verified |
|---|---|---|---|---|---|
| ZIP | Yes | Yes | Yes | To decide (AES only if the chosen library supports it and it is tested) | **No**: to verify in M4/M5 |
| TAR (plain) | Yes | Yes | Yes | No (the format has no encryption) | **No** |
| TAR.GZ / TAR.BZ2 / TAR.XZ | Planned after v1 core | Planned | Planned | No | **No** |
| 7z | Later milestone | Later | Later | Later | **No** |
| RAR (4/5) | Dedicated milestone after ZIP/TAR | Dedicated milestone | **Disabled** (licence) | — | **No**: UnRAR licence terms must be checked |

The UI must only show capabilities that the installed backend actually provides (brief, acceptance test 10).

## Unknowns

- **Links:** reference behaviour for symbolic/hard links in ZIP and TAR, including the "write through a link" chain, was **not tested**. D12 does not depend on it.
- **Special names:** NTFS alternate streams, device names, trailing dots/spaces, paths over 260 characters, Unicode normalisation and look-alike separators were not tested.
- **Other formats:** behaviour with 7z, RAR, CAB and nested archives was not observed.
- **Other dialogs:** the "extract with dialog" window and its path/overwrite options, and the "extract to sub-folder" action, were not studied.
- **Mark-of-the-Web propagation** by the reference was not tested (the sandbox files had no zone mark).
- **Exact code point** of the TAR backslash substitute (O10): not measured; not needed by D3.
- **Why** the reference adds a suffix to quick-archive names for archives (O3): not established; not needed.
- **Windows 11 new-menu mechanism:** Microsoft's current requirements (package identity, signing, sparse package) must be confirmed from official documentation in M4.
- **Licences** of every backend library: not verified yet (M4/M5).
- **French and Arabic labels** of the reference were not observed (irrelevant: ZipWonder's wording is original).


