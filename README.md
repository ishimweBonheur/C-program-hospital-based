# Hospital Patient Management System

A C11 / GTK 3 desktop university project. The application is organized into a flat set of feature modules, and all ten functional sections of the supplied assignment have been implemented.

## Build and run

Open **MSYS2 UCRT64**, with GCC, GNU Make, pkg-config and GTK 3 development packages installed:

```sh
cd /p/C-program-hospital-based
make
make test
make run
```

The executable is `dist/hospital.exe`. Run from the project root so the relative `assets/`, `data/` and `exports/` paths resolve correctly. `run.cmd` also sets the installed UCRT64 runtime path and runs from the correct directory. It assumes MSYS2 is installed at `C:\msys64`.

`make clean` removes only compiled outputs. `make rebuild` performs a clean build. The Makefile discovers every `src/*.c` file and tracks header dependencies. Do not build `main.c` alone with the VS Code single-file runner.

Run `make report-test` for the current dashboard/report checks. They use temporary storage, exercise empty and populated charts, Refresh, text export, known totals and production startup, and verify production data/export hashes. Results and screenshots go into ignored `build/`. `make test` runs these checks when the older core test sources are absent. Python is needed only for testing, not the application.

## Dashboard and reports

The dashboard has eight live statistics cards and four Cairo charts. The Reports page uses the same `report_calculate` snapshot, with patient/appointment tables, ward occupancy, finances, insurance coverage, diagnosis and doctor rankings. Refresh recalculates from the current Store. Export report retains `exports/reports/hospital_report.txt`, with headings, aligned financial values, ward totals, insurance categories and monthly revenue.

- Patient donut: current statuses of patients whose removed flag is clear.
- Seven-day appointments: exact appointment dates, including today, excluding cancellations.
- Six-month revenue: paid bill payable amounts, after insurance and discounts, grouped by payment month. The current month is included and may be incomplete.
- Ward bars: current undischarged admissions divided by configured ward capacities. Overall occupancy divides occupied beds by total capacity.

Bills retain their existing binary layout. New payment audit entries include the bill ID. Older patient-only payment entries are used only when exactly one payment event and one paid bill identify a unique match. Ambiguous or missing payment dates are shown as an undated amount and excluded from the monthly trend, while remaining in total revenue. This avoids inventing historical dates or counting payments twice. Insurance coverage is the recorded coverage across all bills; it does not imply insurer reimbursement was received. Patient counts exclude removed patients; clinical and doctor rankings retain historical records. Ties select the first recorded entry.

Verification on 17 November 2026: MSYS2 UCRT64 build succeeded; empty/populated Cairo rendering and GTK checks passed with warnings treated as fatal. The archived regression sources also passed 84 core checks and 10 GTK workflow groups using temporary data. One obsolete text-layout assertion was adapted to check the shared statistics API. All 16 existing data/export files remained unchanged by SHA-256 comparison. Evidence is in `build/report-results.txt`, `build/dashboard-regression-results.txt` and `build/dashboard-final-checks.log`.

The running old executable was preserved as `dist/hospital-previous.exe` because Windows held it open. The new application is `dist/hospital.exe`.

## Using the application

On first launch, create the hospital administrator account with your email and a password of at least 8 characters. Later launches require those credentials before hospital records are loaded. The sign-in screen uses the hospital's teal colors and a centered card layout. **Sign out** in the sidebar hides the system and returns to sign-in; closing that sign-in window exits the application. The local administrator account is configured separately; credentials are never included in the source code.

The administrator account is stored separately in `config/admin.ini`, using a random 16-byte salt and PBKDF2-HMAC-SHA256 with 600,000 iterations. Back up `config/` together with `data/`; these local files are excluded from Git and source archives. This is local desktop authentication, not record encryption or Windows filesystem access control. An unreadable or damaged existing account blocks sign-in rather than offering to replace it. Five incorrect attempts disable submission for that login window. There is no email recovery service. Administrators manage accounts through the Users page.

The **Users** sidebar link is available only to signed-in administrators. It lists every account with name, email, role, phone, status and last login, and supports searching. **Add user** creates an active Admin or Staff account with a password supplied by the administrator. Staff can use hospital features but cannot list or manage users; these permissions are checked in account operations as well as navigation. Select a user and choose **Grant access** or **Revoke access** to control future sign-ins. Administrators cannot revoke their own access. There is no self-registration for staff or automated email invitation. Existing single-administrator accounts remain compatible. Run `make users-gui-test` to verify the users list, search and staff restrictions with temporary accounts.

OpenSSL development/runtime libraries are now required alongside GTK 3. Run `make auth-test` for credential validation checks and `make auth-gui-test` for automated first-time setup and incorrect/correct sign-in checks. These use temporary accounts and leave production records untouched. The GUI test saves `build/login-setup.png`. `--smoke-test` also requires sign-in; it cannot bypass authentication.

1. Register patients with the Add patient form. IDs use letters, digits, underscores or hyphens. Required fields include birth date, contact information and address; allergies may be blank.
2. Add doctors with a positive fee and at least one weekday checkbox.
3. Schedule an appointment using existing patient and doctor IDs. The date must be today or later. Select an appointment row to cancel or complete it. Future appointments cannot be completed.
4. Record a visit for a completed appointment. Enter optional prescriptions one per line as `Medicine | Dosage | Days`. Follow-up must be after the visit date. Filter medical history by an exact patient ID.
5. Admit a patient to a ward and free bed. Discharge records elapsed days and releases the bed.
6. Generate a bill after discharge, or for an outpatient. Completed consultations and discharged stays are charged once. Medicine and laboratory charges are entered manually. A new bill starts Unpaid. Select a bill for itemization, discounts, payment or text export.
7. Remove a patient only after discharge, payment and cancellation of remaining scheduled appointments. The confirmation dialog is mandatory. Historical records are retained.
8. Activity history supports combined exact patient/doctor filters and a date prefix. Reports use the currently loaded records and export to `exports/reports/`.

Admitted patients appear red, allergies orange, and patients with unpaid bills bold. An admitted patient's allergy column stays orange while the other columns are red.

## Assignment calculations and explicit assumptions

All monetary values use RWF, rounded to two decimal places. Ward daily rates are General 20,000, ICU 80,000, Maternity 35,000 and Paediatric 25,000. Public insurance covers 50%, Private 80%, and None 0%. A discount of 5–20% applies to the patient's amount after insurance; another discount replaces the previous one rather than stacking. Paid bills cannot be discounted or paid again.

The PDF does not specify ward capacities. This implementation uses **20 General, 10 ICU, 15 Maternity and 15 Paediatric beds**; change `ward_capacity` in `src/admissions.c` if the lecturer supplies different capacities. A stay uses elapsed calendar days: same-day discharge is zero days. Appointment slots start hourly from 08:00 through 17:00 inclusive. Report appointment totals exclude cancelled appointments. Revenue means paid patient amounts; insurance coverage is reported separately across all bills. Diagnosis and busiest-doctor ties select the first recorded entry.

The fixed record limit is 1,000 per entity and 10,000 history entries. A full history prevents further mutations, preserving the audit trail. IDs of removed people are retained and cannot be reused. Patient/doctor removal hides their active listing while preserving historical relationships. Scheduled appointments must be cancelled before removing either person.

## Storage and recovery

Every successful operation saves immediately. Failed saves restore the in-memory snapshot, and no success is reported. File operations and exports live in `src/storage.c`.

Each save creates `data/generation-<UUID>/` containing `patients.dat`, `doctors.dat`, `appointments.dat`, `medical.dat`, `admissions.dat`, `bills.dat` and `history.dat`. Only after all seven files are written durably does an atomic replacement of `data/CURRENT` activate the new generation. This small extension to the requested data layout prevents inconsistent relationships after an interrupted save. Earlier generations remain available for recovery; they are not automatically deleted. Back up the complete `data/` folder. For a long-running installation, archive old generations while retaining CURRENT and its referenced folder.

Files include a format version, record size, count and SHA-256 integrity checksum. Binary records are specific to this application's compiler layout; do not edit them or mix versions. Missing initial data is allowed. Missing members of an active generation, invalid checksums, incompatible records or invalid relationships cause startup to stop with an error, preserving files rather than silently discarding records. To recover, close the program and restore a complete backup; an experienced user can point CURRENT to an intact previous generation.

On Windows, an operating-system mutex prevents two copies from writing the same project folder. The application avoids D-Bus autolaunch, which otherwise stalled Windows startup in this environment. Closing the application releases the mutex automatically.

## Structure and oral defense

- `main.c` delegates to `app_run`; it contains no feature implementation.
- `src/` contains one C file per main feature, plus application, storage and shared helpers. Forms, tables and business operations are grouped in the corresponding feature file.
- `include/` contains five shared headers: constants, record models, business/storage APIs, application/UI APIs and utilities.
- `assets/style.css` is the single GTK stylesheet.
- `data/` retains CURRENT and all record generations; it is created on the first save in a new installation. `exports/bills/` and `exports/reports/` are created on demand.
- `tests/` preserves regression tests and historical results. `docs/` explains architecture and the current file inventory.
- `build/` is temporary and ignored. `dist/hospital.exe` is the final application executable.
- `make source` creates `dist/hospital-source.tar.gz` without compiled outputs, runtime records, exports or editor settings. Existing data remains locally available and should be backed up separately.

The `Store` owns fixed arrays of structures. Feature functions accept a pointer to that store and return success or failure with an error message. GTK callbacks use an `AppContext *` passed through signal user data; no global application state is necessary. Forms copy validated input into structures. Tables read those structures into GTK list models. Before a mutation, the interface takes a heap-allocated copy of the store for rollback; all allocations have explicit owners and are released.

The thesis-style DOCX report and standalone GTK runtime distribution remain the later submission stage described in the supplied brief. This build uses the locally installed GTK DLLs; it is not yet a standalone installer. No report or screenshot has been fabricated.

The flat source layout remains unchanged: dashboard charts live in `src/dashboard.c`, shared report calculations and report UI/export in `src/reports.c`, payment audit details in `src/billing.c`, and styling in `assets/style.css`. No external chart library is required.
