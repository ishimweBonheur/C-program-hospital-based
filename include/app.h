#ifndef HOSPITAL_INCLUDE_APP_H
#define HOSPITAL_INCLUDE_APP_H
#include <gtk/gtk.h>
#include "models.h"
typedef struct {
    Store *store;
    GtkWidget *window, *content, *table;
    int page;
    gboolean smoke;
} AppContext;
int app_run(int argc, char **argv);
void app_refresh(AppContext *ctx);
#endif
