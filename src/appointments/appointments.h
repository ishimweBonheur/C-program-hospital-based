#ifndef HOSPITAL_SRC_APPOINTMENTS_APPOINTMENTS_H
#define HOSPITAL_SRC_APPOINTMENTS_APPOINTMENTS_H
#include "models.h"
bool appointment_add(Store *s, const char *patient, const char *doctor, const char *date, int hour, char *error);
bool appointment_status(Store *s, const char *id, int status, char *error);
#endif
