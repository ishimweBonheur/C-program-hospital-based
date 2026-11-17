#include "report_view.h"
#include "reports.h"
#include "../utils/dialogs.h"
#include "../storage/storage.h"
static void export_report(AppContext *ctx) {
    char *text=report_generate(ctx->store),e[LONG_TEXT];
    bool ok=storage_export("exports/reports","hospital_report",text,e);
    g_free(text);
    dialog_message(ctx,!ok,ok?"Report exported to exports/reports/hospital_report.txt.":e);
}
void reports_page(AppContext *ctx,GtkWidget *box) {
    GtkWidget *bar=ui_toolbar(box);
    ui_button(bar,"Export report",export_report,ctx);
    GtkWidget *sc=gtk_scrolled_window_new(NULL,NULL),*text=gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(text),FALSE);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(text),TRUE);
    char *report=report_generate(ctx->store);
    gtk_text_buffer_set_text(gtk_text_view_get_buffer(GTK_TEXT_VIEW(text)),report,-1);
    g_free(report);
    gtk_container_add(GTK_CONTAINER(sc),text);
    gtk_box_pack_start(GTK_BOX(box),sc,TRUE,TRUE,0);
}
