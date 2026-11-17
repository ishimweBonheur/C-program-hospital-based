#include "admission_view.h"
#include "../utils/dialogs.h"
#include "../utils/validation.h"
#include "../utils/date_utils.h"
#include "admission_form.h"
#include "discharge_form.h"
void admissions_page(AppContext *ctx,GtkWidget *box) {
    Store *s=ctx->store;
    GtkWidget *bar=ui_toolbar(box);
    ui_button(bar,"Admit patient",admission_form_show,ctx);
    ui_button(bar,"Discharge patient",discharge_form_show,ctx);
    const char *columns[]= {
        "ID","Patient","Ward","Bed","Admission","Discharge","Days stayed"
    };
    GtkListStore *model=ui_table(ctx,box,columns,G_N_ELEMENTS(columns));
    for(unsigned i=0;i<s->ni;i++) {
        Admission *a=&s->admissions[i];
        char bed[16],days[16];
        g_snprintf(bed,sizeof bed,"%d",a->bed);
        g_snprintf(days,sizeof days,"%d",a->days);
        const char *row[]= {
            a->id,a->patient,ward_names[a->ward],bed,a->admitted,*a->discharged?a->discharged:"Admitted",*a->discharged?days:"In progress"
        };
        ui_row(model,row,*a->discharged?"#183b46":"#c0392b",PANGO_WEIGHT_NORMAL);
    }
}
