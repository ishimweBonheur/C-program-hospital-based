#include "models.h"
#include "../src/patients/patients.h"
#include "../src/doctors/doctors.h"
#include "../src/appointments/appointments.h"
#include "../src/medical/medical.h"
#include "../src/admissions/admissions.h"
#include "../src/billing/billing.h"
#include "../src/billing/discounts.h"
#include "../src/billing/insurance.h"
#include "../src/history/history.h"
#include "../src/reports/reports.h"
#include "../src/storage/storage.h"
#include "../src/utils/validation.h"
#include "../src/utils/date_utils.h"
#include <glib/gstdio.h>
#include <string.h>
#include <math.h>
#include <stdio.h>

static unsigned checks;
#define CHECK(label, expression) do { \
    if(!(expression)) { g_printerr("FAIL: %s (line %d): %s\n",label,__LINE__,error); return 1; } \
    g_print("PASS: %s\n",label); checks++; \
} while(0)
#define NEAR(a,b) (fabs((a)-(b))<0.005)

static Patient patient(const char *id, int insurance) {
    Patient p={0};
    g_strlcpy(p.id,id,TEXT);g_strlcpy(p.name,"Test Patient",TEXT);
    g_strlcpy(p.dob,"2000-02-29",11);g_strlcpy(p.gender,"Female",TEXT);
    g_strlcpy(p.phone,"0781234567",TEXT);g_strlcpy(p.address,"Kigali",LONG_TEXT);
    g_strlcpy(p.blood,"O+",TEXT);g_strlcpy(p.emergency,"Contact 0787654321",TEXT);
    g_strlcpy(p.allergies,"Penicillin",LONG_TEXT);p.insurance=insurance;return p;
}
int main(int argc,char **argv) {
    char error[LONG_TEXT]="",today[11];date_today(today);
    Store *s=g_new0(Store,1),*loaded=g_new0(Store,1);
    if(argc==3&&!strcmp(argv[1],"--reload")) {
        CHECK("Reload persisted data in separate process",storage_load(s,argv[2],error));
        CHECK("All entity counts restored",s->np==3&&s->nd==2&&s->na==4&&s->nm==1&&s->ni==5&&s->nb==4&&s->nh>20);
        CHECK("Removed patient remains an audit tombstone",s->patients[0].removed&&!patient_find(s,"P1"));
        CHECK("Paid and discounted bill preserved",s->bills[0].paid&&NEAR(s->bills[0].discount,20));
        g_free(loaded);g_free(s);return 0;
    }
    char *dir=g_dir_make_tmp("hospital-tests-XXXXXX",NULL);
    CHECK("Missing data files load an empty store",storage_load(s,dir,error)&&s->np==0);
    CHECK("Leap date accepted",date_valid("2000-02-29"));
    CHECK("Invalid leap date rejected",!date_valid("2001-02-29"));
    CHECK("Malformed date rejected",!date_valid("2026-1-001")&&!date_valid("2026-13-01"));
    CHECK("Age and elapsed days calculated",date_age("2000-01-01")>=26&&date_days("2024-02-28","2024-03-01")==2);
    double amount;
    CHECK("Numeric validation rejects NaN, infinity and text",!amount_parse("nan",&amount)&&!amount_parse("inf",&amount)&&!amount_parse("12foo",&amount)&&!amount_parse("-1",&amount));
    Patient p=patient("P1",1);
    CHECK("Register patient with full details",patient_add(s,&p,error));
    CHECK("Reject duplicate patient ID",!patient_add(s,&p,error)&&s->np==1);
    p=patient("P2",2);*p.name=0;
    CHECK("Reject empty name",!patient_add(s,&p,error));
    p=patient("P2",2);g_strlcpy(p.dob,"2999-01-01",11);
    CHECK("Reject future birth date",!patient_add(s,&p,error));
    p=patient("P2",2);g_strlcpy(p.phone,"123ABC",TEXT);
    CHECK("Reject nondigit phone",!patient_add(s,&p,error));
    p=patient("P2",2);CHECK("Register private insurance patient",patient_add(s,&p,error));
    p=patient("P3",0);CHECK("Register uninsured patient",patient_add(s,&p,error));
    Doctor d={0};g_strlcpy(d.id,"D1",TEXT);g_strlcpy(d.name,"Dr Test",TEXT);d.fee=10000;d.days=127;
    CHECK("Add doctor",doctor_add(s,&d,error));
    CHECK("Reject duplicate doctor",!doctor_add(s,&d,error));
    g_strlcpy(d.id,"D2",TEXT);d.fee=0;CHECK("Reject zero fee",!doctor_add(s,&d,error));
    d.fee=10000;d.days=0;CHECK("Reject doctor without available days",!doctor_add(s,&d,error));
    d.days=1u<<((date_weekday(today)+1)%7);CHECK("Add restricted-day doctor",doctor_add(s,&d,error));
    CHECK("Reject nonexistent patient",!appointment_add(s,"missing","D1",today,8,error));
    CHECK("Reject nonexistent doctor",!appointment_add(s,"P1","missing",today,8,error));
    CHECK("Reject unavailable weekday",!appointment_add(s,"P1","D2",today,8,error));
    CHECK("Reject invalid hourly slot",!appointment_add(s,"P1","D1",today,7,error));
    CHECK("Schedule valid appointment",appointment_add(s,"P1","D1",today,8,error));
    CHECK("Reject doctor slot conflict",!appointment_add(s,"P2","D1",today,8,error));
    CHECK("Reject removal with scheduled appointment",!patient_remove(s,"P1",error)&&!doctor_remove(s,"D1",error));
    CHECK("Cancel appointment",appointment_status(s,"APT0001",CANCELLED,error));
    CHECK("Reuse cancelled slot",appointment_add(s,"P1","D1",today,8,error));
    Medical m={0};g_strlcpy(m.appointment,"APT0002",TEXT);g_strlcpy(m.diagnosis,"Malaria",TEXT);g_strlcpy(m.followup,"2999-01-01",11);
    CHECK("Reject visit for scheduled appointment",!medical_add(s,&m,error));
    CHECK("Complete appointment",appointment_status(s,"APT0002",COMPLETED,error));
    CHECK("Reject completed appointment transition",!appointment_status(s,"APT0002",CANCELLED,error));
    *m.diagnosis=0;CHECK("Reject empty diagnosis",!medical_add(s,&m,error));
    g_strlcpy(m.diagnosis,"Malaria",TEXT);g_strlcpy(m.followup,today,11);
    CHECK("Reject same-day follow-up",!medical_add(s,&m,error));
    g_strlcpy(m.followup,"2999-01-01",11);g_strlcpy(m.prescriptions,"Medicine | 500 mg | zero",LONG_TEXT);
    CHECK("Reject invalid prescription days",!medical_add(s,&m,error));
    g_strlcpy(m.prescriptions,"Medicine | 500 mg twice daily | 3\nSecond | 10 mg | 2",LONG_TEXT);
    CHECK("Save completed visit with multiple medicines",medical_add(s,&m,error));
    CHECK("Reject duplicate medical record",!medical_add(s,&m,error));
    CHECK("Admit patient",admission_add(s,"P1",0,1,"2026-01-01",error));
    CHECK("Reject occupied bed",!admission_add(s,"P2",0,1,"2026-01-01",error));
    CHECK("Reject invalid bed number",!admission_add(s,"P2",1,11,"2026-01-01",error));
    CHECK("Reject duplicate admission",!admission_add(s,"P1",1,1,"2026-01-01",error));
    CHECK("Reject removal of admitted patient",!patient_remove(s,"P1",error));
    CHECK("Reject final bill during active stay",!bill_generate(s,"P1",0,0,error));
    CHECK("Reject discharge before admission",!admission_discharge(s,"P1","2025-12-31",error));
    CHECK("Discharge and calculate days",admission_discharge(s,"P1","2026-01-04",error)&&s->admissions[0].days==3&&patient_find(s,"P1")->status==DISCHARGED);
    CHECK("Released bed can be allocated",admission_add(s,"P2",0,1,"2026-01-04",error));
    CHECK("Same-day discharge has zero nights",admission_discharge(s,"P2","2026-01-04",error)&&s->admissions[1].days==0);
    CHECK("Generate public insurance bill",bill_generate(s,"P1",5000,1000,error));
    CHECK("Consultation and General ward charges exact",NEAR(s->bills[0].consultation,10000)&&NEAR(s->bills[0].bed,60000));
    CHECK("Public covers 50 percent",NEAR(s->bills[0].coverage,38000)&&NEAR(bill_payable(&s->bills[0]),38000));
    CHECK("Completed visits and stays are not billed twice",!bill_generate(s,"P1",0,0,error)&&s->nb==1);
    CHECK("Reject removal with unpaid bill",!patient_remove(s,"P1",error));
    Bill original=s->bills[0];unsigned history=s->nh;
    CHECK("Reject discount below minimum without changes",!bill_discount(s,"BILL0001",4,"Staff",error)&&!memcmp(&original,&s->bills[0],sizeof original)&&s->nh==history);
    CHECK("Reject discount above maximum",!bill_discount(s,"BILL0001",21,"Staff",error));
    CHECK("Reject unrecognized discount reason",!bill_discount(s,"BILL0001",10,"Other",error));
    CHECK("Apply minimum discount",bill_discount(s,"BILL0001",5,"Senior citizen",error)&&NEAR(bill_payable(&s->bills[0]),36100));
    CHECK("Maximum discount replaces earlier discount",bill_discount(s,"BILL0001",20,"Charity",error)&&NEAR(bill_payable(&s->bills[0]),30400));
    CHECK("Mark bill paid",bill_pay(s,"BILL0001",error));
    CHECK("Reject discount on paid bill",!bill_discount(s,"BILL0001",10,"Staff",error));
    CHECK("Reject duplicate payment",!bill_pay(s,"BILL0001",error));
    CHECK("Remove eligible patient and retain history",patient_remove(s,"P1",error)&&s->patients[0].removed&&s->nm==1);
    p=patient("P1",0);CHECK("Removed IDs cannot be reused",!patient_add(s,&p,error));
    CHECK("Private insurance bill",bill_generate(s,"P2",10000,0,error)&&NEAR(s->bills[1].coverage,8000)&&NEAR(bill_payable(&s->bills[1]),2000));
    CHECK("Uninsured bill",bill_generate(s,"P3",10000,0,error)&&NEAR(s->bills[2].coverage,0)&&NEAR(bill_payable(&s->bills[2]),10000));
    CHECK("Reject negative charge",!bill_generate(s,"P3",-1,0,error));
    CHECK("Reject nonfinite charge",!bill_generate(s,"P3",NAN,0,error));
    CHECK("ICU ward stay",admission_add(s,"P2",1,1,"2026-02-01",error)&&admission_discharge(s,"P2","2026-02-02",error));
    CHECK("Maternity ward stay",admission_add(s,"P2",2,1,"2026-03-01",error)&&admission_discharge(s,"P2","2026-03-02",error));
    CHECK("Paediatric ward stay",admission_add(s,"P2",3,1,"2026-04-01",error)&&admission_discharge(s,"P2","2026-04-02",error));
    CHECK("Exact remaining ward rates",bill_generate(s,"P2",0,0,error)&&NEAR(s->bills[3].bed,140000));
    CHECK("Additional appointment for history",appointment_add(s,"P3","D1",today,9,error)&&appointment_status(s,"APT0003",CANCELLED,error));
    CHECK("Another appointment for report",appointment_add(s,"P2","D1",today,10,error));
    char *report=report_generate(s);
    CHECK("Report uses stored data",strstr(report,"Patients: 2")&&strstr(report,"Revenue collected: 30400.00")&&strstr(report,"Outstanding bills: 40000.00")&&strstr(report,"Most common diagnosis: Malaria (1 visits)")&&strstr(report,"Appointments today: 2"));
    CHECK("Export report text",storage_export(dir,"report",report,error));g_free(report);
    char *bill=bill_text(&s->bills[0]);CHECK("Bill includes itemization and payable",strstr(bill,"30400.00")&&strstr(bill,"Consultations"));
    CHECK("Export bill text",storage_export(dir,"BILL0001",bill,error));g_free(bill);
    CHECK("Reject export traversal",!storage_export(dir,"../escape","bad",error));
    CHECK("Save every entity in one transaction",storage_save(s,dir,error));
    CHECK("Reload every entity",storage_load(loaded,dir,error));
    CHECK("Persist all records byte for byte",!memcmp(s,loaded,sizeof *s));
    char *child_argv[]={argv[0],"--reload",dir,NULL},*out=NULL,*err=NULL;int status=0;GError *ge=NULL;
    bool spawned=g_spawn_sync(NULL,child_argv,NULL,0,NULL,NULL,&out,&err,&status,&ge);
    CHECK("Persistence survives a new process",spawned&&g_spawn_check_wait_status(status,NULL));g_free(out);g_free(err);g_clear_error(&ge);
    char *manifest=g_build_filename(dir,"CURRENT",NULL),*generation=NULL;gsize size;
    g_file_get_contents(manifest,&generation,&size,NULL);
    char *part=g_build_filename(dir,generation,"patients.dat",NULL);
    g_file_set_contents(part,"corrupt",-1,NULL);
    CHECK("Reject corrupt data without partial load",!storage_load(loaded,dir,error)&&loaded->np==0);
    CHECK("Saving a new complete generation recovers test data",storage_save(s,dir,error)&&storage_load(loaded,dir,error));
    g_free(generation);g_free(part);g_file_get_contents(manifest,&generation,&size,NULL);
    part=g_build_filename(dir,generation,"doctors.dat",NULL);g_remove(part);
    CHECK("Reject incomplete generation",!storage_load(loaded,dir,error));
    CHECK("Cannot save through a file used as directory",!storage_save(s,manifest,error));
    CHECK("History capacity blocks mutation safely",(s->nh=MAX_HISTORY,!bill_pay(s,"BILL0002",error))&&!s->bills[1].paid);
    g_print("\n%u checks passed. Isolated artifacts: %s\n",checks,dir);
    g_free(manifest);g_free(generation);g_free(part);g_free(dir);g_free(s);g_free(loaded);return 0;
}
