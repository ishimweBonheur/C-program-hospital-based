#ifndef HOSPITAL_SRC_UTILS_DIALOGS_H
#define HOSPITAL_SRC_UTILS_DIALOGS_H
#include "app.h"
typedef struct {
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
