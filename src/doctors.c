#include "hospital.h"
#include "utils.h"
#include "app.h"

/* doctors */
#include <string.h>
#include <math.h>
bool doctor_add(Store *s,const Doctor *d,char *e) {
    if(s->nd==MAX_RECORDS) return fail(e,"Doctor capacity reached.");
    if(!identifier(d->id)||!required(d->name)||!isfinite(d->fee)||d->fee<=0||d->fee>1e12||!d->days||(d->days & ~127u)||d->specialization<0||d->specialization>4) return fail(e,"Enter ID, name, positive fee, specialization and at least one available day.");
    for(unsigned i=0;i<s->nd;i++) if(!strcmp(s->doctors[i].id,d->id)) return fail(e,"Doctor ID already used.");
    if(!history_room(s,e)) return false;
    Doctor copy=*d;
    copy.removed=0;
    copy.fee=round(copy.fee*100.0)/100.0;
    if(copy.fee<=0) return fail(e,"Fee must be at least 0.01 RWF.");
    s->doctors[s->nd++]=copy;
    history_add(s,"",d->id,"Add doctor");
    return true;
}
bool doctor_remove(Store *s,const char *id,char *e) {
    Doctor *d=doctor_find(s,id);
    if(!d) return fail(e,"Doctor not found.");
    for(unsigned i=0;i<s->na;i++) if(!strcmp(s->appointments[i].doctor,id)&&s->appointments[i].status==SCHEDULED) return fail(e,"Cancel the doctor's scheduled appointments first.");
    if(!history_room(s,e)) return false;
    d->removed=1;
    history_add(s,"",id,"Remove doctor (historical records retained)");
    return true;
}

/* doctor form */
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

/* doctor table */
void doctors_page(AppContext *ctx,GtkWidget *box) {
    Store *s=ctx->store;
    GtkWidget *bar=ui_toolbar(box);
    ui_button(bar,"Add doctor",doctor_form_show,ctx);
    ui_button(bar,"Remove doctor",doctor_remove_show,ctx);
    const char *columns[]= {
        "ID","Name","Specialization","Consultation fee (RWF)","Available days"
    };
    GtkListStore *model=ui_table(ctx,box,columns,G_N_ELEMENTS(columns));
    const char *days[]= {
        "Mon","Tue","Wed","Thu","Fri","Sat","Sun"
    };
    for(unsigned i=0;i<s->nd;i++) {
        Doctor *d=&s->doctors[i];
        if(d->removed)continue;
        char fee[40];
        g_snprintf(fee,sizeof fee,"%.2f",d->fee);
        GString *available=g_string_new("");
        for(int j=0;j<7;j++)if(d->days&(1u<<j))g_string_append_printf(available,"%s ",days[j]);
        const char *row[]= {
            d->id,d->name,specializations[d->specialization],fee,available->str
        };
        ui_row(model,row,"#183b46",PANGO_WEIGHT_NORMAL);
        g_string_free(available,TRUE);
    }
}
