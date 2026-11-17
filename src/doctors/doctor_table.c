#include "doctor_table.h"
#include "../utils/dialogs.h"
#include "../utils/validation.h"
#include "../utils/date_utils.h"
#include "doctor_form.h"
void doctors_page(AppContext *ctx,GtkWidget *box) {
    Store *s=ctx->store;
    GtkWidget *bar=ui_toolbar(box);
    ui_button(bar,"Add doctor",doctor_form_show,ctx);
    ui_button(bar,"Remove doctor",doctor_remove_show,ctx);
    const char *columns[]= {
        "ID","Name","Specialization","Consultation fee (RWF)","Available days"
    };
    GtkListStore *model=ui_table(ctx,box,columns,G_N_ELEMENTS(columns));
    const char *days[]= {
        "Mon","Tue","Wed","Thu","Fri","Sat","Sun"
    };
    for(unsigned i=0;i<s->nd;i++) {
        Doctor *d=&s->doctors[i];
        if(d->removed)continue;
        char fee[40];
        g_snprintf(fee,sizeof fee,"%.2f",d->fee);
        GString *available=g_string_new("");
        for(int j=0;j<7;j++)if(d->days&(1u<<j))g_string_append_printf(available,"%s ",days[j]);
        const char *row[]= {
            d->id,d->name,specializations[d->specialization],fee,available->str
        };
        ui_row(model,row,"#183b46",PANGO_WEIGHT_NORMAL);
        g_string_free(available,TRUE);
    }
}
