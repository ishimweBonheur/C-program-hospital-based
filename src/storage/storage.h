#ifndef HOSPITAL_SRC_STORAGE_STORAGE_H
#define HOSPITAL_SRC_STORAGE_STORAGE_H
#include "models.h"
#include <glib.h>
bool storage_load(Store *s, const char *directory, char *error);
bool storage_save(const Store *s, const char *directory, char *error);
bool storage_export(const char *directory, const char *filename, const char *text, char *error);
#endif
