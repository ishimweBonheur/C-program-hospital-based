#include "app.h"
#include "window.h"
#include "../storage/storage.h"
#include <string.h>
#ifdef G_OS_WIN32
#include <windows.h>
#endif
int app_run(int argc,char **argv) {
#ifdef G_OS_WIN32
    /* Windows has no required D-Bus service. Use an OS handle to prevent two
     * processes from independently overwriting this folder's patient records. */
    char *cwd=g_get_current_dir();
    char *folder_key=g_ascii_strdown(cwd,-1);
    char *hash=g_compute_checksum_for_string(G_CHECKSUM_SHA256,folder_key,-1);
    char *name=g_strconcat("Local\\Hospital-",hash,NULL);
    HANDLE lock=CreateMutexA(NULL,FALSE,name);
    DWORD lock_error=GetLastError();
    g_free(name);g_free(hash);g_free(folder_key);g_free(cwd);
    if(!lock || lock_error==ERROR_ALREADY_EXISTS) {
        if(lock)CloseHandle(lock);
        const char *message="Hospital is already open for this folder, or its application lock is unavailable.";
        g_printerr("%s\n",message);
        if(gtk_init_check(NULL,NULL)) {
            GtkWidget *dialog=gtk_message_dialog_new(NULL,GTK_DIALOG_MODAL,GTK_MESSAGE_ERROR,GTK_BUTTONS_CLOSE,"%s",message);
            gtk_dialog_run(GTK_DIALOG(dialog));gtk_widget_destroy(dialog);
        }
        return 1;
    }
    g_setenv("DBUS_SESSION_BUS_ADDRESS","disabled:",FALSE);
#endif
    AppContext ctx= {
        0
    };
    ctx.store=g_new0(Store,1);
    if(argc==2&&!strcmp(argv[1],"--smoke-test")) {
        ctx.smoke=TRUE;
        argc=1;
    }
    char error[LONG_TEXT];
    if(!storage_load(ctx.store,"data",error)) {
        g_printerr("%s\n",error);
        if(gtk_init_check(NULL,NULL)) {
            GtkWidget *d=gtk_message_dialog_new(NULL,GTK_DIALOG_MODAL,GTK_MESSAGE_ERROR,GTK_BUTTONS_CLOSE,"Cannot load hospital records: %s",error);
            gtk_dialog_run(GTK_DIALOG(d));
            gtk_widget_destroy(d);
        }
        g_free(ctx.store);
#ifdef G_OS_WIN32
        CloseHandle(lock);
#endif
        return 1;
    }
    GtkApplication *app=gtk_application_new("com.hospital.management",G_APPLICATION_NON_UNIQUE);
    g_signal_connect(app,"activate",G_CALLBACK(window_activate),&ctx);
    int status=g_application_run(G_APPLICATION(app),argc,argv);
    g_object_unref(app);
    g_free(ctx.store);
#ifdef G_OS_WIN32
    CloseHandle(lock);
#endif
    return status;
}
