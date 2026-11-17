#ifndef HOSPITAL_SRC_ADMISSIONS_ADMISSIONS_H
#define HOSPITAL_SRC_ADMISSIONS_ADMISSIONS_H
#include "models.h"
bool admission_add(Store *s, const char *patient, int ward, int bed, const char *date, char *error);
bool admission_discharge(Store *s, const char *patient, const char *date, char *error);
#endif
