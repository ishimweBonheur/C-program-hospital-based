#include "storage.h"
#include "../utils/validation.h"
#include "../utils/date_utils.h"
#include <glib/gstdio.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
/* Seven files form one immutable generation. CURRENT switches only after all
* writes succeed, so an interrupted save never mixes old and new relationships. */
typedef struct {
    const char *name;
    size_t size;
    unsigned count;
    const void *data;
} Part;
static void parts(const Store *s, Part p[7]) {
    p[0]=(Part) {
        "patients.dat",sizeof(Patient),s->np,s->patients
    };
    p[1]=(Part) {
        "doctors.dat",sizeof(Doctor),s->nd,s->doctors
    };
    p[2]=(Part) {
        "appointments.dat",sizeof(Appointment),s->na,s->appointments
    };
    p[3]=(Part) {
        "medical.dat",sizeof(Medical),s->nm,s->medical
    };
    p[4]=(Part) {
        "admissions.dat",sizeof(Admission),s->ni,s->admissions
    };
    p[5]=(Part) {
        "bills.dat",sizeof(Bill),s->nb,s->bills
    };
    p[6]=(Part) {
        "history.dat",sizeof(History),s->nh,s->history
    };
}
static bool io_error(char *e, GError *ge) {
    g_snprintf(e,LONG_TEXT,"Storage error: %s",ge?ge->message:"invalid or incomplete file");
    g_clear_error(&ge);
    return false;
}
static bool durable(const char *path,const char *data,gsize length,char *e) {
    GError *ge=NULL;
    if(!g_file_set_contents_full(path,data,length,G_FILE_SET_CONTENTS_CONSISTENT|G_FILE_SET_CONTENTS_DURABLE,0600,&ge)) return io_error(e,ge);
    return true;
}
bool storage_save(const Store *s,const char *dir,char *e) {
    if(g_mkdir_with_parents(dir,0700)<0) return fail(e,"Cannot create data directory.");
    char *uuid=g_uuid_string_random(), *generation=g_strconcat("generation-",uuid,NULL);
    char *folder=g_build_filename(dir,generation,NULL);
    g_free(uuid);
    bool ok=g_mkdir(folder,0700)==0;
    if(!ok) fail(e,"Cannot create storage generation.");
    Part p[7];
    parts(s,p);
    for(int i=0;i<7&&ok;i++) {
        gsize bytes=p[i].size*p[i].count;
        char *checksum=g_compute_checksum_for_data(G_CHECKSUM_SHA256,p[i].data,bytes);
        char *head=g_strdup_printf("HOSPITAL 1 %zu %u %s\n",p[i].size,p[i].count,checksum);
        GString *buffer=g_string_new(head);
        g_string_append_len(buffer,p[i].data,bytes);
        char *path=g_build_filename(folder,p[i].name,NULL);
        ok=durable(path,buffer->str,buffer->len,e);
        g_free(path);
        g_string_free(buffer,TRUE);
        g_free(head);
        g_free(checksum);
    }
    if(ok) {
        char *path=g_build_filename(dir,"CURRENT",NULL);
        ok=durable(path,generation,strlen(generation),e);
        g_free(path);
    }
    g_free(folder);
    g_free(generation);
    return ok;
}
#define TERMINATED(field) (memchr((field),0,sizeof(field)) != NULL && g_utf8_validate((field),-1,NULL))
#define REQUIRE(test) do { if(!(test)) return fail(e,"Data validation failed. Files preserved; restore a complete previous generation."); } while(0)
static bool known_patient(const Store *s,const char *id) {
    for(unsigned i=0;i<s->np;i++) if(!strcmp(s->patients[i].id,id)) return true;
    return false;
}
static bool known_doctor(const Store *s,const char *id) {
    for(unsigned i=0;i<s->nd;i++) if(!strcmp(s->doctors[i].id,id)) return true;
    return false;
}
static bool validate(Store *s,char *e) {
    for(unsigned i=0;i<s->np;i++) {
        Patient *p=&s->patients[i];
        REQUIRE(TERMINATED(p->id)&&TERMINATED(p->name)&&TERMINATED(p->dob)&&TERMINATED(p->gender)&&TERMINATED(p->phone)&&TERMINATED(p->address)&&TERMINATED(p->blood)&&TERMINATED(p->allergies)&&TERMINATED(p->emergency));
        REQUIRE(identifier(p->id)&&required(p->name)&&date_valid(p->dob)&&digits(p->phone)&&p->insurance>=0&&p->insurance<=2&&p->status>=0&&p->status<=2&&(p->removed==0||p->removed==1));
        for(unsigned j=0;j<i;j++) REQUIRE(strcmp(p->id,s->patients[j].id));
    }
    for(unsigned i=0;i<s->nd;i++) {
        Doctor *d=&s->doctors[i];
        REQUIRE(TERMINATED(d->id)&&TERMINATED(d->name)&&identifier(d->id)&&required(d->name)&&d->specialization>=0&&d->specialization<5&&isfinite(d->fee)&&d->fee>0&&d->fee<=1e12&&d->days&&!(d->days&~127u)&&(d->removed==0||d->removed==1));
        for(unsigned j=0;j<i;j++) REQUIRE(strcmp(d->id,s->doctors[j].id));
    }
    for(unsigned i=0;i<s->na;i++) {
        Appointment *a=&s->appointments[i];
        REQUIRE(TERMINATED(a->id)&&TERMINATED(a->patient)&&TERMINATED(a->doctor)&&TERMINATED(a->date));
        REQUIRE(identifier(a->id)&&known_patient(s,a->patient)&&known_doctor(s,a->doctor)&&date_valid(a->date)&&a->hour>=8&&a->hour<=17&&a->status>=0&&a->status<=2&&isfinite(a->fee)&&a->fee>0&&(a->billed==0||a->billed==1));
        for(unsigned j=0;j<i;j++) REQUIRE(strcmp(a->id,s->appointments[j].id));
    }
    for(unsigned i=0;i<s->nm;i++) {
        Medical *m=&s->medical[i];
        REQUIRE(TERMINATED(m->id)&&TERMINATED(m->appointment)&&TERMINATED(m->patient)&&TERMINATED(m->symptoms)&&TERMINATED(m->diagnosis)&&TERMINATED(m->prescriptions)&&TERMINATED(m->followup));
        Appointment *a=appointment_find(s,m->appointment);
        REQUIRE(identifier(m->id)&&a&&a->status==COMPLETED&&!strcmp(a->patient,m->patient)&&required(m->diagnosis)&&date_valid(m->followup)&&strcmp(m->followup,a->date)>0);
        for(unsigned j=0;j<i;j++) REQUIRE(strcmp(m->id,s->medical[j].id)&&strcmp(m->appointment,s->medical[j].appointment));
    }
    for(unsigned i=0;i<s->ni;i++) {
        Admission *a=&s->admissions[i];
        REQUIRE(TERMINATED(a->id)&&TERMINATED(a->patient)&&TERMINATED(a->admitted)&&TERMINATED(a->discharged));
        REQUIRE(identifier(a->id)&&known_patient(s,a->patient)&&date_valid(a->admitted)&&(!*a->discharged||(date_valid(a->discharged)&&date_days(a->admitted,a->discharged)==a->days))&&a->days>=0&&a->ward>=0&&a->ward<4&&a->bed>0&&a->bed<=ward_capacity[a->ward]&&(a->billed==0||a->billed==1));
        for(unsigned j=0;j<i;j++) {
            Admission *b=&s->admissions[j];
            REQUIRE(strcmp(a->id,b->id));
            if(!*a->discharged&&!*b->discharged) REQUIRE(strcmp(a->patient,b->patient)&&(a->ward!=b->ward||a->bed!=b->bed));
        }
    }
    for(unsigned i=0;i<s->np;i++) {
        unsigned active=0;
        for(unsigned j=0;j<s->ni;j++) if(!strcmp(s->patients[i].id,s->admissions[j].patient)&&!*s->admissions[j].discharged) active++;
        REQUIRE(active==(unsigned)(s->patients[i].status==ADMITTED));
    }
    for(unsigned i=0;i<s->nb;i++) {
        Bill *b=&s->bills[i];
        REQUIRE(TERMINATED(b->id)&&TERMINATED(b->patient)&&TERMINATED(b->reason)&&identifier(b->id)&&known_patient(s,b->patient)&&b->insurance>=0&&b->insurance<=2&&(b->paid==0||b->paid==1));
        REQUIRE(isfinite(b->consultation)&&b->consultation>=0&&isfinite(b->bed)&&b->bed>=0&&isfinite(b->medicine)&&b->medicine>=0&&isfinite(b->laboratory)&&b->laboratory>=0&&isfinite(b->coverage)&&b->coverage>=0&&isfinite(b->discount)&&(b->discount==0||(b->discount>=5&&b->discount<=20)));
        for(unsigned j=0;j<i;j++) REQUIRE(strcmp(b->id,s->bills[j].id));
    }
    for(unsigned i=0;i<s->nh;i++) {
        History *h=&s->history[i];
        REQUIRE(TERMINATED(h->timestamp)&&TERMINATED(h->patient)&&TERMINATED(h->doctor)&&TERMINATED(h->operation)&&strlen(h->timestamp)==19);
    }
    return true;
}
bool storage_load(Store *s,const char *dir,char *e) {
    memset(s,0,sizeof *s);
    char *path=g_build_filename(dir,"CURRENT",NULL), *generation=NULL;
    gsize length;
    GError *ge=NULL;
    if(!g_file_test(path,G_FILE_TEST_EXISTS)) {
        /* An existing generation without CURRENT may be an interrupted first save.
        * Refuse to overwrite it silently. */
        GDir *d=g_dir_open(dir,0,NULL);
        const char *name;
        bool leftovers=false;
        while(d&&(name=g_dir_read_name(d))) if(g_str_has_prefix(name,"generation-")) leftovers=true;
        if(d) g_dir_close(d);
        g_free(path);
        return !leftovers || fail(e,"Data generations exist without CURRENT. Restore CURRENT before continuing.");
    }
    bool ok=g_file_get_contents(path,&generation,&length,&ge);
    g_free(path);
    if(!ok) return io_error(e,ge);
    if(length!=47||!g_str_has_prefix(generation,"generation-")) {
        g_free(generation);
        return fail(e,"Invalid CURRENT manifest.");
    }
    for(gsize i=11;i<length;i++) if(!g_ascii_isxdigit(generation[i])&&generation[i]!='-') {
        g_free(generation);
        return fail(e,"Invalid generation name.");
    }
    Part p[7];
    parts(s,p);
    unsigned counts[7]= {
        0
    };
    for(int i=0;i<7&&ok;i++) {
        char *data=NULL;
        path=g_build_filename(dir,generation,p[i].name,NULL);
        ok=g_file_get_contents(path,&data,&length,&ge);
        g_free(path);
        if(!ok) {
            io_error(e,ge);
            break;
        }
        char *newline=memchr(data,'\n',length);
        size_t size=0;
        unsigned count=0;
        char checksum[65]= {
            0
        };
        if(!newline||newline-data>160) ok=false;
        if(ok) {
            *newline=0;
            ok=sscanf(data,"HOSPITAL 1 %zu %u %64s",&size,&count,checksum)==3&&size==p[i].size&&count<=(i==6?MAX_HISTORY:MAX_RECORDS);
        }
        gsize bytes=ok?size*count:0;
        if(ok) ok=length==(gsize)(newline+1-data)+bytes;
        if(ok) {
            char *actual=g_compute_checksum_for_data(G_CHECKSUM_SHA256,(guchar *)(newline+1),bytes);
            ok=!strcmp(actual,checksum);
            g_free(actual);
        }
        if(ok) {
            memcpy((void *)p[i].data,newline+1,bytes);
            counts[i]=count;
        } else fail(e,"Corrupt, incompatible or incomplete data file. Original files were preserved.");
        g_free(data);
    }
    g_free(generation);
    if(ok) {
        s->np=counts[0];
        s->nd=counts[1];
        s->na=counts[2];
        s->nm=counts[3];
        s->ni=counts[4];
        s->nb=counts[5];
        s->nh=counts[6];
        ok=validate(s,e);
    }
    if(!ok) memset(s,0,sizeof *s);
    return ok;
}
bool storage_export(const char *directory,const char *filename,const char *text,char *e) {
    if(!identifier(filename)) return fail(e,"Invalid export filename.");
    if(g_mkdir_with_parents(directory,0700)<0) return fail(e,"Cannot create export directory.");
    char *name=g_strconcat(filename,".txt",NULL),*path=g_build_filename(directory,name,NULL);
    bool ok=durable(path,text,strlen(text),e);
    g_free(path);
    g_free(name);
    return ok;
}
