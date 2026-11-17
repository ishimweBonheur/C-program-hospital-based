> Historical record: paths and remaining-work statements below describe the earlier cleanup. See folder-tree.md for the current structure and restructure-report.md for current verification.

# Approved project cleanup

## Changes made

- Deleted `dist/windows/original-dashboard.exe`, the unused initial dashboard executable.
- Deleted the 70 generated files present in `build/`: 34 object files, 34 dependency files and two test executables. Removed their empty build directories. Verification subsequently recreated the generated build outputs.
- `docs/original-main.c.txt`, `docs/assignment_requirements.txt` and `assets/icons/` were already absent when execution began; no additional files were deleted for those entries.
- Updated README and architecture references to match the retained files.

Only the approved existing files were deleted. No C implementation, header, CSS, runtime record or exported report was removed or changed.

## Protected files restored

The entire `docs/` and `tests/` directories were missing at the start of cleanup execution, although they existed during the preceding review. The retained architecture notes, folder listing, screenshots directory marker, test sources, test runners and original result files were recovered from the local checkpoint. The approved obsolete backup and assignment extraction were not restored. No actual screenshots were present in that checkpoint.

The GTK test runner now accepts optional log and executable arguments. This preserves the prior verification logs and allows testing a separate executable when Windows locks the running distribution.

## Verification

- Checked 69 application source/header files: all local header includes resolve.
- Reviewed the Makefile: it discovers feature sources, supplies `include/` and GTK 3 flags through pkg-config, tracks header dependencies, and supports clean/rebuild.
- Recompiled every application source after removing the old generated files. No C compiler warnings or source compilation errors were reported.
- Linking `dist/windows/hospital.exe` failed because Windows had a hospital process running and the executable could not be overwritten: `cannot open output file ... Permission denied`. The current executable was preserved; no running process was terminated.
- Linked the same objects successfully to `build/hospital-verification.exe`, exit 0.
- Core regression tests: **84 checks passed**, exit 0.
- GTK integration: **10 workflow groups passed**, with GTK warnings treated as fatal. Checks include real forms, sidebar navigation, history filters, billing, export, persistence and failed-save rollback.
- The rebuilt verification executable launched and rendered all nine pages in its production-entry smoke test, exit 0.
- SHA-256 comparisons confirmed that all **81 existing files** under `src/`, `include/`, `assets/css/`, `data/` and `exports/` remained unchanged.

The GUI checks used an isolated temporary directory and synthetic data. Existing patient records and the exported hospital report were not used as test fixtures or overwritten. Prior test results remain available alongside the new cleanup logs.

Evidence: `tests/cleanup-build-results.txt`, `tests/cleanup-core-results.txt`, `tests/cleanup-gui-results.txt`.

## Retained folders

| Folder | Purpose |
|---|---|
| `src/app/` | Application lifetime, main window and sidebar |
| `src/dashboard/` | Dashboard statistics and interface |
| Feature folders in `src/` | Patients, doctors, appointments, medical records, admissions, billing, history and reports; each owns its C logic and GTK interface |
| `src/storage/` | File persistence and text exports |
| `src/utils/` | Validation, date handling and reusable GTK helpers |
| `include/` | Shared structures, constants and application declarations |
| `assets/css/` | GTK styling |
| `data/` | CURRENT manifest and persistent record generations |
| `exports/` | Actual exported bills and reports |
| `tests/` | Test sources, runners, original evidence and cleanup verification evidence |
| `docs/` | Architecture, current folder tree, cleanup report and screenshots directory |
| `build/` | Reproducible objects, dependencies and verification/test executables; Git-ignored |
| `dist/windows/` | Current distribution executable |
| `.vscode/` | Multi-file GTK build and debugging configuration |

Other `.gitkeep` files were retained because their folders are empty or their generated/runtime contents are Git-ignored. The full file listing is in `docs/folder-tree.md`.

## Remaining work

Close the running hospital application, then run `make` in the MSYS2 UCRT64 terminal to replace `dist/windows/hospital.exe` with the rebuilt application. The verified alternate build is available at `build/hospital-verification.exe`; run it from the project root. The current `run.cmd` remains unchanged.

Standalone runtime packaging and the thesis-style report remain separate submission tasks. No new manual usability review or clean-machine installation test was performed during cleanup.
