# Approved structure simplification

Completed 17 November 2026 using MSYS2 UCRT64 GCC and GTK 3.24.52.

- Consolidated 33 nested implementation files into 13 flat files under src/, preserving main.c.
- Consolidated 35 headers into five shared headers under include/.
- Moved assets/css/style.css to assets/style.css and dist/windows/hospital.exe to dist/hospital.exe.
- Removed inspected empty .dist/, superseded source/header containers, generated build outputs and redundant empty-directory markers.
- Preserved existing constants and corrected the malformed opening header guard.
- Updated build discovery, header dependencies, launcher, debugger paths, test includes and documentation.
- Existing MSYS2 GTK dependencies remain installed. No runtime DLLs were present in either distribution directory; this remains a locally installed-runtime package, not a standalone clean-machine distribution.

## Verification

The first distribution link was blocked by the running application. After it was closed, the final distribution linked successfully. No compiler warnings were reported.

- Core: 84 checks passed.
- GTK: 10 workflow groups passed with fatal GTK warnings, using isolated synthetic data.
- Final dist/hospital.exe: production startup with existing records rendered all nine pages and exited successfully.
- All 16 existing data/export files matched their original SHA-256 hashes after verification.
- Storage generation formats and record structures were preserved. Runtime folders are created on save/export as needed.

Evidence is retained in tests/restructure-*-results.txt and tests/restructure-data-hashes.json. Existing raw historical results and test documentation remain preserved. Interactive workflows were checked through the existing automated GTK harness; a clean-machine installation and extended manual usability review were not performed.

`make source` generates a source archive in dist/ excluding intermediate files and executable binaries. `build/` is disposable and removed after verification. The executable remains available in dist/.
