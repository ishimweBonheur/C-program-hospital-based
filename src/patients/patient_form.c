#include "patient_form.h"
#include "patients.h"
#include "../utils/dialogs.h"
#include "../utils/validation.h"
#include "../utils/date_utils.h"
#include <string.h>
void patient_form_show(AppContext *ctx) {
    char *selected=ui_selected(ctx);
    char today[11];
    date_today(today);
    const Field fields[]= {
        {
            "Patient ID",NULL,"",127
        },  {
            "Full name",NULL,"",127
        },  {
            "Date of birth (YYYY-MM-DD)",NULL,"",10
        },  {
            "Gender","Female|Male|Other",NULL,0
        },  {
            "Phone (digits only)",NULL,"",127
        },  {
            "Address",NULL,"",511
        },  {
            "Blood group","A+|A-|B+|B-|AB+|AB-|O+|O-|Unknown",NULL,0
        },  {
            "Known allergies (optional)",NULL,"",511
        },  {
            "Emergency contact",NULL,"",127
        },  {
            "Insurance","None|Public|Private",NULL,0
        }
    };
    char **v=dialog_form(ctx,"Register patient",fields,G_N_ELEMENTS(fields));
    g_free(selected);
    if(!v)return;
    char e[LONG_TEXT]="";
    Store *backup=g_memdup2(ctx->store,sizeof(Store));
    bool ok=false;
    Patient p= {
        0
    };
    g_strlcpy(p.id,v[0],TEXT);
    g_strlcpy(p.name,v[1],TEXT);
    g_strlcpy(p.dob,v[2],11);
    g_strlcpy(p.gender,v[3],TEXT);
    g_strlcpy(p.phone,v[4],TEXT);
    g_strlcpy(p.address,v[5],LONG_TEXT);
    g_strlcpy(p.blood,v[6],TEXT);
    g_strlcpy(p.allergies,v[7],LONG_TEXT);
    g_strlcpy(p.emergency,v[8],TEXT);
    p.insurance=!strcmp(v[9],"Public")?1:!strcmp(v[9],"Private")?2:0;
    ok=patient_add(ctx->store,&p,e);
    g_strfreev(v);
    ui_commit(ctx,backup,ok,e,"Patient registered and saved.");
}
void patient_remove_show(AppContext *ctx) {
    char *selected=ui_selected(ctx);
    char today[11];
    date_today(today);
    const Field fields[]= {
        {
            "Patient ID",NULL,selected,127
        }
    };
    char **v=dialog_form(ctx,"Remove patient",fields,G_N_ELEMENTS(fields));
    g_free(selected);
    if(!v)return;
    char e[LONG_TEXT]="";
    Store *backup=g_memdup2(ctx->store,sizeof(Store));
    bool ok=false;
    if(dialog_confirm(ctx,"Remove this patient? Clinical and financial records will be retained.")) ok=patient_remove(ctx->store,v[0],e);
    else  {
        g_free(backup);
        g_strfreev(v);
        return;
    }
    g_strfreev(v);
    ui_commit(ctx,backup,ok,e,"Patient removed.");
}
