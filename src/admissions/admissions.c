#include "admissions.h"
#include "../utils/validation.h"
#include "../utils/date_utils.h"
#include "../history/history.h"
#include <string.h>
#include <stdio.h>
const char *const ward_names[4]= {
    "General","ICU","Maternity","Paediatric"
};
const int ward_capacity[4]= {
    20,10,15,15
};
const double ward_rates[4]= {
    20000,80000,35000,25000
};
const char *const insurance_names[3]= {
    "None","Public","Private"
};
const char *const patient_status_names[3]= {
    "Outpatient","Admitted","Discharged"
};
const char *const appointment_status_names[3]= {
    "Scheduled","Cancelled","Completed"
};
const char *const specializations[5]= {
    "General","Paediatrics","Surgery","Cardiology","Dermatology"
};
bool admission_add(Store *s,const char *id,int ward,int bed,const char *date,char *e) {
    Patient *p=patient_find(s,id);
    char today[11];
    date_today(today);
    if(!p) return fail(e,"Patient not found.");
    if(p->status==ADMITTED) return fail(e,"Patient is already admitted.");
    if(ward<0||ward>=WARD_COUNT||bed<1||bed>ward_capacity[ward]) return fail(e,"Bed number must be within the selected ward's capacity.");
    if(!date_valid(date)||strcmp(date,today)>0||strcmp(date,p->dob)<0) return fail(e,"Admission date must be between birth date and today.");
    for(unsigned i=0;i<s->ni;i++) {
        Admission *a=&s->admissions[i];
        if(!*a->discharged&&a->ward==ward&&a->bed==bed) return fail(e,"Bed is occupied.");
        if(!strcmp(a->patient,id)&&*a->discharged&&strcmp(date,a->discharged)<0) return fail(e,"Admission cannot precede the previous discharge.");
    }
    if(s->ni==MAX_RECORDS) return fail(e,"Admission capacity reached.");
    if(!history_room(s,e)) return false;
    Admission *a=&s->admissions[s->ni++];
    memset(a,0,sizeof *a);
    snprintf(a->id,TEXT,"ADM%04u",s->ni);
    g_strlcpy(a->patient,id,TEXT);
    g_strlcpy(a->admitted,date,11);
    a->ward=ward;
    a->bed=bed;
    p->status=ADMITTED;
    history_add(s,id,"","Admit patient");
    return true;
}
bool admission_discharge(Store *s,const char *id,const char *date,char *e) {
    Patient *p=patient_find(s,id);
    char today[11];
    date_today(today);
    if(!p||p->status!=ADMITTED) return fail(e,"Patient is not admitted.");
    for(unsigned i=0;i<s->ni;i++) {
        Admission *a=&s->admissions[i];
        if(strcmp(a->patient,id)||*a->discharged) continue;
        if(!date_valid(date)||strcmp(date,today)>0||strcmp(date,a->admitted)<0) return fail(e,"Discharge date must be between admission date and today.");
        if(!history_room(s,e)) return false;
        g_strlcpy(a->discharged,date,11);
        a->days=date_days(a->admitted,date);
        p->status=DISCHARGED;
        history_add(s,id,"","Discharge patient; bed released");
        return true;
    }
    return fail(e,"Active admission record not found.");
}
