#include "window.h"
#include "sidebar.h"
#include "../dashboard/dashboard.h"
#include "../patients/patient_table.h"
#include "../doctors/doctor_table.h"
#include "../appointments/appointment_table.h"
#include "../medical/medical_history.h"
#include "../admissions/admission_view.h"
#include "../billing/billing_table.h"
#include "../history/history_view.h"
#include "../reports/report_view.h"
void app_refresh(AppContext *ctx) {
    ctx->table=NULL;
    GList *children=gtk_container_get_children(GTK_CONTAINER(ctx->content));
    for(GList *l=children;l;l=l->next) gtk_widget_destroy(l->data);
    g_list_free(children);
    GtkWidget *title=gtk_label_new(page_names[ctx->page]);
    gtk_widget_set_halign(title,GTK_ALIGN_START);
    gtk_style_context_add_class(gtk_widget_get_style_context(title),"page-title");
    gtk_box_pack_start(GTK_BOX(ctx->content),title,FALSE,FALSE,0);
    void (*pages[])(AppContext *,GtkWidget *)= {
        dashboard_page,patients_page,doctors_page,appointments_page,medical_page,admissions_page,billing_page,history_page,reports_page
    };
    pages[ctx->page](ctx,ctx->content);
    gtk_widget_show_all(ctx->content);
}
static gboolean smoke_step(gpointer data) {
    AppContext *ctx=data;
    if(ctx->page==8) {
        g_print("GUI smoke: all nine pages rendered\n");
        gtk_widget_destroy(ctx->window);
        return G_SOURCE_REMOVE;
    }
    ctx->page++;
    app_refresh(ctx);
    return G_SOURCE_CONTINUE;
}
void window_activate(GtkApplication *app,gpointer data) {
    AppContext *ctx=data;
    if(ctx->window) {
        gtk_window_present(GTK_WINDOW(ctx->window));
        return;
    }
    ctx->window=app ? gtk_application_window_new(app) : gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(ctx->window),"Hospital Patient Management System");
    gtk_window_set_default_size(GTK_WINDOW(ctx->window),1200,750);
    GtkWidget *layout=gtk_box_new(GTK_ORIENTATION_HORIZONTAL,0);
    gtk_container_add(GTK_CONTAINER(ctx->window),layout);
    gtk_box_pack_start(GTK_BOX(layout),sidebar_create(ctx),FALSE,FALSE,0);
    ctx->content=gtk_box_new(GTK_ORIENTATION_VERTICAL,15);
    gtk_widget_set_margin_start(ctx->content,24);
    gtk_widget_set_margin_end(ctx->content,24);
    gtk_widget_set_margin_top(ctx->content,24);
    gtk_widget_set_margin_bottom(ctx->content,24);
    gtk_box_pack_start(GTK_BOX(layout),ctx->content,TRUE,TRUE,0);
    GtkCssProvider *css=gtk_css_provider_new();
    GError *error=NULL;
    if(!gtk_css_provider_load_from_path(css,"assets/css/style.css",&error)) {
        g_warning("CSS: %s",error->message);
        g_clear_error(&error);
    }
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(),GTK_STYLE_PROVIDER(css),GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    g_object_unref(css);
    app_refresh(ctx);
    gtk_widget_show_all(ctx->window);
    if(ctx->smoke)g_timeout_add(120,smoke_step,ctx);
}
