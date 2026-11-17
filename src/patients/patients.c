#include "patients.h"
#include "../utils/validation.h"
#include "../utils/date_utils.h"
#include "../history/history.h"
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
