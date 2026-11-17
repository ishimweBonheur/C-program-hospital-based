# Test procedure

Run `make test` in MSYS2 UCRT64. The assertions exercise real business functions and persistent files, with no production records. `test_core.c` prints the name of every checked scenario. The persistence check starts a separate executable process. Temporary artifacts are identified in its output.

| Area | Valid scenarios | Invalid scenarios |
|---|---|---|
| Dates/numbers | Leap year, age, day difference | Invalid leap date, malformed date, NaN, infinity, negative/text amount |
| Patients | Register all fields and insurance types | Duplicate ID, empty name, future birth, nondigit phone |
| Doctors | Positive fee, weekday selection | Duplicate ID, zero fee, no weekday |
| Appointments | Schedule, cancel, reuse slot, complete | Missing references, unavailable weekday, invalid hour, slot conflict, invalid status transition |
| Visits | Completed visit, multiple medicines | Scheduled visit, empty diagnosis, same-day follow-up, invalid prescription days, duplicate visit |
| Admissions | Allocate, release, reuse bed, elapsed days | Occupied bed, invalid bed, duplicate admission, discharge before admission |
| Billing | All four ward rates, exact consultation fee, each insurance type | Negative/nonfinite charges, duplicate charges, active inpatient bill |
| Discounts | 5% and 20%, replacement | Below/above range, unknown reason, paid bill, mutation on rejection |
| Removal | Eligible patient, retained historical references | Admitted patient, unpaid bill, scheduled appointments, ID reuse |
| Reports/export | Exact totals, diagnosis, appointments, text content | Path traversal |
| Storage | Empty initial data, all seven entities, byte comparison, separate-process reload | Corrupt file, incomplete generation, failed save destination |
| Capacity | Normal audit appends | Full history prevents mutation |

`test_gui.c` fills actual GTK form widgets, emits modal responses, and checks resulting store state, table refreshes, history filters and disk reload. `run_gui.py` runs it in a temporary working directory with GTK warnings treated as fatal. It must have a desktop session; it is separate from the headless business tests.

Manual release review should cover appearance at the student's monitor size, keyboard-only usability, confirmation wording and a clean Windows machine after the later standalone packaging stage. These manual checks must not be reported as performed unless recorded separately.
