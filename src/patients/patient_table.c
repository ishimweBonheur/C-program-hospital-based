#include "patient_table.h"
#include "../utils/dialogs.h"
#include "../utils/validation.h"
#include "../utils/date_utils.h"
#include "patient_form.h"
void patients_page(AppContext *ctx,GtkWidget *box) {
    Store *s=ctx->store;
    GtkWidget *bar=ui_toolbar(box);
    ui_button(bar,"Add patient",patient_form_show,ctx);
    ui_button(bar,"Remove patient",patient_remove_show,ctx);
    const char *columns[]= {
        "ID","Name","Age","DOB","Gender","Phone","Address","Blood group","Allergies","Emergency contact","Insurance","Status"
    };
    GtkListStore *model=ui_table(ctx,box,columns,G_N_ELEMENTS(columns));
    for(unsigned i=0;i<s->np;i++) {
        Patient *p=&s->patients[i];
        if(p->removed)continue;
        char age[16];
        g_snprintf(age,sizeof age,"%d",date_age(p->dob));
        const char *row[]= {
            p->id,p->name,age,p->dob,p->gender,p->phone,p->address,p->blood,*p->allergies?p->allergies:"None",p->emergency,insurance_names[p->insurance],patient_status_names[p->status]
        };
        ui_row(model,row,p->status==ADMITTED?"#c0392b":*p->allergies?"#b66a00":"#183b46",has_unpaid(s,p->id)?PANGO_WEIGHT_BOLD:PANGO_WEIGHT_NORMAL);
    }
}
