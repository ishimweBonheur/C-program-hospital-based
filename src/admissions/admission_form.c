#include "admission_form.h"
#include "admissions.h"
#include "../utils/dialogs.h"
#include "../utils/validation.h"
#include "../utils/date_utils.h"
#include <string.h>
void admission_form_show(AppContext *ctx) {
    char *selected=ui_selected(ctx);
    char today[11];
    date_today(today);
    const Field fields[]= {
        {
            "Patient ID",NULL,"",127
        },  {
            "Ward","General|ICU|Maternity|Paediatric",NULL,0
        },  {
            "Bed (General 1-20, ICU 1-10,\nMaternity / Paediatric 1-15)",NULL,"",10
        },  {
            "Admission date",NULL,today,10
        }
    };
    char **v=dialog_form(ctx,"Admit patient",fields,G_N_ELEMENTS(fields));
    g_free(selected);
    if(!v)return;
    char e[LONG_TEXT]="";
    Store *backup=g_memdup2(ctx->store,sizeof(Store));
    bool ok=false;
    int ward=0,bed;
    for(int i=0;i<4;i++)if(!strcmp(v[1],ward_names[i]))ward=i;
    if(!integer_parse(v[2],&bed))fail(e,"Enter a whole bed number.");
    else ok=admission_add(ctx->store,v[0],ward,bed,v[3],e);
    g_strfreev(v);
    ui_commit(ctx,backup,ok,e,"Patient admitted; bed allocated.");
}
