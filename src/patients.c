#include "hospital.h"
#include "utils.h"
#include "app.h"

/* patients */
#include <string.h>
bool patient_add(Store *s, const Patient *p, char *e) {
    char today[11];
    date_today(today);
    if (s->np == MAX_RECORDS) return fail(e,"Patient capacity reached.");
    if (!identifier(p->id) || !required(p->name) || !date_valid(p->dob) || strcmp(p->dob,today)>0 || !digits(p->phone)) return fail(e,"Use a unique alphanumeric ID, name, valid birth date (YYYY-MM-DD, not future) and digits-only phone.");
    if (p->insurance < 0 || p->insurance > 2 || !required(p->gender) || !required(p->address) || !required(p->blood) || !required(p->emergency)) return fail(e,"Complete gender, address, blood group and emergency contact.");
    for (unsigned i=0;i<s->np;i++) if (!strcmp(s->patients[i].id,p->id)) return fail(e,"Patient ID already used (including removed patients).");
    if (!history_room(s,e)) return false;
    Patient copy = *p;
    copy.status=OUTPATIENT;
    copy.removed=0;
    s->patients[s->np++]=copy;
    history_add(s,p->id,"","Register patient");
    return true;
}
bool patient_remove(Store *s, const char *id, char *e) {
    Patient *p=patient_find(s,id);
    if (!p) return fail(e,"Patient not found.");
    if (p->status==ADMITTED || has_unpaid(s,id)) return fail(e,"Cannot remove an admitted patient or a patient with unpaid bills.");
    for (unsigned i=0;i<s->na;i++) if (!strcmp(s->appointments[i].patient,id) && s->appointments[i].status==SCHEDULED) return fail(e,"Cancel scheduled appointments before removing the patient.");
    if (!history_room(s,e)) return false;
    p->removed=1;
    history_add(s,id,"","Remove patient (clinical and billing history retained)");
    return true;
}

/* patient form */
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

/* patient table */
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
