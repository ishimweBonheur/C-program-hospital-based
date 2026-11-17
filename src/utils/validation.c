#include "validation.h"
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
