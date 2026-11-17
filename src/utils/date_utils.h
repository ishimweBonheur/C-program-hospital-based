#ifndef HOSPITAL_SRC_UTILS_DATE_UTILS_H
#define HOSPITAL_SRC_UTILS_DATE_UTILS_H
#include <stdbool.h>
bool date_valid(const char *date);
void date_today(char out[11]);
int date_days(const char *from, const char *to);
int date_weekday(const char *date);
/* Monday = 0 */
int date_age(const char *dob);
#endif
