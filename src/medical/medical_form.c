#include "medical_form.h"
#include "medical.h"
#include "../utils/dialogs.h"
#include "../utils/validation.h"
#include "../utils/date_utils.h"
#include <string.h>
void medical_form_show(AppContext *ctx) {
    char *selected=ui_selected(ctx);
    char today[11];
    date_today(today);
    const Field fields[]= {
        {
            "Completed appointment ID",NULL,"",127
        },  {
            "Symptoms",NULL,"",511
        },  {
            "Diagnosis",NULL,"",127
        },  {
            "Prescriptions (optional)\nOne per line: name | dosage | days","@text","",511
        },  {
            "Follow-up date (YYYY-MM-DD)",NULL,"",10
        }
    };
    char **v=dialog_form(ctx,"Record completed visit",fields,G_N_ELEMENTS(fields));
    g_free(selected);
    if(!v)return;
    char e[LONG_TEXT]="";
    Store *backup=g_memdup2(ctx->store,sizeof(Store));
    bool ok=false;
    Medical m= {
        0
    };
    g_strlcpy(m.appointment,v[0],TEXT);
    g_strlcpy(m.symptoms,v[1],LONG_TEXT);
    g_strlcpy(m.diagnosis,v[2],TEXT);
    g_strlcpy(m.followup,v[4],11);
    if(strlen(v[3])>=LONG_TEXT)fail(e,"Prescriptions exceed 511 bytes.");
    else  {
        g_strlcpy(m.prescriptions,v[3],LONG_TEXT);
        ok=medical_add(ctx->store,&m,e);
    }
    g_strfreev(v);
    ui_commit(ctx,backup,ok,e,"Medical visit saved.");
}
