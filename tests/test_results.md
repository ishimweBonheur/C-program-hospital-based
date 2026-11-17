# Recorded verification results

Latest cleanup verification: 84 core checks and 10 GTK workflow groups passed. The separately rebuilt executable launched and rendered all nine pages. The running distribution executable could not be overwritten. See `../docs/cleanup-report.md` and `cleanup-build-results.txt`, `cleanup-core-results.txt`, `cleanup-gui-results.txt` for the new evidence. The original results below are retained.

Run date: 16 November 2026. Environment: Windows, MSYS2 UCRT64, gcc.exe (Rev7, Built by MSYS2 project) 16.2.0, GTK 3.24.52.

- Original application restructuring: compiled successfully before adding features.
- Final `make rebuild`: exit 0, no compiler warnings.
- Final `make test`: 84 core checks passed.
- GTK integration: 10 workflow groups passed with `G_DEBUG=fatal-warnings`.
- Production `hospital.exe --smoke-test`: all nine pages rendered; exit 0.

The core tests used temporary files, including a separate process for reload. The GTK tests used real widgets, dialogs and synthetic patient data in an isolated directory. The GUI tests also checked sidebar signals, actual bill export, patient/date filters and rollback of both patient and audit changes after a failed save. Production data was not populated with test records.

Raw evidence: `build-results.txt`, `core-results.txt`, `gui-results.txt`.

Manual usability review, real clinical data, long-duration use, a standalone clean-machine installation and the later thesis report have not been verified or produced.

## Core checks

| # | Check | Result |
|---|---|---|
| 1 | Missing data files load an empty store | PASS |
| 2 | Leap date accepted | PASS |
| 3 | Invalid leap date rejected | PASS |
| 4 | Malformed date rejected | PASS |
| 5 | Age and elapsed days calculated | PASS |
| 6 | Numeric validation rejects NaN, infinity and text | PASS |
| 7 | Register patient with full details | PASS |
| 8 | Reject duplicate patient ID | PASS |
| 9 | Reject empty name | PASS |
| 10 | Reject future birth date | PASS |
| 11 | Reject nondigit phone | PASS |
| 12 | Register private insurance patient | PASS |
| 13 | Register uninsured patient | PASS |
| 14 | Add doctor | PASS |
| 15 | Reject duplicate doctor | PASS |
| 16 | Reject zero fee | PASS |
| 17 | Reject doctor without available days | PASS |
| 18 | Add restricted-day doctor | PASS |
| 19 | Reject nonexistent patient | PASS |
| 20 | Reject nonexistent doctor | PASS |
| 21 | Reject unavailable weekday | PASS |
| 22 | Reject invalid hourly slot | PASS |
| 23 | Schedule valid appointment | PASS |
| 24 | Reject doctor slot conflict | PASS |
| 25 | Reject removal with scheduled appointment | PASS |
| 26 | Cancel appointment | PASS |
| 27 | Reuse cancelled slot | PASS |
| 28 | Reject visit for scheduled appointment | PASS |
| 29 | Complete appointment | PASS |
| 30 | Reject completed appointment transition | PASS |
| 31 | Reject empty diagnosis | PASS |
| 32 | Reject same-day follow-up | PASS |
| 33 | Reject invalid prescription days | PASS |
| 34 | Save completed visit with multiple medicines | PASS |
| 35 | Reject duplicate medical record | PASS |
| 36 | Admit patient | PASS |
| 37 | Reject occupied bed | PASS |
| 38 | Reject invalid bed number | PASS |
| 39 | Reject duplicate admission | PASS |
| 40 | Reject removal of admitted patient | PASS |
| 41 | Reject final bill during active stay | PASS |
| 42 | Reject discharge before admission | PASS |
| 43 | Discharge and calculate days | PASS |
| 44 | Released bed can be allocated | PASS |
| 45 | Same-day discharge has zero nights | PASS |
| 46 | Generate public insurance bill | PASS |
| 47 | Consultation and General ward charges exact | PASS |
| 48 | Public covers 50 percent | PASS |
| 49 | Completed visits and stays are not billed twice | PASS |
| 50 | Reject removal with unpaid bill | PASS |
| 51 | Reject discount below minimum without changes | PASS |
| 52 | Reject discount above maximum | PASS |
| 53 | Reject unrecognized discount reason | PASS |
| 54 | Apply minimum discount | PASS |
| 55 | Maximum discount replaces earlier discount | PASS |
| 56 | Mark bill paid | PASS |
| 57 | Reject discount on paid bill | PASS |
| 58 | Reject duplicate payment | PASS |
| 59 | Remove eligible patient and retain history | PASS |
| 60 | Removed IDs cannot be reused | PASS |
| 61 | Private insurance bill | PASS |
| 62 | Uninsured bill | PASS |
| 63 | Reject negative charge | PASS |
| 64 | Reject nonfinite charge | PASS |
| 65 | ICU ward stay | PASS |
| 66 | Maternity ward stay | PASS |
| 67 | Paediatric ward stay | PASS |
| 68 | Exact remaining ward rates | PASS |
| 69 | Additional appointment for history | PASS |
| 70 | Another appointment for report | PASS |
| 71 | Report uses stored data | PASS |
| 72 | Export report text | PASS |
| 73 | Bill includes itemization and payable | PASS |
| 74 | Export bill text | PASS |
| 75 | Reject export traversal | PASS |
| 76 | Save every entity in one transaction | PASS |
| 77 | Reload every entity | PASS |
| 78 | Persist all records byte for byte | PASS |
| 79 | Persistence survives a new process | PASS |
| 80 | Reject corrupt data without partial load | PASS |
| 81 | Saving a new complete generation recovers test data | PASS |
| 82 | Reject incomplete generation | PASS |
| 83 | Cannot save through a file used as directory | PASS |
| 84 | History capacity blocks mutation safely | PASS |

## GTK workflow groups

| # | Check | Result |
|---|---|---|
| 1 | GTK patient form, save, duplicate error and table refresh | PASS |
| 2 | GTK doctor form and all seven weekday checkboxes | PASS |
| 3 | GTK schedule and complete forms | PASS |
| 4 | GTK medical form and patient history filter | PASS |
| 5 | GTK admission and discharge forms | PASS |
| 6 | GTK bill, itemized popup, discount and payment | PASS |
| 7 | Selected bill popup and actual text export | PASS |
| 8 | All nine populated GTK pages and date history filter | PASS |
| 9 | Failed save rolls back patient and audit changes | PASS |
| 10 | GTK operations persisted and reloaded | PASS |
