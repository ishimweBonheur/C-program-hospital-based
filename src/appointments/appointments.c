#include "appointments.h"
#include "../utils/validation.h"
#include "../utils/date_utils.h"
#include "../history/history.h"
#include <string.h>
#include <stdio.h>
bool appointment_add(Store *s,const char *p,const char *d,const char *date,int hour,char *e) {
    Doctor *doctor=doctor_find(s,d);
    char today[11];
    date_today(today);
    if(!patient_find(s,p)||!doctor) return fail(e,"Patient or doctor not found.");
    if(strcmp(date,patient_find(s,p)->dob)<0) return fail(e,"Appointment cannot precede the patient's birth date.");
    if(!date_valid(date)||strcmp(date,today)<0||hour<8||hour>17) return fail(e,"Choose today or a future date and an hourly slot from 08:00 to 17:00.");
    if(!(doctor->days & (1u << date_weekday(date)))) return fail(e,"Doctor is not available on that weekday.");
    for(unsigned i=0;i<s->na;i++) {
        Appointment *a=&s->appointments[i];
        if(a->status!=CANCELLED&&!strcmp(a->date,date)&&a->hour==hour&&(!strcmp(a->doctor,d)||!strcmp(a->patient,p))) return fail(e,"Doctor or patient already booked in this slot.");
    }
    if(s->na==MAX_RECORDS) return fail(e,"Appointment capacity reached.");
    if(!history_room(s,e)) return false;
    Appointment *a=&s->appointments[s->na++];
    memset(a,0,sizeof *a);
    snprintf(a->id,TEXT,"APT%04u",s->na);
    g_strlcpy(a->patient,p,TEXT);
    g_strlcpy(a->doctor,d,TEXT);
    g_strlcpy(a->date,date,11);
    a->hour=hour;
    a->status=SCHEDULED;
    a->fee=doctor->fee;
    history_add(s,p,d,"Schedule appointment");
    return true;
}
bool appointment_status(Store *s,const char *id,int status,char *e) {
    Appointment *a=appointment_find(s,id);
    if(!a) return fail(e,"Appointment not found.");
    if(a->status!=SCHEDULED||(status!=CANCELLED&&status!=COMPLETED)) return fail(e,"Only a scheduled appointment can be cancelled or completed.");
    char today[11];
    date_today(today);
    if(status==COMPLETED&&strcmp(a->date,today)>0) return fail(e,"A future appointment cannot be completed.");
    if(!history_room(s,e)) return false;
    a->status=status;
    history_add(s,a->patient,a->doctor,status==COMPLETED?"Complete appointment":"Cancel appointment");
    return true;
}
