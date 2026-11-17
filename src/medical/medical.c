#include "medical.h"
#include "../utils/validation.h"
#include "../utils/date_utils.h"
#include "../history/history.h"
#include <string.h>
#include <stdio.h>
bool medical_add(Store *s,const Medical *m,char *e) {
    Appointment *a=appointment_find(s,m->appointment);
    if(!a||a->status!=COMPLETED) return fail(e,"Select a completed appointment.");
    if(!required(m->diagnosis)||!date_valid(m->followup)||strcmp(m->followup,a->date)<=0) return fail(e,"Diagnosis is required and follow-up must be later than the visit date.");
    for(unsigned i=0;i<s->nm;i++) if(!strcmp(s->medical[i].appointment,a->id)) return fail(e,"This appointment already has a medical record.");
    if(required(m->prescriptions)) {
        char **lines=g_strsplit(m->prescriptions,"\n",-1);
        bool valid=true;
        for(int i=0;lines[i];i++) {
            if(!required(lines[i])) continue;
            char **parts=g_strsplit(lines[i],"|",-1);
            int days=0;
            if(g_strv_length(parts)!=3) valid=false;
            else  {
                for(int j=0;j<3;j++) g_strstrip(parts[j]);
                if(!required(parts[0])||!required(parts[1])||!integer_parse(parts[2],&days)||days<1||days>3650) valid=false;
            }
            g_strfreev(parts);
        }
        g_strfreev(lines);
        if(!valid) return fail(e,"Each medicine needs name | dosage | positive whole days (maximum 3650), one medicine per line.");
    }
    if(s->nm==MAX_RECORDS) return fail(e,"Medical record capacity reached.");
    if(!history_room(s,e)) return false;
    Medical copy=*m;
    snprintf(copy.id,TEXT,"MED%04u",s->nm+1);
    g_strlcpy(copy.patient,a->patient,TEXT);
    s->medical[s->nm++]=copy;
    history_add(s,a->patient,a->doctor,"Record medical visit");
    return true;
}
