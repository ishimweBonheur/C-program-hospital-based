#include "app.h"
#include "utils.h"
#include <string.h>
#include <stdio.h>

/* Bill layouts stay unchanged. Payment dates come only from identifiable audit events. */
static const char *payment_date(const Store *s,const Bill *b) {
    char event[LONG_TEXT];
    g_snprintf(event,sizeof event,"Mark bill paid: %s",b->id);
    const char *date=NULL; unsigned matches=0;
    for(unsigned i=0;i<s->nh;i++) {
        const History *h=&s->history[i];
        if(!strcmp(h->patient,b->patient)&&!strcmp(h->operation,event)) {date=h->timestamp;matches++;}
    }
    if(matches) return matches==1 ? date : NULL;
    /* Legacy entries lack a bill ID: match only one paid bill and one payment event. */
    unsigned bills=0; matches=0;
    for(unsigned i=0;i<s->nb;i++) if(s->bills[i].paid&&!strcmp(s->bills[i].patient,b->patient)) bills++;
    for(unsigned i=0;i<s->nh;i++) if(!strcmp(s->history[i].patient,b->patient)&&g_str_has_prefix(s->history[i].operation,"Mark bill paid")) {
        if(!strcmp(s->history[i].operation,"Mark bill paid")) date=s->history[i].timestamp;
        matches++;
    }
    return bills==1&&matches==1 ? date : NULL;
}
void report_calculate(const Store *s,const char *as_of,ReportStats *r) {
    memset(r,0,sizeof *r);
    if(as_of&&date_valid(as_of)) g_strlcpy(r->today,as_of,sizeof r->today); else date_today(r->today);
    unsigned year,month,day;
    sscanf(r->today,"%u-%u-%u",&year,&month,&day);
    GDateTime *now=g_date_time_new_local(year,month,day,12,0,0);
    for(int i=0;i<7;i++) {GDateTime *d=g_date_time_add_days(now,i-6);char *t=g_date_time_format(d,"%Y-%m-%d");g_strlcpy(r->days[i],t,11);g_free(t);g_date_time_unref(d);}
    /* Start on day 1 so month arithmetic handles all month lengths. */
    GDateTime *first=g_date_time_new_local(year,month,1,12,0,0);
    for(int i=0;i<6;i++) {GDateTime *d=g_date_time_add_months(first,i-5);char *t=g_date_time_format(d,"%Y-%m");g_strlcpy(r->months[i],t,8);g_free(t);g_date_time_unref(d);}
    g_date_time_unref(first);g_date_time_unref(now);
    for(unsigned i=0;i<s->np;i++) if(!s->patients[i].removed) {
        int status=s->patients[i].status;
        r->patients++; if(status>=0&&status<3) r->status[status]++;
    }
    for(unsigned i=0;i<s->na;i++) {
        const Appointment *a=&s->appointments[i];
        if(a->status>=0&&a->status<3) r->appointments[a->status]++;
        if(a->status==CANCELLED) continue;
        if(!strcmp(a->date,r->today)) r->today_count++;
        if(!strncmp(a->date,r->today,7)) r->month_count++;
        for(int j=0;j<7;j++) if(!strcmp(a->date,r->days[j])) r->daily[j]++;
    }
    for(unsigned i=0;i<s->ni;i++) {
        const Admission *a=&s->admissions[i];
        if(!*a->discharged&&a->ward>=0&&a->ward<WARD_COUNT) r->occupied[a->ward]++;
    }
    for(int i=0;i<WARD_COUNT;i++) {r->beds+=r->occupied[i];r->capacity+=ward_capacity[i];}
    for(unsigned i=0;i<s->nb;i++) {
        const Bill *b=&s->bills[i]; double amount=bill_payable(b);
        r->coverage+=b->coverage;
        if(b->insurance>=0&&b->insurance<3) r->insurance[b->insurance]+=b->coverage;
        if(!b->paid) {r->unpaid++;r->outstanding+=amount;continue;}
        r->paid++;r->revenue+=amount;
        const char *date=payment_date(s,b); char stamp[11]={0};
        if(date) memcpy(stamp,date,10);
        if(!date||!date_valid(stamp)) {r->undated+=amount;continue;}
        for(int j=0;j<6;j++) if(!strncmp(date,r->months[j],7)) r->monthly[j]+=amount;
    }
    g_strlcpy(r->diagnosis,"None",TEXT);g_strlcpy(r->doctor,"None",TEXT);
    for(unsigned i=0;i<s->nm;i++) {
        unsigned n=0;if(!*s->medical[i].diagnosis) continue;
        for(unsigned j=0;j<s->nm;j++) if(!g_ascii_strcasecmp(s->medical[i].diagnosis,s->medical[j].diagnosis)) n++;
        if(n>r->common_count) {r->common_count=n;g_strlcpy(r->diagnosis,s->medical[i].diagnosis,TEXT);}
    }
    for(unsigned i=0;i<s->nd;i++) {
        unsigned n=0;
        for(unsigned j=0;j<s->na;j++) if(s->appointments[j].status!=CANCELLED&&!strcmp(s->appointments[j].doctor,s->doctors[i].id)) n++;
        if(n>r->busiest_count) {r->busiest_count=n;g_strlcpy(r->doctor,s->doctors[i].name,TEXT);}
    }
}
static void heading(GString *r,const char *title) {g_string_append_printf(r,"\n%s\n------------------------------------------------------------\n",title);}
static void value(GString *r,const char *label,double n,gboolean money) {g_string_append_printf(r,"%-34s %s%18.2f\n",label,money?"RWF ":"    ",n);}
char *report_generate(const Store *s) {
    ReportStats r;report_calculate(s,NULL,&r);
    GString *text=g_string_new("HOSPITAL MANAGEMENT | SUMMARY REPORT\n============================================================\n");
    g_string_append_printf(text,"Generated: %s | Currency: RWF\n",r.today);
    heading(text,"PATIENT STATISTICS");
    g_string_append_printf(text,"Total patients: %u\nOutpatients: %u\nAdmitted: %u\nDischarged: %u\n",r.patients,r.status[0],r.status[1],r.status[2]);
    heading(text,"APPOINTMENT STATISTICS");
    g_string_append_printf(text,"Appointments today: %u\nAppointments this month: %u\nScheduled: %u | Completed: %u | Cancelled: %u\nDaily/monthly totals exclude cancelled appointments.\n",r.today_count,r.month_count,r.appointments[0],r.appointments[2],r.appointments[1]);
    heading(text,"BED OCCUPANCY");
    for(int i=0;i<WARD_COUNT;i++) g_string_append_printf(text,"%-20s %3u / %3d beds %8.1f%%\n",ward_names[i],r.occupied[i],ward_capacity[i],ward_capacity[i]?100.0*r.occupied[i]/ward_capacity[i]:0);
    g_string_append_printf(text,"Total: %u / %u beds (%.1f%%)\n",r.beds,r.capacity,r.capacity?100.0*r.beds/r.capacity:0);
    heading(text,"FINANCIAL SUMMARY");
    value(text,"Revenue collected",r.revenue,TRUE);value(text,"Outstanding bills",r.outstanding,TRUE);
    value(text,"Patient payable total",r.revenue+r.outstanding,TRUE);
    g_string_append_printf(text,"Paid bills: %u | Unpaid bills: %u\n",r.paid,r.unpaid);
    heading(text,"INSURANCE COVERAGE (ALL BILLS)");
    for(int i=0;i<3;i++) value(text,insurance_names[i],r.insurance[i],TRUE);
    value(text,"Total insurance coverage",r.coverage,TRUE);
    heading(text,"REVENUE BY PAYMENT MONTH");
    for(int i=0;i<6;i++) value(text,r.months[i],r.monthly[i],TRUE);
    value(text,"Payment date unavailable",r.undated,TRUE);
    g_string_append(text,"Undated payments are included in total revenue, excluded from trend.\n");
    heading(text,"CLINICAL AND DOCTOR INSIGHTS");
    g_string_append_printf(text,"Most common diagnosis: %s (%u visits)\nBusiest doctor: %s (%u appointments)\nTies use the first recorded entry. Doctor totals exclude cancellations.\n",r.diagnosis,r.common_count,r.doctor,r.busiest_count);
    heading(text,"APPOINTMENTS PER DOCTOR (ALL DATES)");
    for(unsigned i=0;i<s->nd;i++) {
        unsigned n=0;for(unsigned j=0;j<s->na;j++) if(s->appointments[j].status!=CANCELLED&&!strcmp(s->appointments[j].doctor,s->doctors[i].id)) n++;
        g_string_append_printf(text,"%s | %s%s: %u\n",s->doctors[i].id,s->doctors[i].name,s->doctors[i].removed?" (removed)":"",n);
    }
    return g_string_free(text,FALSE);
}
static void export_report(AppContext *ctx) {
    char *text=report_generate(ctx->store),error[LONG_TEXT];
    bool ok=storage_export("exports/reports","hospital_report",text,error);g_free(text);
    dialog_message(ctx,!ok,ok?"Report exported to exports/reports/hospital_report.txt.":error);
}
static void refresh_report(AppContext *ctx) {app_refresh(ctx);}
static GtkWidget *section(GtkWidget *parent,const char *title) {
    GtkWidget *box=gtk_box_new(GTK_ORIENTATION_VERTICAL,8),*label=gtk_label_new(title);
    gtk_style_context_add_class(gtk_widget_get_style_context(box),"report-panel");
    gtk_style_context_add_class(gtk_widget_get_style_context(label),"section-title");
    gtk_widget_set_halign(label,GTK_ALIGN_START);gtk_box_pack_start(GTK_BOX(box),label,FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(parent),box,FALSE,FALSE,0);return box;
}
static void row(GtkWidget *box,const char *label,const char *value) {
    GtkWidget *line=gtk_box_new(GTK_ORIENTATION_HORIZONTAL,12),*a=gtk_label_new(label),*b=gtk_label_new(value);
    gtk_label_set_line_wrap(GTK_LABEL(a),TRUE);gtk_label_set_line_wrap(GTK_LABEL(b),TRUE);
    gtk_widget_set_halign(a,GTK_ALIGN_START);gtk_widget_set_halign(b,GTK_ALIGN_END);
    gtk_box_pack_start(GTK_BOX(line),a,TRUE,TRUE,0);gtk_box_pack_end(GTK_BOX(line),b,FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(box),line,FALSE,FALSE,2);
}
static void number(GtkWidget *box,const char *label,double n,gboolean money) {
    char *v=money?g_strdup_printf("RWF %.2f",n):g_strdup_printf("%.0f",n);row(box,label,v);g_free(v);
}
void reports_page(AppContext *ctx,GtkWidget *box) {
    ReportStats r;report_calculate(ctx->store,NULL,&r);
    GtkWidget *bar=ui_toolbar(box);ui_button(bar,"Refresh",refresh_report,ctx);ui_button(bar,"Export report",export_report,ctx);
    GtkWidget *scroll=gtk_scrolled_window_new(NULL,NULL),*content=gtk_box_new(GTK_ORIENTATION_VERTICAL,16);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll),GTK_POLICY_NEVER,GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(scroll),content);gtk_box_pack_start(GTK_BOX(box),scroll,TRUE,TRUE,0);
    char *title=g_strdup_printf("Hospital summary report | Generated %s",r.today);
    GtkWidget *label=gtk_label_new(title);g_free(title);gtk_widget_set_halign(label,GTK_ALIGN_START);gtk_box_pack_start(GTK_BOX(content),label,FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(content),dashboard_cards(&r),FALSE,FALSE,0);
    GtkWidget *p=section(content,"Patient statistics");
    number(p,"Total active patients",r.patients,FALSE);for(int i=0;i<3;i++) number(p,patient_status_names[i],r.status[i],FALSE);
    p=section(content,"Appointment statistics");
    number(p,"Today (excluding cancellations)",r.today_count,FALSE);number(p,"This month (excluding cancellations)",r.month_count,FALSE);
    for(int i=0;i<3;i++) number(p,appointment_status_names[i],r.appointments[i],FALSE);
    p=section(content,"Bed occupancy by ward");
    for(int i=0;i<WARD_COUNT;i++) {char *v=g_strdup_printf("%u / %d beds | %.1f%%",r.occupied[i],ward_capacity[i],ward_capacity[i]?100.0*r.occupied[i]/ward_capacity[i]:0);row(p,ward_names[i],v);g_free(v);}
    p=section(content,"Financial summary");number(p,"Revenue collected (paid bills)",r.revenue,TRUE);number(p,"Outstanding patient balance",r.outstanding,TRUE);number(p,"Paid bills",r.paid,FALSE);number(p,"Unpaid bills",r.unpaid,FALSE);
    p=section(content,"Insurance coverage | all bills");for(int i=0;i<3;i++) number(p,insurance_names[i],r.insurance[i],TRUE);number(p,"Total coverage",r.coverage,TRUE);
    p=section(content,"Clinical and doctor insights");
    char *v=g_strdup_printf("%s (%u visits)",r.diagnosis,r.common_count);row(p,"Most common diagnosis",v);g_free(v);
    v=g_strdup_printf("%s (%u appointments)",r.doctor,r.busiest_count);row(p,"Busiest doctor",v);g_free(v);
    row(p,"Ranking policy","All records; cancellations excluded; first recorded wins ties.");
    gtk_box_pack_start(GTK_BOX(content),dashboard_charts(&r),FALSE,FALSE,0);
}
