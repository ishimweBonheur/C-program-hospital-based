#ifndef HOSPITAL_UTILS_H
#define HOSPITAL_UTILS_H
#include "models.h"
#include <glib.h>
bool date_valid(const char *date);
void date_today(char out[11]);
int date_days(const char *from, const char *to);
int date_weekday(const char *date);
/* Monday = 0 */
int date_age(const char *dob);
bool required(const char *s);
bool digits(const char *s);
bool identifier(const char *s);
bool amount_parse(const char *s, double *out);
bool integer_parse(const char *s, int *out);
bool fail(char *error, const char *message);
Patient *patient_find(Store *s, const char *id);
Doctor *doctor_find(Store *s, const char *id);
Appointment *appointment_find(Store *s, const char *id);
Bill *bill_find(Store *s, const char *id);
bool has_unpaid(const Store *s, const char *patient);
#endif
