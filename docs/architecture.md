# Architecture and requirement mapping

| Assignment | Business functions | GTK interface |
|---|---|---|
| 1–2 Patients | `patients/patients.c` | `patient_form.c`, `patient_table.c` |
| 3 Doctors | `doctors/doctors.c` | `doctor_form.c`, `doctor_table.c` |
| 4 Appointments | `appointments/appointments.c` | `appointment_form.c`, `appointment_table.c` |
| 5 Medical visits | `medical/medical.c` | `medical_form.c`, `medical_history.c` |
| 6 Admissions | `admissions/admissions.c` | `admission_form.c`, `discharge_form.c`, `admission_view.c` |
| 7 Billing | `billing/billing.c`, `insurance.c` | `billing_view.c`, `billing_table.c` |
| 8 Discount/removal | `billing/discounts.c`, `patients/patients.c` | billing/patient forms |
| 9 Audit | `history/history.c` | `history_view.c` |
| 10 Reports | `reports/reports.c` | `report_view.c` |

Dependencies flow from the window to feature interfaces, then to business functions, shared validation and audit. Storage knows the shared models and validates relationships on load. Business functions do not depend on the window, dialogs or GTK. The form layer coordinates save/rollback. Reports and bills return allocated text which their caller frees.

`src/app/window.c` chooses a page builder using a function pointer array. Sidebar callbacks receive the same context through GTK signal user data. Each redraw destroys the previous page's widgets and builds the current state. Table models are owned by their tree view; filter models own their child model, and their filter data is released with the model. Modal form results are NULL-terminated arrays released with `g_strfreev`.

Deletion uses a removed flag rather than moving array records, preventing dangling references and ID reuse. Appointment fees are captured at scheduling time so historical charges remain stable. The billed flags prevent a later invoice from charging the same consultation or stay again. Insurance and discount data are stored in each bill so reports do not depend on later demographic changes.

The initial application contained a dashboard and placeholder feature pages. It was reorganized and compiled before adding the business modules. The unused dashboard backup and old executable were removed during the approved cleanup. Empty form/table files from the example tree were not created when a real responsibility already belongs to another file (for example, admissions uses one actual table view).
