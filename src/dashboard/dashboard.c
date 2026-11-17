#include "dashboard.h"
#include "../utils/date_utils.h"
#include "../billing/billing.h"
#include <string.h>
void dashboard_page(AppContext *ctx,GtkWidget *box) {
    Store *s=ctx->store;
    unsigned patients=0,admitted=0,appointments=0;
    double revenue=0;
    char today[11];
    date_today(today);
    for(unsigned i=0;i<s->np;i++)if(!s->patients[i].removed) {
        patients++;
        if(s->patients[i].status==ADMITTED)admitted++;
    }
    for(unsigned i=0;i<s->na;i++)if(!strcmp(s->appointments[i].date,today)&&s->appointments[i].status!=CANCELLED)appointments++;
    for(unsigned i=0;i<s->nb;i++)if(s->bills[i].paid)revenue+=bill_payable(&s->bills[i]);
    char *labels[]= {
        g_strdup_printf("Total Patients\n%u",patients),g_strdup_printf("Admitted Patients\n%u",admitted),g_strdup_printf("Appointments Today\n%u",appointments),g_strdup_printf("Total Revenue\nRWF %.2f",revenue)
    };
    GtkWidget *cards=gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(cards),20);
    gtk_grid_set_column_spacing(GTK_GRID(cards),20);
    for(int i=0;i<4;i++) {
        GtkWidget *card=gtk_label_new(labels[i]);
        gtk_widget_set_size_request(card,190,110);
        gtk_widget_set_hexpand(card,TRUE);
        gtk_style_context_add_class(gtk_widget_get_style_context(card),"stat-card");
        gtk_grid_attach(GTK_GRID(cards),card,i%2,i/2,1,1);
        g_free(labels[i]);
    }
    gtk_box_pack_start(GTK_BOX(box),cards,FALSE,FALSE,10);
    GtkWidget *help=gtk_label_new("Register patients and doctors to begin. Select a table row before applying actions.\nDates use YYYY-MM-DD. Changes are saved immediately. All amounts are in RWF.");
    gtk_label_set_line_wrap(GTK_LABEL(help),TRUE);
    gtk_widget_set_halign(help,GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(box),help,FALSE,FALSE,10);
}
