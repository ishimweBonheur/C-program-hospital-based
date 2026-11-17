#include "sidebar.h"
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
