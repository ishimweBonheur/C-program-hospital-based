#include "doctor_form.h"
#include "doctors.h"
#include "../utils/dialogs.h"
#include "../utils/validation.h"
#include "../utils/date_utils.h"
#include <string.h>
void doctor_form_show(AppContext *ctx) {
    char *selected=ui_selected(ctx);
    char today[11];
    date_today(today);
    const Field fields[]= {
        {
            "Doctor ID",NULL,"",127
        },  {
            "Name",NULL,"",127
        },  {
            "Specialization","General|Paediatrics|Surgery|Cardiology|Dermatology",NULL,0
        },  {
            "Consultation fee (RWF)",NULL,"",32
        },  {
            "Available days","@days",NULL,0
        }
    };
    char **v=dialog_form(ctx,"Add doctor",fields,G_N_ELEMENTS(fields));
    g_free(selected);
    if(!v)return;
    char e[LONG_TEXT]="";
    Store *backup=g_memdup2(ctx->store,sizeof(Store));
    bool ok=false;
    Doctor d= {
        0
    };
    g_strlcpy(d.id,v[0],TEXT);
    g_strlcpy(d.name,v[1],TEXT);
    for(int i=0;i<5;i++)if(!strcmp(v[2],specializations[i]))d.specialization=i;
    d.days=(unsigned)g_ascii_strtoull(v[4],NULL,10);
    if(!amount_parse(v[3],&d.fee))fail(e,"Enter a valid fee.");
    else ok=doctor_add(ctx->store,&d,e);
    g_strfreev(v);
    ui_commit(ctx,backup,ok,e,"Doctor saved.");
}
void doctor_remove_show(AppContext *ctx) {
    char *selected=ui_selected(ctx);
    char today[11];
    date_today(today);
    const Field fields[]= {
        {
            "Doctor ID",NULL,selected,127
        }
    };
    char **v=dialog_form(ctx,"Remove doctor",fields,G_N_ELEMENTS(fields));
    g_free(selected);
    if(!v)return;
    char e[LONG_TEXT]="";
    Store *backup=g_memdup2(ctx->store,sizeof(Store));
    bool ok=false;
    if(dialog_confirm(ctx,"Remove this doctor? Historical records will be retained."))ok=doctor_remove(ctx->store,v[0],e);
    else  {
        g_free(backup);
        g_strfreev(v);
        return;
    }
    g_strfreev(v);
    ui_commit(ctx,backup,ok,e,"Doctor removed.");
}
