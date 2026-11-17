#include "hospital.h"
#include "utils.h"
#include "app.h"

/* admissions */
#include <string.h>
#include <stdio.h>
const char *const ward_names[4] = {
    "General", "ICU", "Maternity", "Paediatric"};
const int ward_capacity[4] = {
    20, 10, 15, 15};
const double ward_rates[4] = {
    20000, 80000, 35000, 25000};
const char *const insurance_names[3] = {
    "None", "Public", "Private"};
const char *const patient_status_names[3] = {
    "Outpatient", "Admitted", "Discharged"};
const char *const appointment_status_names[3] = {
    "Scheduled", "Cancelled", "Completed"};
const char *const specializations[5] = {
    "General", "Paediatrics", "Surgery", "Cardiology", "Dermatology"};
bool admission_add(Store *s, const char *id, int ward, int bed, const char *date, char *e)
{
    Patient *p = patient_find(s, id);
    char today[11];
    date_today(today);
    if (!p)
        return fail(e, "Patient not found.");
    if (p->status == ADMITTED)
        return fail(e, "Patient is already admitted.");
    if (ward < 0 || ward >= WARD_COUNT || bed < 1 || bed > ward_capacity[ward])
        return fail(e, "Bed number must be within the selected ward's capacity.");
    if (!date_valid(date) || strcmp(date, today) > 0 || strcmp(date, p->dob) < 0)
        return fail(e, "Admission date must be between birth date and today.");
    for (unsigned i = 0; i < s->ni; i++)
    {
        Admission *a = &s->admissions[i];
        if (!*a->discharged && a->ward == ward && a->bed == bed)
            return fail(e, "Bed is occupied.");
        if (!strcmp(a->patient, id) && *a->discharged && strcmp(date, a->discharged) < 0)
            return fail(e, "Admission cannot precede the previous discharge.");
    }
    if (s->ni == MAX_RECORDS)
        return fail(e, "Admission capacity reached.");
    if (!history_room(s, e))
        return false;
    Admission *a = &s->admissions[s->ni++];
    memset(a, 0, sizeof *a);
    snprintf(a->id, TEXT, "ADM%04u", s->ni);
    g_strlcpy(a->patient, id, TEXT);
    g_strlcpy(a->admitted, date, 11);
    a->ward = ward;
    a->bed = bed;
    p->status = ADMITTED;
    history_add(s, id, "", "Admit patient");
    return true;
}
bool admission_discharge(Store *s, const char *id, const char *date, char *e)
{
    Patient *p = patient_find(s, id);
    char today[11];
    date_today(today);
    if (!p || p->status != ADMITTED)
        return fail(e, "Patient is not admitted.");
    for (unsigned i = 0; i < s->ni; i++)
    {
        Admission *a = &s->admissions[i];
        if (strcmp(a->patient, id) || *a->discharged)
            continue;
        if (!date_valid(date) || strcmp(date, today) > 0 || strcmp(date, a->admitted) < 0)
            return fail(e, "Discharge date must be between admission date and today.");
        if (!history_room(s, e))
            return false;
        g_strlcpy(a->discharged, date, 11);
        a->days = date_days(a->admitted, date);
        p->status = DISCHARGED;
        history_add(s, id, "", "Discharge patient; bed released");
        return true;
    }
    return fail(e, "Active admission record not found.");
}

/* admission form */
#include <string.h>
void admission_form_show(AppContext *ctx)
{
    char *selected = ui_selected(ctx);
    char today[11];
    date_today(today);
    const Field fields[] = {
        {"Patient ID", NULL, "", 127}, {"Ward", "General|ICU|Maternity|Paediatric", NULL, 0}, {"Bed (General 1-20, ICU 1-10,\nMaternity / Paediatric 1-15)", NULL, "", 10}, {"Admission date", NULL, today, 10}};
    char **v = dialog_form(ctx, "Admit patient", fields, G_N_ELEMENTS(fields));
    g_free(selected);
    if (!v)
        return;
    char e[LONG_TEXT] = "";
    Store *backup = g_memdup2(ctx->store, sizeof(Store));
    bool ok = false;
    int ward = 0, bed;
    for (int i = 0; i < 4; i++)
        if (!strcmp(v[1], ward_names[i]))
            ward = i;
    if (!integer_parse(v[2], &bed))
        fail(e, "Enter a whole bed number.");
    else
        ok = admission_add(ctx->store, v[0], ward, bed, v[3], e);
    g_strfreev(v);
    ui_commit(ctx, backup, ok, e, "Patient admitted; bed allocated.");
}

/* discharge form */
#include <string.h>
void discharge_form_show(AppContext *ctx)
{
    char *selected = ui_selected(ctx);
    char today[11];
    date_today(today);
    const Field fields[] = {
        {"Patient ID", NULL, "", 127}, {"Discharge date", NULL, today, 10}};
    char **v = dialog_form(ctx, "Discharge patient", fields, G_N_ELEMENTS(fields));
    g_free(selected);
    if (!v)
        return;
    char e[LONG_TEXT] = "";
    Store *backup = g_memdup2(ctx->store, sizeof(Store));
    bool ok = false;
    ok = admission_discharge(ctx->store, v[0], v[1], e);
    g_strfreev(v);
    ui_commit(ctx, backup, ok, e, "Patient discharged; bed released. Days stayed are shown in the table.");
}

/* admission view */
void admissions_page(AppContext *ctx, GtkWidget *box)
{
    Store *s = ctx->store;
    GtkWidget *bar = ui_toolbar(box);
    ui_button(bar, "Admit patient", admission_form_show, ctx);
    ui_button(bar, "Discharge patient", discharge_form_show, ctx);
    const char *columns[] = {
        "ID", "Patient", "Ward", "Bed", "Admission", "Discharge", "Days stayed"};
    GtkListStore *model = ui_table(ctx, box, columns, G_N_ELEMENTS(columns));
    for (unsigned i = 0; i < s->ni; i++)
    {
        Admission *a = &s->admissions[i];
        char bed[16], days[16];
        g_snprintf(bed, sizeof bed, "%d", a->bed);
        g_snprintf(days, sizeof days, "%d", a->days);
        const char *row[] = {
            a->id, a->patient, ward_names[a->ward], bed, a->admitted, *a->discharged ? a->discharged : "Admitted", *a->discharged ? days : "In progress"};
        ui_row(model, row, *a->discharged ? "#183b46" : "#c0392b", PANGO_WEIGHT_NORMAL);
    }
}
