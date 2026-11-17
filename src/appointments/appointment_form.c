#include "appointment_form.h"
#include "appointments.h"
#include "../utils/dialogs.h"
#include "../utils/validation.h"
#include "../utils/date_utils.h"
#include <string.h>
void appointment_form_show(AppContext *ctx) {
    char *selected=ui_selected(ctx);
    char today[11];
    date_today(today);
    const Field fields[]= {
        {
            "Patient ID",NULL,"",127
        },  {
            "Doctor ID",NULL,"",127
        },  {
            "Date (YYYY-MM-DD)",NULL,today,10
        },  {
            "Hourly slot","08:00|09:00|10:00|11:00|12:00|13:00|14:00|15:00|16:00|17:00",NULL,0
        }
    };
    char **v=dialog_form(ctx,"Schedule appointment",fields,G_N_ELEMENTS(fields));
    g_free(selected);
    if(!v)return;
    char e[LONG_TEXT]="";
    Store *backup=g_memdup2(ctx->store,sizeof(Store));
    bool ok=false;
    ok=appointment_add(ctx->store,v[0],v[1],v[2],(int)g_ascii_strtoll(v[3],NULL,10),e);
    g_strfreev(v);
    ui_commit(ctx,backup,ok,e,"Appointment scheduled. The table shows its generated ID.");
}
void appointment_cancel_show(AppContext *ctx) {
    char *selected=ui_selected(ctx);
    char today[11];
    date_today(today);
    const Field fields[]= {
        {
            "Appointment ID",NULL,selected,127
        }
    };
    char **v=dialog_form(ctx,"Cancel appointment",fields,G_N_ELEMENTS(fields));
    g_free(selected);
    if(!v)return;
    char e[LONG_TEXT]="";
    Store *backup=g_memdup2(ctx->store,sizeof(Store));
    bool ok=false;
    ok=appointment_status(ctx->store,v[0],CANCELLED,e);
    g_strfreev(v);
    ui_commit(ctx,backup,ok,e,"Appointment cancelled.");
}
void appointment_complete_show(AppContext *ctx) {
    char *selected=ui_selected(ctx);
    char today[11];
    date_today(today);
    const Field fields[]= {
        {
            "Appointment ID",NULL,selected,127
        }
    };
    char **v=dialog_form(ctx,"Complete appointment",fields,G_N_ELEMENTS(fields));
    g_free(selected);
    if(!v)return;
    char e[LONG_TEXT]="";
    Store *backup=g_memdup2(ctx->store,sizeof(Store));
    bool ok=false;
    ok=appointment_status(ctx->store,v[0],COMPLETED,e);
    g_strfreev(v);
    ui_commit(ctx,backup,ok,e,"Appointment completed.");
}
