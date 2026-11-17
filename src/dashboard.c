#include "app.h"
#include "utils.h"
#include <math.h>

static void style(GtkWidget *w,const char *name) {gtk_style_context_add_class(gtk_widget_get_style_context(w),name);}
static GtkWidget *label(const char *text,const char *css) {
    GtkWidget *w=gtk_label_new(text);gtk_label_set_line_wrap(GTK_LABEL(w),TRUE);
    gtk_widget_set_halign(w,GTK_ALIGN_START);style(w,css);return w;
}
GtkWidget *dashboard_cards(const ReportStats *r) {
    const char *names[]={"Total patients","Outpatients","Admitted patients","Discharged patients","Appointments today","Revenue collected","Outstanding bills","Bed occupancy"};
    char *values[]={g_strdup_printf("%u",r->patients),g_strdup_printf("%u",r->status[0]),g_strdup_printf("%u",r->status[1]),g_strdup_printf("%u",r->status[2]),g_strdup_printf("%u",r->today_count),g_strdup_printf("RWF %.2f",r->revenue),g_strdup_printf("RWF %.2f",r->outstanding),g_strdup_printf("%.1f%%",r->capacity?100.0*r->beds/r->capacity:0)};
    GtkWidget *grid=gtk_grid_new();gtk_grid_set_column_homogeneous(GTK_GRID(grid),TRUE);
    gtk_grid_set_column_spacing(GTK_GRID(grid),12);gtk_grid_set_row_spacing(GTK_GRID(grid),12);
    for(int i=0;i<8;i++) {
        GtkWidget *card=gtk_box_new(GTK_ORIENTATION_VERTICAL,8);style(card,"metric-card");
        gtk_box_pack_start(GTK_BOX(card),label(names[i],"metric-caption"),FALSE,FALSE,0);
        gtk_box_pack_start(GTK_BOX(card),label(values[i],"metric-value"),FALSE,FALSE,0);
        gtk_grid_attach(GTK_GRID(grid),card,i%4,i/4,1,1);g_free(values[i]);
    }
    return grid;
}
static void ink(cairo_t *cr,double r,double g,double b) {cairo_set_source_rgb(cr,r,g,b);}
/* Pango gives chart labels the same Unicode font rendering as other GTK labels. */
static void text(cairo_t *cr,double x,double y,const char *s,int width) {
    PangoLayout *p=pango_cairo_create_layout(cr);PangoFontDescription *font=pango_font_description_from_string("Segoe UI 10");
    pango_layout_set_font_description(p,font);pango_font_description_free(font);
    pango_layout_set_text(p,s,-1);if(width>0) {pango_layout_set_width(p,width*PANGO_SCALE);pango_layout_set_ellipsize(p,PANGO_ELLIPSIZE_END);}
    ink(cr,.12,.25,.28);cairo_move_to(cr,x,y);pango_cairo_show_layout(cr,p);g_object_unref(p);
}
static void amount(char *s,size_t n,double v) {
    if(v>=1e9) g_snprintf(s,n,"%.1fB",v/1e9);
    else if(v>=1e6) g_snprintf(s,n,"%.1fM",v/1e6);
    else if(v>=1000) g_snprintf(s,n,"%.1fk",v/1000);
    else g_snprintf(s,n,"%.0f",v);
}
static void axes(cairo_t *cr,double width,double height,double maximum) {
    for(int i=0;i<=4;i++) {
        double y=height-38-(height-70)*i/4;char tick[32];amount(tick,sizeof tick,maximum*i/4);
        ink(cr,.88,.93,.94);cairo_move_to(cr,58,y);cairo_line_to(cr,width-16,y);cairo_stroke(cr);text(cr,2,y-8,tick,53);
    }
}
static gboolean draw(GtkWidget *area,cairo_t *cr,gpointer data) {
    const ReportStats *r=data;int kind=GPOINTER_TO_INT(g_object_get_data(G_OBJECT(area),"kind"));
    double w=gtk_widget_get_allocated_width(area),h=gtk_widget_get_allocated_height(area);
    cairo_set_line_width(cr,1);
    if(kind==0) {
        if(!r->patients) {text(cr,20,100,"No patient records yet",(int)w-40);return FALSE;}
        double cx=w*.25,cy=h*.49,radius=MIN(w*.19,h*.32),start=-G_PI/2;
        const double colors[3][3]={{.08,.51,.55},{.96,.65,.24},{.35,.68,.66}};
        for(int i=0;i<3;i++) {
            double end=start+2*G_PI*r->status[i]/r->patients;
            ink(cr,colors[i][0],colors[i][1],colors[i][2]);cairo_set_line_width(cr,radius*.36);cairo_new_sub_path(cr);cairo_arc(cr,cx,cy,radius,start,end);cairo_stroke(cr);start=end;
            cairo_rectangle(cr,w*.52,45+i*52,10,10);cairo_fill(cr);
            char s[100];g_snprintf(s,sizeof s,"%s: %u (%.0f%%)",patient_status_names[i],r->status[i],100.0*r->status[i]/r->patients);text(cr,w*.52+18,40+i*52,s,(int)(w*.48-22));
        }
        char s[32];g_snprintf(s,sizeof s,"%u",r->patients);text(cr,cx-18,cy-12,s,60);
    } else if(kind==3) {
        for(int i=0;i<WARD_COUNT;i++) {
            double y=20+i*53,track=w-145,ratio=ward_capacity[i]?(double)r->occupied[i]/ward_capacity[i]:0;
            text(cr,8,y,ward_names[i],110);ink(cr,.90,.94,.94);cairo_rectangle(cr,125,y+3,track,13);cairo_fill(cr);
            ink(cr,.08,.51,.55);cairo_rectangle(cr,125,y+3,track*MIN(ratio,1),13);cairo_fill(cr);
            char s[64];g_snprintf(s,sizeof s,"%u / %d beds | %.1f%%",r->occupied[i],ward_capacity[i],100*ratio);text(cr,125,y+20,s,(int)track);
        }
        if(!r->beds) text(cr,8,h-22,"No occupied beds",(int)w-16);
    } else {
        int n=kind==1?7:6;double max=0,total=0;
        for(int i=0;i<n;i++) {double v=kind==1?r->daily[i]:r->monthly[i];max=MAX(max,v);total+=v;}
        if(kind==1) max=MAX(4,ceil(max/4)*4);else max=max>0?max*1.15:100;
        axes(cr,w,h,max);
        double slot=(w-78)/n,bottom=h-38,plot=h-70;
        for(int i=0;i<n;i++) {
            double v=kind==1?r->daily[i]:r->monthly[i],x=58+slot*(i+.5),y=bottom-plot*v/max;
            char tick[32];
            if(kind==1) g_snprintf(tick,sizeof tick,"%.2s/%.2s",r->days[i]+8,r->days[i]+5);
            else g_snprintf(tick,sizeof tick,"%.2s/%.2s",r->months[i]+5,r->months[i]+2);
            text(cr,x-20,bottom+8,tick,(int)slot);
            ink(cr,.08,.51,.55);
            if(kind==1) {cairo_rectangle(cr,x-slot*.26,y,slot*.52,bottom-y);cairo_fill(cr);}
            else {
                if(i) {double previous=bottom-plot*r->monthly[i-1]/max;cairo_set_line_width(cr,2.5);cairo_move_to(cr,x-slot,previous);cairo_line_to(cr,x,y);cairo_stroke(cr);}
                cairo_new_sub_path(cr);cairo_arc(cr,x,y,4,0,2*G_PI);cairo_fill(cr);
            }
            if(v>0) {amount(tick,sizeof tick,v);text(cr,x-20,y-20,tick,(int)slot);}
        }
        if(!total) text(cr,70,28,kind==1?"No appointments in this period":"No dated payments in this period",(int)w-90);
    }
    return FALSE;
}
GtkWidget *dashboard_charts(const ReportStats *r) {
    const char *titles[]={"Patients by current status","Appointments | last 7 days","Revenue collected | last 6 months","Bed occupancy by ward"};
    const char *notes[]={"Active patients; removed records excluded","Daily count; cancelled appointments excluded","RWF by payment month; audit-based dates","Occupied beds / configured ward capacity"};
    GtkWidget *grid=gtk_grid_new();gtk_grid_set_column_homogeneous(GTK_GRID(grid),TRUE);
    gtk_grid_set_column_spacing(GTK_GRID(grid),16);gtk_grid_set_row_spacing(GTK_GRID(grid),16);
    for(int i=0;i<4;i++) {
        GtkWidget *panel=gtk_box_new(GTK_ORIENTATION_VERTICAL,6),*area=gtk_drawing_area_new();style(panel,"report-panel");
        gtk_box_pack_start(GTK_BOX(panel),label(titles[i],"section-title"),FALSE,FALSE,0);
        gtk_box_pack_start(GTK_BOX(panel),label(notes[i],"metric-caption"),FALSE,FALSE,0);
        gtk_widget_set_size_request(area,330,250);gtk_widget_set_hexpand(area,TRUE);
        ReportStats *copy=g_memdup2(r,sizeof *r);g_object_set_data_full(G_OBJECT(area),"stats",copy,g_free);g_object_set_data(G_OBJECT(area),"kind",GINT_TO_POINTER(i));
        g_signal_connect(area,"draw",G_CALLBACK(draw),copy);gtk_box_pack_start(GTK_BOX(panel),area,TRUE,TRUE,0);
        if(i==2) {char *s=g_strdup_printf("Payment date unavailable: RWF %.2f. Included in total revenue; excluded from trend.",r->undated);gtk_box_pack_start(GTK_BOX(panel),label(s,"metric-caption"),FALSE,FALSE,0);g_free(s);}
        gtk_grid_attach(GTK_GRID(grid),panel,i%2,i/2,1,1);
    }
    return grid;
}
void dashboard_page(AppContext *ctx,GtkWidget *box) {
    ReportStats r;report_calculate(ctx->store,NULL,&r);
    GtkWidget *scroll=gtk_scrolled_window_new(NULL,NULL),*content=gtk_box_new(GTK_ORIENTATION_VERTICAL,20);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll),GTK_POLICY_NEVER,GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(scroll),content);gtk_box_pack_start(GTK_BOX(box),scroll,TRUE,TRUE,0);
    char *subtitle=g_strdup_printf("Hospital overview | %s | Amounts in RWF",r.today);
    gtk_box_pack_start(GTK_BOX(content),label(subtitle,"metric-caption"),FALSE,FALSE,0);g_free(subtitle);
    gtk_box_pack_start(GTK_BOX(content),dashboard_cards(&r),FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(content),dashboard_charts(&r),FALSE,FALSE,0);
}
