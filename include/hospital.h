#ifndef HOSPITAL_H
#define HOSPITAL_H
#include "models.h"
#include <glib.h>
bool admission_add(Store *s, const char *patient, int ward, int bed, const char *date, char *error);
bool admission_discharge(Store *s, const char *patient, const char *date, char *error);
bool appointment_add(Store *s, const char *patient, const char *doctor, const char *date, int hour, char *error);
bool appointment_status(Store *s, const char *id, int status, char *error);
bool bill_generate(Store *s, const char *patient, double medicine, double laboratory, char *error);
double bill_total(const Bill *bill);
double bill_payable(const Bill *bill);
bool bill_pay(Store *s, const char *id, char *error);
char *bill_text(const Bill *bill);
bool bill_discount(Store *s, const char *bill, double percent, const char *reason, char *error);
double insurance_fraction(int type);
bool doctor_add(Store *s, const Doctor *doctor, char *error);
bool doctor_remove(Store *s, const char *id, char *error);
bool history_room(Store *s, char *error);
void history_add(Store *s, const char *patient, const char *doctor, const char *operation);
bool medical_add(Store *s, const Medical *record, char *error);
bool patient_add(Store *s, const Patient *patient, char *error);
bool patient_remove(Store *s, const char *id, char *error);
char *report_generate(const Store *store);
bool storage_load(Store *s, const char *directory, char *error);
bool storage_save(const Store *s, const char *directory, char *error);
bool storage_export(const char *directory, const char *filename, const char *text, char *error);
#endif
