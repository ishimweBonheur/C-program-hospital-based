#include "hospital.h"
#include "utils.h"
#include "app.h"

/* app */
#include <string.h>
#ifdef G_OS_WIN32
#include <windows.h>
#endif
int app_run(int argc,char **argv) {
#ifdef G_OS_WIN32
    /* Windows has no required D-Bus service. Use an OS handle to prevent two
     * processes from independently overwriting this folder's patient records. */
    char *cwd=g_get_current_dir();
    char *folder_key=g_ascii_strdown(cwd,-1);
    char *hash=g_compute_checksum_for_string(G_CHECKSUM_SHA256,folder_key,-1);
    char *name=g_strconcat("Local\\Hospital-",hash,NULL);
    HANDLE lock=CreateMutexA(NULL,FALSE,name);
    DWORD lock_error=GetLastError();
    g_free(name);g_free(hash);g_free(folder_key);g_free(cwd);
    if(!lock || lock_error==ERROR_ALREADY_EXISTS) {
        if(lock)CloseHandle(lock);
        const char *message="Hospital is already open for this folder, or its application lock is unavailable.";
        g_printerr("%s\n",message);
        if(gtk_init_check(NULL,NULL)) {
            GtkWidget *dialog=gtk_message_dialog_new(NULL,GTK_DIALOG_MODAL,GTK_MESSAGE_ERROR,GTK_BUTTONS_CLOSE,"%s",message);
            gtk_dialog_run(GTK_DIALOG(dialog));gtk_widget_destroy(dialog);
        }
        return 1;
    }
    g_setenv("DBUS_SESSION_BUS_ADDRESS","disabled:",FALSE);
#endif
    AppContext ctx= {
        0
    };
    ctx.store=g_new0(Store,1);
    if(argc==2&&!strcmp(argv[1],"--smoke-test")) {
        ctx.smoke=TRUE;
        argc=1;
    }
    char error[LONG_TEXT];
    if(!storage_load(ctx.store,"data",error)) {
        g_printerr("%s\n",error);
        if(gtk_init_check(NULL,NULL)) {
            GtkWidget *d=gtk_message_dialog_new(NULL,GTK_DIALOG_MODAL,GTK_MESSAGE_ERROR,GTK_BUTTONS_CLOSE,"Cannot load hospital records: %s",error);
            gtk_dialog_run(GTK_DIALOG(d));
            gtk_widget_destroy(d);
        }
        g_free(ctx.store);
#ifdef G_OS_WIN32
        CloseHandle(lock);
#endif
        return 1;
    }
    GtkApplication *app=gtk_application_new("com.hospital.management",G_APPLICATION_NON_UNIQUE);
    g_signal_connect(app,"activate",G_CALLBACK(window_activate),&ctx);
    int status=g_application_run(G_APPLICATION(app),argc,argv);
    g_object_unref(app);
    g_free(ctx.store);
#ifdef G_OS_WIN32
    CloseHandle(lock);
#endif
    return status;
}

/* sidebar */
const char *const page_names[9]= {
    "Dashboard","Patients","Doctors","Appointments","Medical Records","Admissions","Billing","Activity History","Reports"
};
static void navigate(GtkButton *button,gpointer data) {
    AppContext *ctx=data;
    ctx->page=GPOINTER_TO_INT(g_object_get_data(G_OBJECT(button),"page"));
    app_refresh(ctx);
}
GtkWidget *sidebar_create(AppContext *ctx) {
    GtkWidget *sidebar=gtk_box_new(GTK_ORIENTATION_VERTICAL,8);
    gtk_widget_set_size_request(sidebar,220,-1);
    gtk_style_context_add_class(gtk_widget_get_style_context(sidebar),"sidebar");
    GtkWidget *brand=gtk_label_new("HOSPITAL SYSTEM");
    gtk_style_context_add_class(gtk_widget_get_style_context(brand),"brand");
    gtk_box_pack_start(GTK_BOX(sidebar),brand,FALSE,FALSE,25);
    for(int i=0;i<9;i++) {
        GtkWidget *button=gtk_button_new_with_label(page_names[i]);
        gtk_style_context_add_class(gtk_widget_get_style_context(button),"nav-button");
        g_object_set_data(G_OBJECT(button),"page",GINT_TO_POINTER(i));
        g_signal_connect(button,"clicked",G_CALLBACK(navigate),ctx);
        gtk_box_pack_start(GTK_BOX(sidebar),button,FALSE,FALSE,0);
    }
    return sidebar;
}

/* window */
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
    if(!gtk_css_provider_load_from_path(css,"assets/style.css",&error)) {
        g_warning("CSS: %s",error->message);
        g_clear_error(&error);
    }
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(),GTK_STYLE_PROVIDER(css),GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    g_object_unref(css);
    app_refresh(ctx);
    gtk_widget_show_all(ctx->window);
    if(ctx->smoke)g_timeout_add(120,smoke_step,ctx);
}
