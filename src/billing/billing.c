#include "billing.h"
#include "insurance.h"
#include "../utils/validation.h"
#include "../history/history.h"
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
    history_add(s,b->patient,"","Mark bill paid");
    return true;
}
char *bill_text(const Bill *b) {
    return g_strdup_printf("HOSPITAL PATIENT MANAGEMENT SYSTEM\nBill %s | Patient %s\n\nConsultations: RWF %.2f\nWard charges: RWF %.2f\nMedicines: RWF %.2f\nLaboratory: RWF %.2f\nTotal: RWF %.2f\nInsurance (%s): RWF %.2f\nDiscount: %.2f%% (%s)\nPatient payable: RWF %.2f\nStatus: %s\n",b->id,b->patient,b->consultation,b->bed,b->medicine,b->laboratory,bill_total(b),insurance_names[b->insurance],b->coverage,b->discount,*b->reason?b->reason:"None",bill_payable(b),b->paid?"Paid":"Unpaid");
}
