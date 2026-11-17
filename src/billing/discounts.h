#ifndef HOSPITAL_SRC_BILLING_DISCOUNTS_H
#define HOSPITAL_SRC_BILLING_DISCOUNTS_H
#include "models.h"
bool bill_discount(Store *s, const char *bill, double percent, const char *reason, char *error);
#endif
