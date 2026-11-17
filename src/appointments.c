#include "hospital.h"
#include "utils.h"
#include "app.h"

/* appointments */
#include <string.h>
#include <stdio.h>
bool appointment_add(Store *s, const char *p, const char *d, const char *date, int hour, char *e)
{
    Doctor *doctor = doctor_find(s, d);
    char today[11];
    date_today(today);
    if (!patient_find(s, p) || !doctor)
        return fail(e, "Patient or doctor not found.");
    if (strcmp(date, patient_find(s, p)->dob) < 0)
        return fail(e, "Appointment cannot precede the patient's birth date.");
    if (!date_valid(date) || strcmp(date, today) < 0 || hour < 8 || hour > 17)
        return fail(e, "Choose today or a future date and an hourly slot from 08:00 to 17:00.");
    if (!(doctor->days & (1u << date_weekday(date))))
        return fail(e, "Doctor is not available on that weekday.");
    for (unsigned i = 0; i < s->na; i++)
    {
        Appointment *a = &s->appointments[i];
        if (a->status != CANCELLED && !strcmp(a->date, date) && a->hour == hour && (!strcmp(a->doctor, d) || !strcmp(a->patient, p)))
            return fail(e, "Doctor or patient already booked in this slot.");
    }
    if (s->na == MAX_RECORDS)
        return fail(e, "Appointment capacity reached.");
    if (!history_room(s, e))
        return false;
    Appointment *a = &s->appointments[s->na++];
    memset(a, 0, sizeof *a);
    snprintf(a->id, TEXT, "APT%04u", s->na);
    g_strlcpy(a->patient, p, TEXT);
    g_strlcpy(a->doctor, d, TEXT);
    g_strlcpy(a->date, date, 11);
    a->hour = hour;
    a->status = SCHEDULED;
    a->fee = doctor->fee;
    history_add(s, p, d, "Schedule appointment");
    return true;
}
bool appointment_status(Store *s, const char *id, int status, char *e)
{
    Appointment *a = appointment_find(s, id);
    if (!a)
        return fail(e, "Appointment not found.");
    if (a->status != SCHEDULED || (status != CANCELLED && status != COMPLETED))
        return fail(e, "Only a scheduled appointment can be cancelled or completed.");
    char today[11];
    date_today(today);
    if (status == COMPLETED && strcmp(a->date, today) > 0)
        return fail(e, "A future appointment cannot be completed.");
    if (!history_room(s, e))
        return false;
    a->status = status;
    history_add(s, a->patient, a->doctor, status == COMPLETED ? "Complete appointment" : "Cancel appointment");
    return true;
}

/* appointment form */
#include <string.h>
void appointment_form_show(AppContext *ctx)
{
    char *selected = ui_selected(ctx);
    char today[11];
    date_today(today);
    const Field fields[] = {
        {"Patient ID", NULL, "", 127}, {"Doctor ID", NULL, "", 127}, {"Date (YYYY-MM-DD)", NULL, today, 10}, {"Hourly slot", "08:00|09:00|10:00|11:00|12:00|13:00|14:00|15:00|16:00|17:00", NULL, 0}};
    char **v = dialog_form(ctx, "Schedule appointment", fields, G_N_ELEMENTS(fields));
    g_free(selected);
    if (!v)
        return;
    char e[LONG_TEXT] = "";
    Store *backup = g_memdup2(ctx->store, sizeof(Store));
    bool ok = false;
    ok = appointment_add(ctx->store, v[0], v[1], v[2], (int)g_ascii_strtoll(v[3], NULL, 10), e);
    g_strfreev(v);
    ui_commit(ctx, backup, ok, e, "Appointment scheduled. The table shows its generated ID.");
}
void appointment_cancel_show(AppContext *ctx)
{
    char *selected = ui_selected(ctx);
    char today[11];
    date_today(today);
    const Field fields[] = {
        {"Appointment ID", NULL, selected, 127}};
    char **v = dialog_form(ctx, "Cancel appointment", fields, G_N_ELEMENTS(fields));
    g_free(selected);
    if (!v)
        return;
    char e[LONG_TEXT] = "";
    Store *backup = g_memdup2(ctx->store, sizeof(Store));
    bool ok = false;
    ok = appointment_status(ctx->store, v[0], CANCELLED, e);
    g_strfreev(v);
    ui_commit(ctx, backup, ok, e, "Appointment cancelled.");
}
void appointment_complete_show(AppContext *ctx)
{
    char *selected = ui_selected(ctx);
    char today[11];
    date_today(today);
    const Field fields[] = {
        {"Appointment ID", NULL, selected, 127}};
    char **v = dialog_form(ctx, "Complete appointment", fields, G_N_ELEMENTS(fields));
    g_free(selected);
    if (!v)
        return;
    char e[LONG_TEXT] = "";
    Store *backup = g_memdup2(ctx->store, sizeof(Store));
    bool ok = false;
    ok = appointment_status(ctx->store, v[0], COMPLETED, e);
    g_strfreev(v);
    ui_commit(ctx, backup, ok, e, "Appointment completed.");
}

/* appointment table */
void appointments_page(AppContext *ctx, GtkWidget *box)
{
    Store *s = ctx->store;
    GtkWidget *bar = ui_toolbar(box);
    ui_button(bar, "Schedule", appointment_form_show, ctx);
    ui_button(bar, "Cancel", appointment_cancel_show, ctx);
    ui_button(bar, "Complete", appointment_complete_show, ctx);
    const char *columns[] = {
        "ID", "Patient", "Doctor", "Date", "Time", "Status"};
    GtkListStore *model = ui_table(ctx, box, columns, G_N_ELEMENTS(columns));
    for (unsigned i = 0; i < s->na; i++)
    {
        Appointment *a = &s->appointments[i];
        char hour[16];
        g_snprintf(hour, sizeof hour, "%02d:00", a->hour);
        const char *row[] = {
            a->id, a->patient, a->doctor, a->date, hour, appointment_status_names[a->status]};
        ui_row(model, row, "#183b46", PANGO_WEIGHT_NORMAL);
    }
}
