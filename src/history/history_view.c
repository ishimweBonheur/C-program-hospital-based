#include "history_view.h"
#include "../utils/dialogs.h"
#include <string.h>
static gboolean visible(GtkTreeModel *model,GtkTreeIter *iter,gpointer data) {
    GtkWidget **fields=data;
    char *values[3];
    gtk_tree_model_get(model,iter,0,&values[0],1,&values[1],2,&values[2],-1);
    gboolean result=TRUE;
    for(int i=0;i<3;i++) {
        const char *query=gtk_entry_get_text(GTK_ENTRY(fields[i]));
        if(*query&&(i==0?strncmp(values[i],query,strlen(query)):strcmp(values[i],query)))result=FALSE;
        g_free(values[i]);
    }
    return result;
}
static void filter_changed(GtkEditable *entry,gpointer data) {
    (void)entry;
    gtk_tree_model_filter_refilter(GTK_TREE_MODEL_FILTER(data));
}
void history_page(AppContext *ctx,GtkWidget *box) {
    GtkWidget *bar=ui_toolbar(box);
    GtkWidget **fields=g_new(GtkWidget *,3);
    const char *labels[]= {
        "Date YYYY-MM-DD","Exact patient ID","Exact doctor ID"
    };
    for(int i=0;i<3;i++) {
        fields[i]=gtk_entry_new();
        gtk_entry_set_placeholder_text(GTK_ENTRY(fields[i]),labels[i]);
        gtk_box_pack_start(GTK_BOX(bar),fields[i],TRUE,TRUE,0);
    }
    const char *columns[]= {
        "Timestamp","Patient","Doctor","Operation"
    };
    GtkListStore *model=ui_table(ctx,box,columns,4);
    for(unsigned i=0;i<ctx->store->nh;i++) {
        History *h=&ctx->store->history[i];
        const char *row[]= {
            h->timestamp,h->patient,h->doctor,h->operation
        };
        ui_row(model,row,"#183b46",PANGO_WEIGHT_NORMAL);
    }
    GtkTreeModel *filter=gtk_tree_model_filter_new(GTK_TREE_MODEL(model),NULL);
    gtk_tree_model_filter_set_visible_func(GTK_TREE_MODEL_FILTER(filter),visible,fields,g_free);
    gtk_tree_view_set_model(GTK_TREE_VIEW(ctx->table),filter);
    for(int i=0;i<3;i++)g_signal_connect(fields[i],"changed",G_CALLBACK(filter_changed),filter);
    g_object_unref(filter);
}
