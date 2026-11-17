#include "date_utils.h"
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
