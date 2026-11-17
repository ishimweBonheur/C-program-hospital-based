#include "reports.h"
#include "../billing/billing.h"
#include "../utils/date_utils.h"
#include <glib.h>
#include <string.h>
char *report_generate(const Store *s) {
    unsigned total=0,status[3]= {
        0
    },today_count=0,month=0,occupied[4]= {
        0
    };
    double revenue=0,outstanding=0,coverage=0;
    char today[11];
    date_today(today);
    for(unsigned i=0;i<s->np;i++) if(!s->patients[i].removed) {
        total++;
        status[s->patients[i].status]++;
    }
    for(unsigned i=0;i<s->na;i++) if(s->appointments[i].status!=CANCELLED) {
        if(!strcmp(s->appointments[i].date,today)) today_count++;
        if(!strncmp(s->appointments[i].date,today,7)) month++;
    }
    for(unsigned i=0;i<s->ni;i++) if(!*s->admissions[i].discharged) occupied[s->admissions[i].ward]++;
    for(unsigned i=0;i<s->nb;i++) {
        const Bill *b=&s->bills[i];
        if(b->paid) revenue+=bill_payable(b);
        else outstanding+=bill_payable(b);
        coverage+=b->coverage;
    }
    GString *r=g_string_new("HOSPITAL SUMMARY REPORT\n");
    g_string_append_printf(r,"As of %s | Amounts in RWF\n\nPatients: %u\nOutpatients: %u\nAdmitted: %u\nDischarged: %u\n\nAppointments today: %u\nAppointments this month: %u\n(Cancelled appointments excluded.)\n\n",today,total,status[0],status[1],status[2],today_count,month);
    unsigned busiest=0;
    const char *busiest_name="None";
    g_string_append(r,"APPOINTMENTS PER DOCTOR (all dates)\n");
    for(unsigned i=0;i<s->nd;i++) {
        unsigned n=0;
        for(unsigned j=0;j<s->na;j++) if(s->appointments[j].status!=CANCELLED&&!strcmp(s->appointments[j].doctor,s->doctors[i].id)) n++;
        g_string_append_printf(r,"%s - %s%s: %u\n",s->doctors[i].id,s->doctors[i].name,s->doctors[i].removed?" (removed)":"",n);
        if(n>busiest) {
            busiest=n;
            busiest_name=s->doctors[i].name;
        }
    }
    g_string_append(r,"\nBED OCCUPANCY\n");
    for(int i=0;i<4;i++) g_string_append_printf(r,"%s: %u / %d (%.1f%%)\n",ward_names[i],occupied[i],ward_capacity[i],100.0*occupied[i]/ward_capacity[i]);
    unsigned common=0;
    const char *diagnosis="None";
    for(unsigned i=0;i<s->nm;i++) {
        unsigned n=0;
        for(unsigned j=0;j<s->nm;j++) if(!g_ascii_strcasecmp(s->medical[i].diagnosis,s->medical[j].diagnosis)) n++;
        if(n>common) {
            common=n;
            diagnosis=s->medical[i].diagnosis;
        }
    }
    g_string_append_printf(r,"\nRevenue collected: %.2f\nOutstanding bills: %.2f\nInsurance coverage (all bills): %.2f\n\nMost common diagnosis: %s (%u visits)\nBusiest doctor: %s (%u appointments)\nTies use the first recorded entry.\n",revenue,outstanding,coverage,diagnosis,common,busiest_name,busiest);
    return g_string_free(r,FALSE);
}
