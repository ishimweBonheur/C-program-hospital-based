#ifndef HOSPITAL_INCLUDE_CONSTANTS_H
#define HOSPITAL_INCLUDE_CONSTANTS_H
#define MAX_RECORDS 1000
#define MAX_HISTORY 10000
#define TEXT 128
#define LONG_TEXT 512
#define WARD_COUNT 4
extern const char *const ward_names[4];
extern const int ward_capacity[4];
extern const double ward_rates[4];
extern const char *const insurance_names[3];
extern const char *const patient_status_names[3];
extern const char *const appointment_status_names[3];
extern const char *const specializations[5];
#endif
