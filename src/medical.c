#include "hospital.h"
#include "utils.h"
#include "app.h"

/* medical */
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

/* medical form */
#include <string.h>
void medical_form_show(AppContext *ctx) {
    char *selected=ui_selected(ctx);
    char today[11];
    date_today(today);
    const Field fields[]= {
        {
            "Completed appointment ID",NULL,"",127
        },  {
            "Symptoms",NULL,"",511
        },  {
            "Diagnosis",NULL,"",127
        },  {
            "Prescriptions (optional)\nOne per line: name | dosage | days","@text","",511
        },  {
            "Follow-up date (YYYY-MM-DD)",NULL,"",10
        }
    };
    char **v=dialog_form(ctx,"Record completed visit",fields,G_N_ELEMENTS(fields));
    g_free(selected);
    if(!v)return;
    char e[LONG_TEXT]="";
    Store *backup=g_memdup2(ctx->store,sizeof(Store));
    bool ok=false;
    Medical m= {
        0
    };
    g_strlcpy(m.appointment,v[0],TEXT);
    g_strlcpy(m.symptoms,v[1],LONG_TEXT);
    g_strlcpy(m.diagnosis,v[2],TEXT);
    g_strlcpy(m.followup,v[4],11);
    if(strlen(v[3])>=LONG_TEXT)fail(e,"Prescriptions exceed 511 bytes.");
    else  {
        g_strlcpy(m.prescriptions,v[3],LONG_TEXT);
        ok=medical_add(ctx->store,&m,e);
    }
    g_strfreev(v);
    ui_commit(ctx,backup,ok,e,"Medical visit saved.");
}

/* medical history */
#include <string.h>
static void history_filter(GtkEditable *entry,gpointer data) {
    GtkTreeModelFilter *filter=data;
    g_object_set_data_full(G_OBJECT(filter),"patient",g_strdup(gtk_entry_get_text(GTK_ENTRY(entry))),g_free);
    gtk_tree_model_filter_refilter(filter);
}
static gboolean visible(GtkTreeModel *model,GtkTreeIter *iter,gpointer data) {
    const char *id=g_object_get_data(G_OBJECT(data),"patient");
    char *patient;
    gtk_tree_model_get(model,iter,1,&patient,-1);
    gboolean result=!id||!*id||!strcmp(id,patient);
    g_free(patient);
    return result;
}
void medical_page(AppContext *ctx,GtkWidget *box) {
    GtkWidget *bar=ui_toolbar(box);
    ui_button(bar,"Record visit",medical_form_show,ctx);
    GtkWidget *entry=gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(entry),"Filter by exact patient ID");
    gtk_box_pack_start(GTK_BOX(bar),entry,TRUE,TRUE,0);
    const char *columns[]= {
        "Record ID","Patient","Appointment","Visit date","Symptoms","Diagnosis","Prescriptions: name | dosage | days","Follow-up"
    };
    GtkListStore *model=ui_table(ctx,box,columns,G_N_ELEMENTS(columns));
    for(unsigned i=0;i<ctx->store->nm;i++) {
        Medical *m=&ctx->store->medical[i];
        const char *date="";
        for(unsigned j=0;j<ctx->store->na;j++)if(!strcmp(m->appointment,ctx->store->appointments[j].id))date=ctx->store->appointments[j].date;
        const char *row[]= {
            m->id,m->patient,m->appointment,date,m->symptoms,m->diagnosis,m->prescriptions,m->followup
        };
        ui_row(model,row,"#183b46",PANGO_WEIGHT_NORMAL);
    }
    GtkTreeModel *filter=gtk_tree_model_filter_new(GTK_TREE_MODEL(model),NULL);
    gtk_tree_model_filter_set_visible_func(GTK_TREE_MODEL_FILTER(filter),visible,filter,NULL);
    gtk_tree_view_set_model(GTK_TREE_VIEW(ctx->table),filter);
    g_signal_connect(entry,"changed",G_CALLBACK(history_filter),filter);
    g_object_unref(filter);
}
