#ifndef HOSPITAL_SRC_HISTORY_HISTORY_H
#define HOSPITAL_SRC_HISTORY_HISTORY_H
#include "models.h"
bool history_room(Store *s, char *error);
void history_add(Store *s, const char *patient, const char *doctor, const char *operation);
#endif
