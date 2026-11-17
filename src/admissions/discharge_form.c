#include "discharge_form.h"
#include "admissions.h"
#include "../utils/dialogs.h"
#include "../utils/validation.h"
#include "../utils/date_utils.h"
#include <string.h>
void discharge_form_show(AppContext *ctx) {
    char *selected=ui_selected(ctx);
    char today[11];
    date_today(today);
    const Field fields[]= {
        {
            "Patient ID",NULL,"",127
        },  {
            "Discharge date",NULL,today,10
        }
    };
    char **v=dialog_form(ctx,"Discharge patient",fields,G_N_ELEMENTS(fields));
    g_free(selected);
    if(!v)return;
    char e[LONG_TEXT]="";
    Store *backup=g_memdup2(ctx->store,sizeof(Store));
    bool ok=false;
    ok=admission_discharge(ctx->store,v[0],v[1],e);
    g_strfreev(v);
    ui_commit(ctx,backup,ok,e,"Patient discharged; bed released. Days stayed are shown in the table.");
}
