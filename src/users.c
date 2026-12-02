#include "app.h"
#include <string.h>

static void add_user(AppContext *ctx) {
    if(!ctx->session.authenticated||strcmp(ctx->session.role,"Admin"))return;
    GtkWidget *d=gtk_dialog_new_with_buttons("Add hospital user",GTK_WINDOW(ctx->window),GTK_DIALOG_MODAL|GTK_DIALOG_DESTROY_WITH_PARENT,"Cancel",GTK_RESPONSE_CANCEL,"Create user",GTK_RESPONSE_ACCEPT,NULL);
    GtkWidget *grid=gtk_grid_new();gtk_container_set_border_width(GTK_CONTAINER(grid),24);
    gtk_grid_set_row_spacing(GTK_GRID(grid),12);gtk_grid_set_column_spacing(GTK_GRID(grid),18);
    gtk_box_pack_start(GTK_BOX(gtk_dialog_get_content_area(GTK_DIALOG(d))),grid,TRUE,TRUE,0);
    const char *labels[]={"Full name","Email","Phone (optional)","Password","Role"};GtkWidget *input[5];
    for(int i=0;i<5;i++){
        GtkWidget *label=gtk_label_new(labels[i]);gtk_widget_set_halign(label,GTK_ALIGN_START);
        gtk_grid_attach(GTK_GRID(grid),label,0,i,1,1);
        if(i==4){input[i]=gtk_combo_box_text_new();gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(input[i]),"Staff");gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(input[i]),"Admin");gtk_combo_box_set_active(GTK_COMBO_BOX(input[i]),0);}
        else {input[i]=gtk_entry_new();gtk_entry_set_max_length(GTK_ENTRY(input[i]),i==1?254:i==3?1024:TEXT-1);}
        gtk_widget_set_size_request(input[i],300,-1);gtk_grid_attach(GTK_GRID(grid),input[i],1,i,1,1);
    }
    gtk_entry_set_visibility(GTK_ENTRY(input[3]),FALSE);
    gtk_entry_set_input_purpose(GTK_ENTRY(input[1]),GTK_INPUT_PURPOSE_EMAIL);
    gtk_entry_set_input_purpose(GTK_ENTRY(input[3]),GTK_INPUT_PURPOSE_PASSWORD);
    GtkWidget *hint=gtk_label_new("Staff can use hospital records. Admins also manage users.\nNew accounts have access immediately. Password: at least 8 characters.");
    gtk_label_set_line_wrap(GTK_LABEL(hint),TRUE);gtk_grid_attach(GTK_GRID(grid),hint,0,5,2,1);
    GtkWidget *error=gtk_label_new("");gtk_style_context_add_class(gtk_widget_get_style_context(error),"login-error");gtk_label_set_line_wrap(GTK_LABEL(error),TRUE);gtk_grid_attach(GTK_GRID(grid),error,0,6,2,1);
    gtk_widget_show_all(d);
    while(gtk_dialog_run(GTK_DIALOG(d))==GTK_RESPONSE_ACCEPT){
        char e[LONG_TEXT];char *role=gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(input[4]));
        bool ok=auth_add_user("config/admin.ini",&ctx->session,gtk_entry_get_text(GTK_ENTRY(input[0])),gtk_entry_get_text(GTK_ENTRY(input[1])),gtk_entry_get_text(GTK_ENTRY(input[2])),gtk_entry_get_text(GTK_ENTRY(input[3])),role,e);
        g_free(role);if(ok){gtk_widget_destroy(d);app_refresh(ctx);return;}
        gtk_label_set_text(GTK_LABEL(error),e);
    }
    gtk_widget_destroy(d);
}
static void access_change(AppContext *ctx,bool active){
    char *email=ui_selected(ctx);if(!*email){g_free(email);dialog_message(ctx,true,"Select a user first.");return;}
    char *prompt=g_strdup_printf("%s hospital access for %s?",active?"Grant":"Revoke",email);
    if(dialog_confirm(ctx,prompt)){
        char e[LONG_TEXT];bool ok=auth_set_access("config/admin.ini",&ctx->session,email,active,e);
        if(ok)app_refresh(ctx);else dialog_message(ctx,true,e);
    }
    g_free(prompt);g_free(email);
}
static void grant_access(AppContext *ctx){access_change(ctx,true);}
static void revoke_access(AppContext *ctx){access_change(ctx,false);}
static void refresh_users(AppContext *ctx){app_refresh(ctx);}
static void search_users(GtkEditable *entry,gpointer data){
    AppContext *ctx=data;const char *query=gtk_entry_get_text(GTK_ENTRY(entry));
    GtkTreeModel *model=gtk_tree_view_get_model(GTK_TREE_VIEW(ctx->table));gtk_list_store_clear(GTK_LIST_STORE(model));
    char e[LONG_TEXT];GPtrArray *users=auth_users("config/admin.ini",&ctx->session,e);if(!users)return;
    char *needle=g_utf8_casefold(query,-1);
    for(guint i=0;i<users->len;i++){
        AuthUser *u=g_ptr_array_index(users,i);char *text=g_strconcat(u->name," ",u->email," ",u->role," ",u->active?"Active":"Disabled",NULL);char *haystack=g_utf8_casefold(text,-1);
        if(strstr(haystack,needle)){
            const char *row[]={u->email,u->name,u->role,*u->phone?u->phone:"—",u->active?"Active":"Disabled",*u->last_login?u->last_login:"Never"};
            ui_row(GTK_LIST_STORE(model),row,u->active?"#123c46":"#7b858a",PANGO_WEIGHT_NORMAL);
        }g_free(text);g_free(haystack);
    }
    g_free(needle);g_ptr_array_unref(users);
}
void users_page(AppContext *ctx,GtkWidget *box){
    char e[LONG_TEXT];GPtrArray *users=auth_users("config/admin.ini",&ctx->session,e);
    if(!users){gtk_box_pack_start(GTK_BOX(box),gtk_label_new(e),FALSE,FALSE,0);return;}
    g_ptr_array_unref(users);
    GtkWidget *intro=gtk_label_new("Manage hospital accounts, roles and access. Only administrators can open this page.");gtk_widget_set_halign(intro,GTK_ALIGN_START);gtk_box_pack_start(GTK_BOX(box),intro,FALSE,FALSE,0);
    GtkWidget *bar=ui_toolbar(box);ui_button(bar,"+ Add user",add_user,ctx);
    GList *buttons=gtk_container_get_children(GTK_CONTAINER(bar));
    gtk_style_context_add_class(gtk_widget_get_style_context(buttons->data),"login-submit");g_list_free(buttons);
    ui_button(bar,"Grant access",grant_access,ctx);ui_button(bar,"Revoke access",revoke_access,ctx);ui_button(bar,"Refresh",refresh_users,ctx);
    GtkWidget *search=gtk_search_entry_new();gtk_entry_set_placeholder_text(GTK_ENTRY(search),"Search users, roles or status…");gtk_box_pack_end(GTK_BOX(bar),search,TRUE,TRUE,0);
    const char *columns[]={"Email","User","Role","Phone","Status","Last login"};ui_table(ctx,box,columns,G_N_ELEMENTS(columns));
    g_signal_connect(search,"changed",G_CALLBACK(search_users),ctx);search_users(GTK_EDITABLE(search),ctx);
}
