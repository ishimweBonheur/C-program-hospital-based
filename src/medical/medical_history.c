#include "medical_history.h"
#include "medical_form.h"
#include "../utils/dialogs.h"
#include <string.h>
static void history_filter(GtkEditable *entry,gpointer data) {
    GtkTreeModelFilter *filter=data;
    g_object_set_data_full(G_OBJECT(filter),"patient",g_strdup(gtk_entry_get_text(GTK_ENTRY(entry))),g_free);
    gtk_tree_model_filter_refilter(filter);
}
static gboolean visible(GtkTreeModel *model,GtkTreeIter *iter,gpointer data) {
    const char *id=g_object_get_data(G_OBJECT(data),"patient");
    char *patient;
    gtk_tree_model_get(model,iter,1,&patient,-1);
    gboolean result=!id||!*id||!strcmp(id,patient);
    g_free(patient);
    return result;
}
void medical_page(AppContext *ctx,GtkWidget *box) {
    GtkWidget *bar=ui_toolbar(box);
    ui_button(bar,"Record visit",medical_form_show,ctx);
    GtkWidget *entry=gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(entry),"Filter by exact patient ID");
    gtk_box_pack_start(GTK_BOX(bar),entry,TRUE,TRUE,0);
    const char *columns[]= {
        "Record ID","Patient","Appointment","Visit date","Symptoms","Diagnosis","Prescriptions: name | dosage | days","Follow-up"
    };
    GtkListStore *model=ui_table(ctx,box,columns,G_N_ELEMENTS(columns));
    for(unsigned i=0;i<ctx->store->nm;i++) {
        Medical *m=&ctx->store->medical[i];
        const char *date="";
        for(unsigned j=0;j<ctx->store->na;j++)if(!strcmp(m->appointment,ctx->store->appointments[j].id))date=ctx->store->appointments[j].date;
        const char *row[]= {
            m->id,m->patient,m->appointment,date,m->symptoms,m->diagnosis,m->prescriptions,m->followup
        };
        ui_row(model,row,"#183b46",PANGO_WEIGHT_NORMAL);
    }
    GtkTreeModel *filter=gtk_tree_model_filter_new(GTK_TREE_MODEL(model),NULL);
    gtk_tree_model_filter_set_visible_func(GTK_TREE_MODEL_FILTER(filter),visible,filter,NULL);
    gtk_tree_view_set_model(GTK_TREE_VIEW(ctx->table),filter);
    g_signal_connect(entry,"changed",G_CALLBACK(history_filter),filter);
    g_object_unref(filter);
}
