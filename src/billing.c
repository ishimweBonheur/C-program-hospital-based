#include "hospital.h"
#include "utils.h"
#include "app.h"

/* billing */
#include <string.h>
#include <stdio.h>
#include <math.h>
static double cents(double n) {
    return round(n*100.0)/100.0;
}
double bill_total(const Bill *b) {
    return b->consultation+b->bed+b->medicine+b->laboratory;
}
double bill_payable(const Bill *b) {
    return cents((bill_total(b)-b->coverage)*(1.0-b->discount/100.0));
}
bool bill_generate(Store *s,const char *id,double medicine,double laboratory,char *e) {
    Patient *p=patient_find(s,id);
    if(!p) return fail(e,"Patient not found.");
    if(p->status==ADMITTED) return fail(e,"Discharge patient before final billing.");
    if(!isfinite(medicine)||!isfinite(laboratory)||medicine<0||laboratory<0||medicine>1e12||laboratory>1e12) return fail(e,"Charges must be finite, nonnegative amounts.");
    if(s->nb==MAX_RECORDS) return fail(e,"Bill capacity reached.");
    Bill b= {
        0
    };
    g_strlcpy(b.patient,id,TEXT);
    b.medicine=cents(medicine);
    b.laboratory=cents(laboratory);
    b.insurance=p->insurance;
    for(unsigned i=0;i<s->na;i++) {
        Appointment *a=&s->appointments[i];
        if(!a->billed&&a->status==COMPLETED&&!strcmp(a->patient,id)) b.consultation+=a->fee;
    }
    for(unsigned i=0;i<s->ni;i++) {
        Admission *a=&s->admissions[i];
        if(!a->billed&&*a->discharged&&!strcmp(a->patient,id)) b.bed+=a->days*ward_rates[a->ward];
    }
    if(bill_total(&b)<=0) return fail(e,"No unbilled charges. Completed visits and discharged stays are billed once.");
    if(!history_room(s,e)) return false;
    b.coverage=cents(bill_total(&b)*insurance_fraction(p->insurance));
    snprintf(b.id,TEXT,"BILL%04u",s->nb+1);
    s->bills[s->nb++]=b;
    for(unsigned i=0;i<s->na;i++) if(s->appointments[i].status==COMPLETED&&!strcmp(s->appointments[i].patient,id)) s->appointments[i].billed=1;
    for(unsigned i=0;i<s->ni;i++) if(*s->admissions[i].discharged&&!strcmp(s->admissions[i].patient,id)) s->admissions[i].billed=1;
    history_add(s,id,"","Generate unpaid bill");
    return true;
}
bool bill_pay(Store *s,const char *id,char *e) {
    Bill *b=bill_find(s,id);
    if(!b) return fail(e,"Bill not found.");
    if(b->paid) return fail(e,"Bill is already paid.");
    if(!history_room(s,e)) return false;
    b->paid=1;
    char operation[LONG_TEXT];
    g_snprintf(operation,sizeof operation,"Mark bill paid: %s",b->id);
    history_add(s,b->patient,"",operation);
    return true;
}
char *bill_text(const Bill *b) {
    return g_strdup_printf("HOSPITAL PATIENT MANAGEMENT SYSTEM\nBill %s | Patient %s\n\nConsultations: RWF %.2f\nWard charges: RWF %.2f\nMedicines: RWF %.2f\nLaboratory: RWF %.2f\nTotal: RWF %.2f\nInsurance (%s): RWF %.2f\nDiscount: %.2f%% (%s)\nPatient payable: RWF %.2f\nStatus: %s\n",b->id,b->patient,b->consultation,b->bed,b->medicine,b->laboratory,bill_total(b),insurance_names[b->insurance],b->coverage,b->discount,*b->reason?b->reason:"None",bill_payable(b),b->paid?"Paid":"Unpaid");
}

/* insurance */
double insurance_fraction(int type) {
    return type==1 ? 0.5 : type==2 ? 0.8 : 0.0;
}

/* discounts */
#include <math.h>
#include <string.h>
bool bill_discount(Store *s,const char *id,double pct,const char *reason,char *e) {
    Bill *b=bill_find(s,id);
    if(!b) return fail(e,"Bill not found.");
    if(b->paid) return fail(e,"Cannot discount a paid bill.");
    if(!isfinite(pct)||pct<5||pct>20) return fail(e,"Discount must be between 5 and 20 percent. Bill unchanged.");
    if(strcmp(reason,"Staff")&&strcmp(reason,"Charity")&&strcmp(reason,"Senior citizen")) return fail(e,"Choose Staff, Charity or Senior citizen.");
    if(!history_room(s,e)) return false;
    b->discount=pct;
    g_strlcpy(b->reason,reason,TEXT);
    history_add(s,b->patient,"","Apply discount (replaces previous discount)");
    return true;
}

/* billing view */
#include <string.h>
void bill_form_show(AppContext *ctx) {
    char *selected=ui_selected(ctx);
    char today[11];
    date_today(today);
    const Field fields[]= {
        {
            "Patient ID",NULL,"",127
        },  {
            "Medicine charges (RWF)",NULL,"0",32
        },  {
            "Laboratory charges (RWF)",NULL,"0",32
        }
    };
    char **v=dialog_form(ctx,"Generate bill",fields,G_N_ELEMENTS(fields));
    g_free(selected);
    if(!v)return;
    char e[LONG_TEXT]="";
    Store *backup=g_memdup2(ctx->store,sizeof(Store));
    bool ok=false;
    double medicine,laboratory;
    if(!amount_parse(v[1],&medicine)||!amount_parse(v[2],&laboratory))fail(e,"Enter nonnegative numeric charges.");
    else ok=bill_generate(ctx->store,v[0],medicine,laboratory,e);
    g_strfreev(v);
    if(ui_commit(ctx,backup,ok,e,"Bill generated and saved as Unpaid.")) {
        char *text=bill_text(&ctx->store->bills[ctx->store->nb-1]);
        dialog_text(ctx,"Itemized bill",text);
        g_free(text);
    }
}
void bill_pay_show(AppContext *ctx) {
    char *selected=ui_selected(ctx);
    char today[11];
    date_today(today);
    const Field fields[]= {
        {
            "Bill ID",NULL,selected,127
        }
    };
    char **v=dialog_form(ctx,"Mark bill paid",fields,G_N_ELEMENTS(fields));
    g_free(selected);
    if(!v)return;
    char e[LONG_TEXT]="";
    Store *backup=g_memdup2(ctx->store,sizeof(Store));
    bool ok=false;
    ok=bill_pay(ctx->store,v[0],e);
    g_strfreev(v);
    ui_commit(ctx,backup,ok,e,"Bill marked Paid.");
}
void bill_discount_show(AppContext *ctx) {
    char *selected=ui_selected(ctx);
    char today[11];
    date_today(today);
    const Field fields[]= {
        {
            "Bill ID",NULL,selected,127
        },  {
            "Discount percentage (5-20)",NULL,"5",16
        },  {
            "Reason","Staff|Charity|Senior citizen",NULL,0
        }
    };
    char **v=dialog_form(ctx,"Apply discount",fields,G_N_ELEMENTS(fields));
    g_free(selected);
    if(!v)return;
    char e[LONG_TEXT]="";
    Store *backup=g_memdup2(ctx->store,sizeof(Store));
    bool ok=false;
    double pct;
    if(!amount_parse(v[1],&pct))fail(e,"Enter a numeric discount from 5 to 20.");
    else ok=bill_discount(ctx->store,v[0],pct,v[2],e);
    char *bill_id=g_strdup(v[0]);
    g_strfreev(v);
    if(ui_commit(ctx,backup,ok,e,"Discount saved.")) {
        char *text=bill_text(bill_find(ctx->store,bill_id));
        dialog_text(ctx,"Discounted bill",text);
        g_free(text);
    }
    g_free(bill_id);
}
void bill_open_show(AppContext *ctx) {
    char *id=ui_selected(ctx);
    Bill *b=bill_find(ctx->store,id);
    g_free(id);
    if(!b) {
        dialog_message(ctx,true,"Select a bill in the table.");
        return;
    }
    char *text=bill_text(b);
    dialog_text(ctx,"Itemized bill",text);
    g_free(text);
}
void bill_export_show(AppContext *ctx) {
    char *id=ui_selected(ctx);
    Bill *b=bill_find(ctx->store,id);
    g_free(id);
    if(!b) {
        dialog_message(ctx,true,"Select a bill in the table.");
        return;
    }
    char e[LONG_TEXT],*text=bill_text(b);
    bool ok=storage_export("exports/bills",b->id,text,e);
    g_free(text);
    dialog_message(ctx,!ok,ok?"Bill exported to exports/bills/.":e);
}

/* billing table */
void billing_page(AppContext *ctx,GtkWidget *box) {
    Store *s=ctx->store;
    GtkWidget *bar=ui_toolbar(box);
    ui_button(bar,"Generate bill",bill_form_show,ctx);
    ui_button(bar,"Itemized bill",bill_open_show,ctx);
    ui_button(bar,"Mark Paid",bill_pay_show,ctx);
    ui_button(bar,"Discount",bill_discount_show,ctx);
    ui_button(bar,"Export",bill_export_show,ctx);
    const char *columns[]= {
        "Bill ID","Patient","Gross (RWF)","Insurance coverage","Discount %","Payable (RWF)","Status"
    };
    GtkListStore *model=ui_table(ctx,box,columns,G_N_ELEMENTS(columns));
    for(unsigned i=0;i<s->nb;i++) {
        Bill *b=&s->bills[i];
        char gross[40],coverage[40],discount[32],payable[40];
        g_snprintf(gross,sizeof gross,"%.2f",bill_total(b));
        g_snprintf(coverage,sizeof coverage,"%.2f",b->coverage);
        g_snprintf(discount,sizeof discount,"%.2f",b->discount);
        g_snprintf(payable,sizeof payable,"%.2f",bill_payable(b));
        const char *row[]= {
            b->id,b->patient,gross,coverage,discount,payable,b->paid?"Paid":"Unpaid"
        };
        ui_row(model,row,b->paid?"#237544":"#183b46",b->paid?PANGO_WEIGHT_NORMAL:PANGO_WEIGHT_BOLD);
    }
}
