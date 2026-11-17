#ifndef HOSPITAL_SRC_UTILS_VALIDATION_H
#define HOSPITAL_SRC_UTILS_VALIDATION_H
#include "models.h"
#include <glib.h>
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
