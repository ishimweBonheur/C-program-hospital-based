#ifndef HOSPITAL_APP_H
#define HOSPITAL_APP_H
#include <gtk/gtk.h>
#include "models.h"
#include "hospital.h"
#include "auth.h"
typedef struct
{
    Store *store;
    GtkWidget *window, *content, *table;
    int page;
    gboolean smoke;
    AuthUser session;
} AppContext;
int app_run(int argc, char **argv);
void app_refresh(AppContext *ctx);
void admission_form_show(AppContext *ctx);
void admissions_page(AppContext *ctx, GtkWidget *box);
void discharge_form_show(AppContext *ctx);
GtkWidget *sidebar_create(AppContext *ctx);
extern const char *const page_names[10];
void users_page(AppContext *ctx,GtkWidget *box);
void window_activate(GtkApplication *app, gpointer data);
void appointment_form_show(AppContext *ctx);
void appointment_cancel_show(AppContext *ctx);
void appointment_complete_show(AppContext *ctx);
void appointments_page(AppContext *ctx, GtkWidget *box);
void billing_page(AppContext *ctx, GtkWidget *box);
void bill_form_show(AppContext *ctx);
void bill_pay_show(AppContext *ctx);
void bill_discount_show(AppContext *ctx);
void bill_open_show(AppContext *ctx);
void bill_export_show(AppContext *ctx);
void dashboard_page(AppContext *ctx, GtkWidget *box);
GtkWidget *dashboard_charts(const ReportStats *stats);
GtkWidget *dashboard_cards(const ReportStats *stats);
void doctor_form_show(AppContext *ctx);
void doctor_remove_show(AppContext *ctx);
void doctors_page(AppContext *ctx, GtkWidget *box);
void history_page(AppContext *ctx, GtkWidget *box);
void medical_form_show(AppContext *ctx);
void medical_page(AppContext *ctx, GtkWidget *box);
void patient_form_show(AppContext *ctx);
void patient_remove_show(AppContext *ctx);
void patients_page(AppContext *ctx, GtkWidget *box);
void reports_page(AppContext *ctx, GtkWidget *box);
typedef struct
{
    const char *label, *choices, *initial;
    int limit;
} Field;
char **dialog_form(AppContext *ctx, const char *title, const Field *fields, int count);
bool dialog_confirm(AppContext *ctx, const char *message);
void dialog_message(AppContext *ctx, bool error, const char *message);
void dialog_text(AppContext *ctx, const char *title, const char *text);
char *ui_selected(AppContext *ctx);
bool ui_commit(AppContext *ctx, Store *backup, bool success, char *error, const char *message);
GtkWidget *ui_toolbar(GtkWidget *box);
void ui_button(GtkWidget *bar, const char *label, void (*action)(AppContext *), AppContext *ctx);
GtkListStore *ui_table(AppContext *ctx, GtkWidget *box, const char *const *columns, int count);
void ui_row(GtkListStore *model, const char *const *values, const char *color, int weight);
#endif
