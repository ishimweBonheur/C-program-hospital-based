#include "app.h"
#include <glib/gstdio.h>
#include <string.h>
static GtkWidget *find(GtkWidget *w,const char *label) {
    if(GTK_IS_BUTTON(w)&&!g_strcmp0(gtk_button_get_label(GTK_BUTTON(w)),label))return w;
    if(GTK_IS_CONTAINER(w)){GList *children=gtk_container_get_children(GTK_CONTAINER(w));GtkWidget *found=NULL;
        for(GList *l=children;l&&!found;l=l->next)found=find(l->data,label);
        g_list_free(children);return found;}
    return NULL;
}
static GtkWidget *search_entry(GtkWidget *w){
    if(GTK_IS_SEARCH_ENTRY(w))return w;
    if(GTK_IS_CONTAINER(w)){GList *children=gtk_container_get_children(GTK_CONTAINER(w));GtkWidget *found=NULL;
        for(GList *l=children;l&&!found;l=l->next)found=search_entry(l->data);
        g_list_free(children);return found;}
    return NULL;
}
static void drain(void){while(gtk_events_pending())gtk_main_iteration();}
int main(int argc,char **argv){
    gtk_init(&argc,&argv);char *cwd=g_get_current_dir();
    char *shot=g_build_filename(cwd,"build/users-page.png",NULL);
    char *csspath=g_build_filename(cwd,"assets/style.css",NULL),*css=NULL;gsize length;
    g_assert_true(g_file_get_contents(csspath,&css,&length,NULL));
    char *temp=g_dir_make_tmp("hospital-users-ui-XXXXXX",NULL);g_assert_nonnull(temp);g_chdir(temp);
    g_mkdir("assets",0700);g_file_set_contents("assets/style.css",css,length,NULL);
    char e[LONG_TEXT];AppContext ctx={0};ctx.store=g_new0(Store,1);
    g_assert_true(auth_create("config/admin.ini","admin@example.com","AdminTest123",e));
    g_assert_true(auth_signin("config/admin.ini","admin@example.com","AdminTest123",&ctx.session,e));
    g_assert_true(auth_add_user("config/admin.ini",&ctx.session,"Hospital Nurse","nurse@example.com","123456789","StaffTest123","Staff",e));
    ctx.page=9;window_activate(NULL,&ctx);drain();
    g_assert_nonnull(find(ctx.window,"Users"));g_assert_nonnull(find(ctx.window,"+ Add user"));
    GtkTreeModel *model=gtk_tree_view_get_model(GTK_TREE_VIEW(ctx.table));
    g_assert_cmpint(gtk_tree_model_iter_n_children(model,NULL),==,2);
    GdkPixbuf *pix=gdk_pixbuf_get_from_window(gtk_widget_get_window(ctx.window),0,0,gtk_widget_get_allocated_width(ctx.window),gtk_widget_get_allocated_height(ctx.window));
    g_assert_nonnull(pix);g_assert_true(gdk_pixbuf_save(pix,shot,"png",NULL,NULL));g_object_unref(pix);
    GtkWidget *search=search_entry(ctx.window);g_assert_nonnull(search);
    gtk_entry_set_text(GTK_ENTRY(search),"nurse");g_assert_cmpint(gtk_tree_model_iter_n_children(model,NULL),==,1);
    gtk_entry_set_text(GTK_ENTRY(search),"missing");g_assert_cmpint(gtk_tree_model_iter_n_children(model,NULL),==,0);
    gtk_entry_set_text(GTK_ENTRY(search),"");g_assert_cmpint(gtk_tree_model_iter_n_children(model,NULL),==,2);
    gtk_widget_destroy(ctx.window);ctx.window=NULL;
    g_assert_true(auth_signin("config/admin.ini","nurse@example.com","StaffTest123",&ctx.session,e));
    ctx.page=9;window_activate(NULL,&ctx);drain();
    g_assert_null(find(ctx.window,"Users"));g_assert_cmpint(ctx.page,==,0);
    gtk_widget_destroy(ctx.window);g_free(ctx.store);
    g_remove("config/admin.ini");g_rmdir("config");g_remove("assets/style.css");g_rmdir("assets");
    g_chdir(cwd);g_rmdir(temp);g_free(temp);g_free(cwd);g_free(csspath);g_free(css);g_free(shot);
    g_print("Users GUI: admin list, search, and staff navigation restrictions passed.\n");return 0;
}
