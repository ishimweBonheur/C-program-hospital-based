#ifndef HOSPITAL_SRC_PATIENTS_PATIENTS_H
#define HOSPITAL_SRC_PATIENTS_PATIENTS_H
#include "models.h"
bool patient_add(Store *s, const Patient *patient, char *error);
bool patient_remove(Store *s, const char *id, char *error);
#endif
