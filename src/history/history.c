#include "history.h"
#include "../utils/validation.h"
bool history_room(Store *s, char *error) {
    return s->nh < MAX_HISTORY || fail(error, "History capacity reached. Archive the project before adding records.");
}
void history_add(Store *s, const char *patient, const char *doctor, const char *operation) {
    History *h = &s->history[s->nh++];
    GDateTime *now = g_date_time_new_now_local();
    char *stamp = g_date_time_format(now, "%Y-%m-%d %H:%M:%S");
    g_strlcpy(h->timestamp, stamp, sizeof h->timestamp);
    g_free(stamp);
    g_date_time_unref(now);
    g_strlcpy(h->patient, patient, TEXT);
    g_strlcpy(h->doctor, doctor, TEXT);
    g_strlcpy(h->operation, operation, LONG_TEXT);
}
