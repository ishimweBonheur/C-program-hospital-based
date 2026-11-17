#ifndef HOSPITAL_SRC_BILLING_BILLING_H
#define HOSPITAL_SRC_BILLING_BILLING_H
#include "models.h"
bool bill_generate(Store *s, const char *patient, double medicine, double laboratory, char *error);
double bill_total(const Bill *bill);
double bill_payable(const Bill *bill);
bool bill_pay(Store *s, const char *id, char *error);
char *bill_text(const Bill *bill);
#endif
