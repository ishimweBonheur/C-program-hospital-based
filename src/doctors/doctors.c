#include "doctors.h"
#include "../utils/validation.h"
#include "../history/history.h"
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
