#ifndef HOSPITAL_SRC_DOCTORS_DOCTORS_H
#define HOSPITAL_SRC_DOCTORS_DOCTORS_H
#include "models.h"
bool doctor_add(Store *s, const Doctor *doctor, char *error);
bool doctor_remove(Store *s, const char *id, char *error);
#endif
