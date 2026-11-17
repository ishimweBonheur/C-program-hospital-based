# Current folder structure and file purposes

Generated 17 November 2026. Git internals and temporary build outputs are omitted. data/ retains its recovery generations. exports/bills/ is created when a bill is exported.

```text
C-program-hospital-based/
├── .vscode/
│   ├── c_cpp_properties.json
│   ├── launch.json
│   └── settings.json
├── assets/
│   └── style.css
├── data/
│   ├── generation-05997a4d-6f51-444c-978b-4dfe877fed64/
│   │   ├── admissions.dat
│   │   ├── appointments.dat
│   │   ├── bills.dat
│   │   ├── doctors.dat
│   │   ├── history.dat
│   │   ├── medical.dat
│   │   └── patients.dat
│   ├── generation-8e5b1704-0927-4e1c-a5e9-2ba44cb0a342/
│   │   ├── admissions.dat
│   │   ├── appointments.dat
│   │   ├── bills.dat
│   │   ├── doctors.dat
│   │   ├── history.dat
│   │   ├── medical.dat
│   │   └── patients.dat
│   └── CURRENT
├── dist/
│   └── hospital.exe
├── docs/
│   ├── architecture.md
│   ├── cleanup-report.md
│   ├── folder-tree.md
│   └── restructure-report.md
├── exports/
│   └── reports/
│       └── hospital_report.txt
├── include/
│   ├── app.h
│   ├── constants.h
│   ├── hospital.h
│   ├── models.h
│   └── utils.h
├── src/
│   ├── admissions.c
│   ├── app.c
│   ├── appointments.c
│   ├── billing.c
│   ├── dashboard.c
│   ├── doctors.c
│   ├── history.c
│   ├── medical.c
│   ├── patients.c
│   ├── reports.c
│   ├── storage.c
│   ├── ui.c
│   └── utils.c
├── tests/
│   ├── build-results.txt
│   ├── cleanup-build-results.txt
│   ├── cleanup-core-results.txt
│   ├── cleanup-gui-results.txt
│   ├── core-results.txt
│   ├── gui-results.txt
│   ├── record_results.py
│   ├── restructure-build-results.txt
│   ├── restructure-core-results.txt
│   ├── restructure-data-hashes.json
│   ├── restructure-existing-data-results.txt
│   ├── restructure-final-build-results.txt
│   ├── restructure-gui-results.txt
│   ├── restructure-verification-build-results.txt
│   ├── run_gui.py
│   ├── test_cases.md
│   ├── test_core.c
│   ├── test_gui.c
│   └── test_results.md
├── .gitignore
├── main.c
├── Makefile
├── README.md
└── run.cmd
```

## File purposes

| File | Purpose |
|---|---|
| `.gitignore` | Excludes generated binaries, build files and runtime data from Git. |
| `.vscode/c_cpp_properties.json` | Editor C compiler and IntelliSense settings. |
| `.vscode/launch.json` | Debugger launch settings. |
| `.vscode/settings.json` | Existing editor and runner preferences. |
| `assets/style.css` | Single GTK stylesheet. |
| `data/CURRENT` | Manifest selecting the active complete data generation. |
| `data/generation-05997a4d-6f51-444c-978b-4dfe877fed64/admissions.dat` | Preserved admissions record snapshot; part of an atomic storage generation. |
| `data/generation-05997a4d-6f51-444c-978b-4dfe877fed64/appointments.dat` | Preserved appointments record snapshot; part of an atomic storage generation. |
| `data/generation-05997a4d-6f51-444c-978b-4dfe877fed64/bills.dat` | Preserved bills record snapshot; part of an atomic storage generation. |
| `data/generation-05997a4d-6f51-444c-978b-4dfe877fed64/doctors.dat` | Preserved doctors record snapshot; part of an atomic storage generation. |
| `data/generation-05997a4d-6f51-444c-978b-4dfe877fed64/history.dat` | Preserved history record snapshot; part of an atomic storage generation. |
| `data/generation-05997a4d-6f51-444c-978b-4dfe877fed64/medical.dat` | Preserved medical record snapshot; part of an atomic storage generation. |
| `data/generation-05997a4d-6f51-444c-978b-4dfe877fed64/patients.dat` | Preserved patients record snapshot; part of an atomic storage generation. |
| `data/generation-8e5b1704-0927-4e1c-a5e9-2ba44cb0a342/admissions.dat` | Preserved admissions record snapshot; part of an atomic storage generation. |
| `data/generation-8e5b1704-0927-4e1c-a5e9-2ba44cb0a342/appointments.dat` | Preserved appointments record snapshot; part of an atomic storage generation. |
| `data/generation-8e5b1704-0927-4e1c-a5e9-2ba44cb0a342/bills.dat` | Preserved bills record snapshot; part of an atomic storage generation. |
| `data/generation-8e5b1704-0927-4e1c-a5e9-2ba44cb0a342/doctors.dat` | Preserved doctors record snapshot; part of an atomic storage generation. |
| `data/generation-8e5b1704-0927-4e1c-a5e9-2ba44cb0a342/history.dat` | Preserved history record snapshot; part of an atomic storage generation. |
| `data/generation-8e5b1704-0927-4e1c-a5e9-2ba44cb0a342/medical.dat` | Preserved medical record snapshot; part of an atomic storage generation. |
| `data/generation-8e5b1704-0927-4e1c-a5e9-2ba44cb0a342/patients.dat` | Preserved patients record snapshot; part of an atomic storage generation. |
| `dist/hospital.exe` | Rebuilt Windows executable; uses installed MSYS2 UCRT64 GTK runtime. |
| `docs/architecture.md` | Current architecture and preserved historical design explanation. |
| `docs/cleanup-report.md` | Preserved historical cleanup evidence. |
| `docs/folder-tree.md` | Current source/runtime structure and purpose of each remaining file. |
| `docs/restructure-report.md` | Approved consolidation changes and current verification results. |
| `exports/reports/hospital_report.txt` | Preserved user-generated export. |
| `include/app.h` | Application context, page/form interfaces and shared GTK helpers. |
| `include/constants.h` | Record limits and shared constant declarations. |
| `include/hospital.h` | Shared business, persistence and export declarations. |
| `include/models.h` | Patient, doctor, appointment, medical, admission, billing, history and Store layouts. |
| `include/utils.h` | Validation, record lookup and date declarations. |
| `main.c` | Entry point; calls app_run. |
| `Makefile` | Build, regression checks, run and source archive targets. |
| `README.md` | Build, usage, calculations, storage and recovery guide. |
| `run.cmd` | Windows launcher; selects project root and installed UCRT64 runtime. |
| `src/admissions.c` | Ward constants, bed allocation, admission, discharge and interface. |
| `src/app.c` | Application lifecycle, window, sidebar, navigation and startup smoke check. |
| `src/appointments.c` | Scheduling, cancellation, completion, forms and table. |
| `src/billing.c` | Invoice generation, insurance, discounts, payment, itemization and export interface. |
| `src/dashboard.c` | Dashboard totals and presentation. |
| `src/doctors.c` | Doctor registration, removal, availability, forms and table. |
| `src/history.c` | Audit creation, history display and filters. |
| `src/medical.c` | Visits, prescriptions, follow-up, forms and filtered medical history. |
| `src/patients.c` | Patient registration, removal, forms and table. |
| `src/reports.c` | Hospital report generation, display and export interface. |
| `src/storage.c` | Generation-based atomic persistence, integrity and relationship checks, text export. |
| `src/ui.c` | Reusable dialogs, forms, tables and save/rollback coordination. |
| `src/utils.c` | Input validation, record lookups and calendar calculations. |
| `tests/build-results.txt` | Recorded test/build evidence; historical logs retained alongside current restructure results. |
| `tests/cleanup-build-results.txt` | Recorded test/build evidence; historical logs retained alongside current restructure results. |
| `tests/cleanup-core-results.txt` | Recorded test/build evidence; historical logs retained alongside current restructure results. |
| `tests/cleanup-gui-results.txt` | Recorded test/build evidence; historical logs retained alongside current restructure results. |
| `tests/core-results.txt` | Recorded test/build evidence; historical logs retained alongside current restructure results. |
| `tests/gui-results.txt` | Recorded test/build evidence; historical logs retained alongside current restructure results. |
| `tests/record_results.py` | Historical result summarizer; preserves original verification workflow. |
| `tests/restructure-build-results.txt` | Recorded test/build evidence; historical logs retained alongside current restructure results. |
| `tests/restructure-core-results.txt` | Recorded test/build evidence; historical logs retained alongside current restructure results. |
| `tests/restructure-data-hashes.json` | Pre-consolidation SHA-256 manifest for data and exports. |
| `tests/restructure-existing-data-results.txt` | Recorded test/build evidence; historical logs retained alongside current restructure results. |
| `tests/restructure-final-build-results.txt` | Recorded test/build evidence; historical logs retained alongside current restructure results. |
| `tests/restructure-gui-results.txt` | Recorded test/build evidence; historical logs retained alongside current restructure results. |
| `tests/restructure-verification-build-results.txt` | Recorded test/build evidence; historical logs retained alongside current restructure results. |
| `tests/run_gui.py` | Runs GTK tests and production startup in isolated temporary storage. |
| `tests/test_cases.md` | Regression case descriptions. |
| `tests/test_core.c` | Core business, persistence and integrity regression checks. |
| `tests/test_gui.c` | Real GTK form, workflow, rollback, export and navigation checks. |
| `tests/test_results.md` | Preserved original verification summary. |
