#include "hospital.h"
#include "utils.h"

/* validation */
#include <math.h>
#include <string.h>
#include <errno.h>
#include <limits.h>
bool required(const char *s) {
    if (!s) return false;
    for (; *s; s++) if (!g_ascii_isspace(*s)) return true;
    return false;
}
bool digits(const char *s) {
    if (!required(s)) return false;
    for (; *s; s++) if (!g_ascii_isdigit(*s)) return false;
    return true;
}
bool identifier(const char *s) {
    if (!required(s) || strlen(s) >= TEXT) return false;
    for (; *s; s++) if (!g_ascii_isalnum(*s) && *s != '-' && *s != '_') return false;
    return true;
}
bool amount_parse(const char *s, double *out) {
    char *end;
    errno = 0;
    double n = g_ascii_strtod(s, &end);
    if (!required(s) || *end || errno || !isfinite(n) || n < 0 || n > 1e12) return false;
    *out = n;
    return true;
}
bool integer_parse(const char *s, int *out) {
    char *end;
    errno = 0;
    gint64 n = g_ascii_strtoll(s, &end, 10);
    if (!required(s) || *end || errno || n < 0 || n > INT_MAX) return false;
    *out = (int)n;
    return true;
}
bool fail(char *error, const char *message) {
    g_strlcpy(error, message, LONG_TEXT);
    return false;
}
Patient *patient_find(Store *s, const char *id) {
    for (unsigned i=0;i<s->np;i++) if (!s->patients[i].removed && !strcmp(s->patients[i].id,id)) return &s->patients[i];
    return NULL;
}
Doctor *doctor_find(Store *s, const char *id) {
    for (unsigned i=0;i<s->nd;i++) if (!s->doctors[i].removed && !strcmp(s->doctors[i].id,id)) return &s->doctors[i];
    return NULL;
}
Appointment *appointment_find(Store *s, const char *id) {
    for (unsigned i=0;i<s->na;i++) if (!strcmp(s->appointments[i].id,id)) return &s->appointments[i];
    return NULL;
}
Bill *bill_find(Store *s, const char *id) {
    for (unsigned i=0;i<s->nb;i++) if (!strcmp(s->bills[i].id,id)) return &s->bills[i];
    return NULL;
}
bool has_unpaid(const Store *s, const char *id) {
    for (unsigned i=0;i<s->nb;i++) if (!s->bills[i].paid && !strcmp(s->bills[i].patient,id)) return true;
    return false;
}

/* date utils */
#include <glib.h>
#include <stdio.h>
#include <string.h>
static GDate parse(const char *s) {
    GDate d;
    g_date_clear(&d, 1);
    unsigned y, m, day;
    char tail;
    if (s && strlen(s) == 10 && strspn(s,"0123456789-")==10 && sscanf(s, "%4u-%2u-%2u%c", &y, &m, &day, &tail) == 3 && s[4] == '-' && s[7] == '-' && y >= 1900 && y <= 9999 && g_date_valid_dmy(day, m, y)) g_date_set_dmy(&d, day, m, y);
    return d;
}
bool date_valid(const char *s) {
    GDate d = parse(s);
    return g_date_valid(&d);
}
void date_today(char out[11]) {
    GDateTime *now = g_date_time_new_now_local();
    char *s = g_date_time_format(now, "%Y-%m-%d");
    g_strlcpy(out, s, 11);
    g_free(s);
    g_date_time_unref(now);
}
int date_days(const char *a, const char *b) {
    GDate x = parse(a), y = parse(b);
    return g_date_valid(&x) && g_date_valid(&y) ? g_date_days_between(&x, &y) : -1;
}
int date_weekday(const char *s) {
    GDate d = parse(s);
    return g_date_valid(&d) ? (int)g_date_get_weekday(&d) - 1 : -1;
}
int date_age(const char *dob) {
    char today[11];
    date_today(today);
    GDate b = parse(dob), t = parse(today);
    if (!g_date_valid(&b)) return 0;
    return g_date_get_year(&t) - g_date_get_year(&b) - (strcmp(today + 5, dob + 5) < 0);
}
