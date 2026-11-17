#include "app.h"
#include "../src/app/window.h"
#include "../src/patients/patient_form.h"
#include "../src/doctors/doctor_form.h"
#include "../src/appointments/appointment_form.h"
#include "../src/medical/medical_form.h"
#include "../src/admissions/admission_form.h"
#include "../src/admissions/discharge_form.h"
#include "../src/billing/billing_view.h"
#include "../src/storage/storage.h"
#include <string.h>
#include <stdio.h>
#include <glib/gstdio.h>

/* Fill the actual GTK form widgets, then press Save through a GTK response.
 * This harness uses an isolated working directory supplied by the runner. */
typedef struct { const char **values; int index; bool handled; } AutoForm;
static void fill(GtkWidget *widget, AutoForm *form) {
    if(GTK_IS_GRID(widget)) {
        for(int row=0;;row++) {
            GtkWidget *input=gtk_grid_get_child_at(GTK_GRID(widget),1,row);
            if(!input)break;
            fill(input,form);
        }
    } else if(GTK_IS_ENTRY(widget)) {
        gtk_entry_set_text(GTK_ENTRY(widget),form->values[form->index++]);
    } else if(GTK_IS_COMBO_BOX_TEXT(widget)) {
        int choice=(int)g_ascii_strtoll(form->values[form->index++],NULL,10);
        gtk_combo_box_set_active(GTK_COMBO_BOX(widget),choice);
    } else if(GTK_IS_TEXT_VIEW(widget)) {
        gtk_text_buffer_set_text(gtk_text_view_get_buffer(GTK_TEXT_VIEW(widget)),form->values[form->index++],-1);
    } else if(GTK_IS_CHECK_BUTTON(widget)) {
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(widget),TRUE);
    } else if(GTK_IS_CONTAINER(widget)) {
        GList *children=gtk_container_get_children(GTK_CONTAINER(widget));
        for(GList *l=children;l;l=l->next) fill(l->data,form);
        g_list_free(children);
    }
}
static gboolean respond(gpointer data) {
    AutoForm *form=data;
    GList *windows=gtk_window_list_toplevels();
    for(GList *l=windows;l;l=l->next) {
        GtkWidget *w=l->data;
        if(!GTK_IS_DIALOG(w)||!gtk_widget_get_visible(w))continue;
        g_print("Dialog: %s (handled=%d, fields=%d)\n",gtk_window_get_title(GTK_WINDOW(w)),form->handled,form->index);
        if(GTK_IS_MESSAGE_DIALOG(w)) gtk_dialog_response(GTK_DIALOG(w),GTK_RESPONSE_YES);
        else if(!form->handled) {
            fill(gtk_dialog_get_content_area(GTK_DIALOG(w)),form);
            g_print("Filled %d fields\n",form->index);
            form->handled=true;gtk_dialog_response(GTK_DIALOG(w),GTK_RESPONSE_ACCEPT);
        } else gtk_dialog_response(GTK_DIALOG(w),GTK_RESPONSE_CLOSE);
    }
    g_list_free(windows);return G_SOURCE_CONTINUE;
}
static void run_form(AppContext *ctx,void (*fn)(AppContext *),const char **values) {
    AutoForm form={values,0,values==NULL};
    guint timer=g_timeout_add(40,respond,&form);fn(ctx);g_source_remove(timer);
}
static GtkWidget *find_entry(GtkWidget *w) {
    if(GTK_IS_ENTRY(w))return w;
    if(GTK_IS_CONTAINER(w)) {
        GList *children=gtk_container_get_children(GTK_CONTAINER(w));GtkWidget *found=NULL;
        for(GList *l=children;l&&!found;l=l->next)found=find_entry(l->data);
        g_list_free(children);return found;
    }
    return NULL;
}
static GtkWidget *find_button(GtkWidget *w,const char *label) {
    if(GTK_IS_BUTTON(w)&&!g_strcmp0(gtk_button_get_label(GTK_BUTTON(w)),label))return w;
    if(GTK_IS_CONTAINER(w)) {
        GList *children=gtk_container_get_children(GTK_CONTAINER(w));GtkWidget *found=NULL;
        for(GList *l=children;l&&!found;l=l->next)found=find_button(l->data,label);
        g_list_free(children);return found;
    }
    return NULL;
}
int main(int argc,char **argv) {
    setvbuf(stdout,NULL,_IONBF,0);
    g_print("GUI harness starting\n");
    gtk_init(&argc,&argv);
    g_print("GTK initialized\n");
    AppContext ctx={0};ctx.store=g_new0(Store,1);
    /* A plain top-level window avoids session-bus application registration in
     * the harness; the production process still uses GtkApplication. */
    window_activate(NULL,&ctx);
    g_print("Window created\n");
    char today[11];GDateTime *now=g_date_time_new_now_local();char *date=g_date_time_format(now,"%Y-%m-%d");g_strlcpy(today,date,11);g_free(date);g_date_time_unref(now);
    const char *patient[]={"GUI1","GUI Patient","2000-01-01","0","0781234567","Kigali","6","Penicillin","Emergency 0787654321","1"};
    ctx.page=1;app_refresh(&ctx);run_form(&ctx,patient_form_show,patient);g_assert_cmpuint(ctx.store->np,==,1);
    run_form(&ctx,patient_form_show,patient);g_assert_cmpuint(ctx.store->np,==,1);
    g_print("PASS: GTK patient form, save, duplicate error and table refresh\n");
    const char *doctor[]={"DGUI","GUI Doctor","0","10000"};
    ctx.page=2;app_refresh(&ctx);run_form(&ctx,doctor_form_show,doctor);g_assert_cmpuint(ctx.store->nd,==,1);g_assert_cmpuint(ctx.store->doctors[0].days,==,127);
    g_print("PASS: GTK doctor form and all seven weekday checkboxes\n");
    const char *appointment[]={"GUI1","DGUI",today,"0"};
    ctx.page=3;app_refresh(&ctx);run_form(&ctx,appointment_form_show,appointment);g_assert_cmpuint(ctx.store->na,==,1);
    const char *appointment_id[]={"APT0001"};run_form(&ctx,appointment_complete_show,appointment_id);g_assert_cmpint(ctx.store->appointments[0].status,==,COMPLETED);
    g_print("PASS: GTK schedule and complete forms\n");
    const char *medical[]={"APT0001","Fever","Malaria","Medicine | 500mg | 3","2999-01-01"};
    ctx.page=4;app_refresh(&ctx);run_form(&ctx,medical_form_show,medical);g_assert_cmpuint(ctx.store->nm,==,1);
    GtkWidget *entry=find_entry(ctx.content);gtk_entry_set_text(GTK_ENTRY(entry),"missing");g_assert_cmpint(gtk_tree_model_iter_n_children(gtk_tree_view_get_model(GTK_TREE_VIEW(ctx.table)),NULL),==,0);
    gtk_entry_set_text(GTK_ENTRY(entry),"GUI1");g_assert_cmpint(gtk_tree_model_iter_n_children(gtk_tree_view_get_model(GTK_TREE_VIEW(ctx.table)),NULL),==,1);
    g_print("PASS: GTK medical form and patient history filter\n");
    const char *admit[]={"GUI1","0","1","2026-01-01"},*discharge[]={"GUI1","2026-01-03"};
    ctx.page=5;app_refresh(&ctx);run_form(&ctx,admission_form_show,admit);g_assert_cmpint(ctx.store->patients[0].status,==,ADMITTED);
    run_form(&ctx,discharge_form_show,discharge);g_assert_cmpint(ctx.store->admissions[0].days,==,2);
    g_print("PASS: GTK admission and discharge forms\n");
    const char *bill[]={"GUI1","5000","1000"};ctx.page=6;app_refresh(&ctx);run_form(&ctx,bill_form_show,bill);g_assert_cmpuint(ctx.store->nb,==,1);
    const char *discount[]={"BILL0001","10","0"};run_form(&ctx,bill_discount_show,discount);g_assert_cmpfloat(ctx.store->bills[0].discount,==,10);
    const char *pay[]={"BILL0001"};run_form(&ctx,bill_pay_show,pay);g_assert_true(ctx.store->bills[0].paid);
    g_print("PASS: GTK bill, itemized popup, discount and payment\n");
    GtkTreePath *first=gtk_tree_path_new_from_indices(0,-1);
    gtk_tree_selection_select_path(gtk_tree_view_get_selection(GTK_TREE_VIEW(ctx.table)),first);gtk_tree_path_free(first);
    run_form(&ctx,bill_open_show,NULL);run_form(&ctx,bill_export_show,NULL);
    g_assert_true(g_file_test("exports/bills/BILL0001.txt",G_FILE_TEST_EXISTS));
    g_print("PASS: Selected bill popup and actual text export\n");
    const char *pages[]={"Dashboard","Patients","Doctors","Appointments","Medical Records","Admissions","Billing","Activity History","Reports"};
    for(int i=0;i<9;i++) {
        GtkWidget *button=find_button(ctx.window,pages[i]);g_assert_nonnull(button);gtk_button_clicked(GTK_BUTTON(button));
        g_assert_cmpint(ctx.page,==,i);while(gtk_events_pending())gtk_main_iteration();
    }
    ctx.page=7;app_refresh(&ctx);entry=find_entry(ctx.content);gtk_entry_set_text(GTK_ENTRY(entry),"1900-01-01");
    g_assert_cmpint(gtk_tree_model_iter_n_children(gtk_tree_view_get_model(GTK_TREE_VIEW(ctx.table)),NULL),==,0);
    g_print("PASS: All nine populated GTK pages and date history filter\n");
    /* Simulate an unwritable save destination and check UI-level rollback. */
    g_assert_cmpint(g_rename("data","saved-data"),==,0);g_assert_true(g_file_set_contents("data","not a directory",-1,NULL));
    const char *failure[]={"GUI_FAIL","Test rollback","2000-01-01","0","0781234567","Kigali","6","","Emergency","0"};
    unsigned history=ctx.store->nh;ctx.page=1;app_refresh(&ctx);run_form(&ctx,patient_form_show,failure);
    g_assert_cmpuint(ctx.store->np,==,1);g_assert_cmpuint(ctx.store->nh,==,history);
    g_assert_cmpint(g_remove("data"),==,0);g_assert_cmpint(g_rename("saved-data","data"),==,0);
    g_print("PASS: Failed save rolls back patient and audit changes\n");
    char error[LONG_TEXT];Store *loaded=g_new0(Store,1);g_assert_true(storage_load(loaded,"data",error));g_assert_cmpuint(loaded->nb,==,1);g_assert_true(loaded->bills[0].paid);
    g_print("PASS: GTK operations persisted and reloaded\n");
    g_free(loaded);gtk_widget_destroy(ctx.window);g_free(ctx.store);return 0;
}
