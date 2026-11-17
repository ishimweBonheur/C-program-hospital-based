#include "appointment_table.h"
#include "../utils/dialogs.h"
#include "../utils/validation.h"
#include "../utils/date_utils.h"
#include "appointment_form.h"
void appointments_page(AppContext *ctx,GtkWidget *box) {
    Store *s=ctx->store;
    GtkWidget *bar=ui_toolbar(box);
    ui_button(bar,"Schedule",appointment_form_show,ctx);
    ui_button(bar,"Cancel",appointment_cancel_show,ctx);
    ui_button(bar,"Complete",appointment_complete_show,ctx);
    const char *columns[]= {
        "ID","Patient","Doctor","Date","Time","Status"
    };
    GtkListStore *model=ui_table(ctx,box,columns,G_N_ELEMENTS(columns));
    for(unsigned i=0;i<s->na;i++) {
        Appointment *a=&s->appointments[i];
        char hour[16];
        g_snprintf(hour,sizeof hour,"%02d:00",a->hour);
        const char *row[]= {
            a->id,a->patient,a->doctor,a->date,hour,appointment_status_names[a->status]
        };
        ui_row(model,row,"#183b46",PANGO_WEIGHT_NORMAL);
    }
}
