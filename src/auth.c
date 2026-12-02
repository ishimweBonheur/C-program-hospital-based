#include "auth.h"
#include "constants.h"
#include <glib/gstdio.h>
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <string.h>

#define ITERATIONS 600000
static bool reject(char *error, const char *message) {
    g_strlcpy(error, message, LONG_TEXT);
    return false;
}
bool auth_account_exists(const char *path) {
    /* A broken or unreadable account must never enable account replacement. */
    return g_file_test(path, G_FILE_TEST_EXISTS) || g_file_test(path, G_FILE_TEST_IS_SYMLINK);
}
static char *normalize(const char *email) {
    char *copy=g_ascii_strdown(email,-1);
    return g_strstrip(copy);
}
static bool derive(const char *password,const unsigned char *salt,unsigned char hash[32]) {
    return PKCS5_PBKDF2_HMAC(password,(int)strlen(password),salt,16,ITERATIONS,EVP_sha256(),32,hash)==1;
}

static bool save_accounts(GKeyFile *key,const char *path,char *error) {
    gsize length; char *data=g_key_file_to_data(key,&length,NULL);
    char *dir=g_path_get_dirname(path); GError *ge=NULL;
    bool ok=g_mkdir_with_parents(dir,0700)==0;
    if(ok) ok=g_file_set_contents_full(path,data,length,G_FILE_SET_CONTENTS_CONSISTENT|G_FILE_SET_CONTENTS_DURABLE,0600,&ge);
    if(!ok) reject(error,"Could not save accounts. Check folder permissions.");
    g_clear_error(&ge);g_free(data);g_free(dir);return ok;
}
static char *find_group(GKeyFile *key,const char *email) {
    char *candidate=normalize(email),*found=NULL;
    gsize count;char **groups=g_key_file_get_groups(key,&count);
    for(gsize i=0;i<count;i++) {
        char *user=g_key_file_get_string(key,groups[i],"email",NULL);
        if(user&&!g_ascii_strcasecmp(user,candidate)) found=g_strdup(groups[i]);
        g_free(user);if(found)break;
    }
    g_strfreev(groups);g_free(candidate);return found;
}
static void read_user(GKeyFile *key,const char *group,AuthUser *user) {
    memset(user,0,sizeof *user);
    const char *fields[]={"email","name","phone","role","last_login"};
    char *dest[]={user->email,user->name,user->phone,user->role,user->last_login};
    size_t sizes[]={sizeof user->email,sizeof user->name,sizeof user->phone,sizeof user->role,sizeof user->last_login};
    for(int i=0;i<5;i++){char *v=g_key_file_get_string(key,group,fields[i],NULL);if(v)g_strlcpy(dest[i],v,sizes[i]);g_free(v);}
    /* Upgrade accounts created by the original single-administrator version. */
    if(!strcmp(group,"admin")&&!g_key_file_has_key(key,group,"role",NULL))g_strlcpy(user->role,"Admin",sizeof user->role);
    if(!*user->name)g_strlcpy(user->name,user->email,sizeof user->name);
    user->active=g_key_file_has_key(key,group,"active",NULL)?g_key_file_get_boolean(key,group,"active",NULL):!strcmp(group,"admin");
}
static GKeyFile *load_accounts(const char *path,char *error) {
    GKeyFile *key=g_key_file_new();
    if(!g_key_file_load_from_file(key,path,G_KEY_FILE_NONE,NULL)) {
        g_key_file_unref(key);reject(error,"Cannot read accounts. Restore the account backup.");return NULL;
    }
    return key;
}
static bool admin_allowed(GKeyFile *key,const AuthUser *actor,char *error) {
    if(!actor||!actor->authenticated)return reject(error,"Administrator access is required.");
    char *group=find_group(key,actor->email);AuthUser current={0};
    if(group)read_user(key,group,&current);
    g_free(group);
    return (current.active&&!strcmp(current.role,"Admin"))||reject(error,"Administrator access is required.");
}
static bool write_user(GKeyFile *key,const char *group,const char *name,const char *email,const char *phone,const char *password,const char *role,char *error) {
    char *user=normalize(email);const char *at=strchr(user,'@');
    if(!at||at==user||!strchr(at+1,'.')||strpbrk(user," \t\r\n")||strlen(user)>254) {
        g_free(user);return reject(error,"Enter a valid email address.");
    }
    if(!*name||strlen(name)>=TEXT||strlen(phone)>=TEXT||(!strcmp(role,"Admin")?false:strcmp(role,"Staff")!=0)) {
        g_free(user);return reject(error,"Enter a name, valid phone length and an Admin or Staff role.");
    }
    if(strlen(password)<8||strlen(password)>1024) {
        g_free(user);return reject(error,"Use a password between 8 and 1024 characters.");
    }
    unsigned char salt[16],hash[32];
    if(RAND_bytes(salt,sizeof salt)!=1||!derive(password,salt,hash)) {
        g_free(user);return reject(error,"Unable to securely create the account.");
    }
    char *salt64=g_base64_encode(salt,sizeof salt),*hash64=g_base64_encode(hash,sizeof hash);
    g_key_file_set_string(key,group,"email",user);g_key_file_set_string(key,group,"name",name);
    g_key_file_set_string(key,group,"phone",phone);g_key_file_set_string(key,group,"role",role);
    g_key_file_set_boolean(key,group,"active",TRUE);
    g_key_file_set_string(key,group,"salt",salt64);g_key_file_set_string(key,group,"hash",hash64);
    g_key_file_set_integer(key,group,"version",1);
    OPENSSL_cleanse(hash,sizeof hash);g_free(user);g_free(salt64);g_free(hash64);return true;
}
bool auth_create(const char *path,const char *email,const char *password,char *error) {
    if(auth_account_exists(path))return reject(error,"An administrator account already exists. Sign in instead.");
    GKeyFile *key=g_key_file_new();
    bool ok=write_user(key,"admin","Hospital Administrator",email,"",password,"Admin",error)&&save_accounts(key,path,error);
    g_key_file_unref(key);return ok;
}
bool auth_add_user(const char *path,const AuthUser *actor,const char *name,const char *email,const char *phone,const char *password,const char *role,char *error) {
    GKeyFile *key=load_accounts(path,error);if(!key)return false;
    bool ok=admin_allowed(key,actor,error);char *exists=find_group(key,email);
    if(ok&&exists)ok=reject(error,"This email already has an account.");
    char *uuid=g_uuid_string_random(),*group=g_strconcat("user-",uuid,NULL);
    if(ok)ok=write_user(key,group,name,email,phone,password,role,error)&&save_accounts(key,path,error);
    g_free(exists);g_free(uuid);g_free(group);g_key_file_unref(key);return ok;
}
GPtrArray *auth_users(const char *path,const AuthUser *actor,char *error) {
    GKeyFile *key=load_accounts(path,error);if(!key)return NULL;
    if(!admin_allowed(key,actor,error)){g_key_file_unref(key);return NULL;}
    GPtrArray *users=g_ptr_array_new_with_free_func(g_free);
    gsize count;char **groups=g_key_file_get_groups(key,&count);
    for(gsize i=0;i<count;i++) {if(!g_key_file_has_key(key,groups[i],"email",NULL))continue;
        AuthUser *u=g_new0(AuthUser,1);read_user(key,groups[i],u);g_ptr_array_add(users,u);}
    g_strfreev(groups);g_key_file_unref(key);return users;
}
bool auth_set_access(const char *path,const AuthUser *actor,const char *email,bool active,char *error) {
    GKeyFile *key=load_accounts(path,error);if(!key)return false;
    bool ok=admin_allowed(key,actor,error);char *group=find_group(key,email);
    if(ok&&!group)ok=reject(error,"User not found.");
    char *candidate=normalize(email);
    if(ok&&!active&&!strcmp(actor->email,candidate))ok=reject(error,"You cannot revoke your own access.");
    if(ok){g_key_file_set_boolean(key,group,"active",active);ok=save_accounts(key,path,error);}
    g_free(candidate);g_free(group);g_key_file_unref(key);return ok;
}
bool auth_signin(const char *path,const char *email,const char *password,AuthUser *session,char *error) {
    char *candidate=normalize(email);
    memset(session,0,sizeof *session);
    GKeyFile *key=load_accounts(path,error);if(!key){g_free(candidate);return false;}
    char *group=find_group(key,candidate);g_free(candidate);
    char *salt64=group?g_key_file_get_string(key,group,"salt",NULL):NULL;
    char *hash64=group?g_key_file_get_string(key,group,"hash",NULL):NULL;
    int version=group?g_key_file_get_integer(key,group,"version",NULL):0;
    gsize ns=0,nh=0;
    unsigned char *salt=salt64?g_base64_decode(salt64,&ns):NULL;
    unsigned char *expected=hash64?g_base64_decode(hash64,&nh):NULL;
    unsigned char actual[32]={0};AuthUser user={0};if(group)read_user(key,group,&user);
    bool ok=version==1&&ns==16&&nh==32&&strlen(password)<=1024&&derive(password,salt,actual)&&CRYPTO_memcmp(expected,actual,32)==0&&user.active&&(!strcmp(user.role,"Admin")||!strcmp(user.role,"Staff"));
    if(ok) {
        GDateTime *now=g_date_time_new_now_local();char *stamp=g_date_time_format(now,"%Y-%m-%d %H:%M:%S");
        g_key_file_set_string(key,group,"last_login",stamp);g_strlcpy(user.last_login,stamp,sizeof user.last_login);
        ok=save_accounts(key,path,error);if(ok){*session=user;session->authenticated=true;}
        g_free(stamp);g_date_time_unref(now);
    } else reject(error,"Email or password is incorrect, or access has been revoked.");
    OPENSSL_cleanse(actual,sizeof actual);g_free(group);g_free(salt64);g_free(hash64);g_free(salt);g_free(expected);g_key_file_unref(key);return ok;
}
bool auth_verify(const char *path,const char *email,const char *password,char *error) {
    AuthUser session;return auth_signin(path,email,password,&session,error);
}

static GtkWidget *caption(const char *text,const char *style) {
    GtkWidget *label=gtk_label_new(text);
    gtk_widget_set_halign(label,GTK_ALIGN_START);
    gtk_label_set_line_wrap(GTK_LABEL(label),TRUE);
    if(style) gtk_style_context_add_class(gtk_widget_get_style_context(label),style);
    return label;
}
static void submit(GtkButton *button,gpointer dialog) {
    (void)button;
    gtk_dialog_response(GTK_DIALOG(dialog),GTK_RESPONSE_ACCEPT);
}
bool auth_login_show(AuthUser *session) {
    memset(session,0,sizeof *session);
    if(!gtk_init_check(NULL,NULL)) return false;
    const char *path="config/admin.ini";
    bool setup=!auth_account_exists(path),ok=false;
    GtkCssProvider *css=gtk_css_provider_new();
    gtk_css_provider_load_from_path(css,"assets/style.css",NULL);
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(),GTK_STYLE_PROVIDER(css),GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    g_object_unref(css);
    GtkWidget *dialog=gtk_dialog_new();
    gtk_window_set_title(GTK_WINDOW(dialog),"Hospital Management • Sign in");
    gtk_window_set_default_size(GTK_WINDOW(dialog),760,700);
    gtk_window_set_position(GTK_WINDOW(dialog),GTK_WIN_POS_CENTER);
    GtkWidget *outer=gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    GtkWidget *card=gtk_box_new(GTK_ORIENTATION_VERTICAL,14);
    gtk_widget_set_halign(card,GTK_ALIGN_CENTER);gtk_widget_set_valign(card,GTK_ALIGN_CENTER);
    gtk_widget_set_hexpand(card,TRUE);gtk_widget_set_vexpand(card,TRUE);
    gtk_widget_set_size_request(card,500,-1);
    gtk_style_context_add_class(gtk_widget_get_style_context(card),"login-card");
    gtk_container_set_border_width(GTK_CONTAINER(outer),32);
    gtk_box_pack_start(GTK_BOX(outer),card,TRUE,TRUE,0);
    gtk_box_pack_start(GTK_BOX(card),caption("HOSPITAL MANAGEMENT","login-brand"),FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(card),caption(setup?"Set up your hospital":"Welcome back","login-title"),FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(card),caption(setup?"Create your administrator account to get started.":"Sign in to manage your hospital.","login-subtitle"),FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(card),caption("Email",NULL),FALSE,FALSE,0);
    GtkWidget *email=gtk_entry_new();gtk_entry_set_max_length(GTK_ENTRY(email),254);
    gtk_entry_set_input_purpose(GTK_ENTRY(email),GTK_INPUT_PURPOSE_EMAIL);
    gtk_box_pack_start(GTK_BOX(card),email,FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(card),caption("Password",NULL),FALSE,FALSE,0);
    GtkWidget *password=gtk_entry_new();gtk_entry_set_visibility(GTK_ENTRY(password),FALSE);
    gtk_entry_set_max_length(GTK_ENTRY(password),1024);
    gtk_entry_set_input_purpose(GTK_ENTRY(password),GTK_INPUT_PURPOSE_PASSWORD);
    gtk_entry_set_activates_default(GTK_ENTRY(password),TRUE);
    gtk_box_pack_start(GTK_BOX(card),password,FALSE,FALSE,0);
    GtkWidget *confirm=NULL;
    if(setup) {
        gtk_box_pack_start(GTK_BOX(card),caption("Confirm password",NULL),FALSE,FALSE,0);
        confirm=gtk_entry_new();gtk_entry_set_visibility(GTK_ENTRY(confirm),FALSE);
        gtk_entry_set_max_length(GTK_ENTRY(confirm),1024);gtk_entry_set_activates_default(GTK_ENTRY(confirm),TRUE);
        gtk_box_pack_start(GTK_BOX(card),confirm,FALSE,FALSE,0);
    }
    GtkWidget *error=caption("","login-error");gtk_label_set_max_width_chars(GTK_LABEL(error),48);
    gtk_box_pack_start(GTK_BOX(card),error,FALSE,FALSE,0);
    GtkWidget *button=gtk_button_new_with_label(setup?"Create administrator account":"Sign in");
    gtk_style_context_add_class(gtk_widget_get_style_context(button),"login-submit");
    gtk_widget_set_halign(button,GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(card),button,FALSE,FALSE,0);
    g_signal_connect(button,"clicked",G_CALLBACK(submit),dialog);
    gtk_widget_set_can_default(button,TRUE);gtk_widget_grab_default(button);
    gtk_box_pack_start(GTK_BOX(card),caption(setup?"Choose a password of at least 8 characters.":"Use the account provided by your hospital administrator.","login-subtitle"),FALSE,FALSE,4);
    gtk_widget_show_all(dialog);
    unsigned failures=0;
    while(gtk_dialog_run(GTK_DIALOG(dialog))==GTK_RESPONSE_ACCEPT) {
        const char *pass=gtk_entry_get_text(GTK_ENTRY(password));
        char message[LONG_TEXT]="";
        if(setup&&strcmp(pass,gtk_entry_get_text(GTK_ENTRY(confirm)))) reject(message,"Passwords do not match.");
        else {
            if(setup) ok=auth_create(path,gtk_entry_get_text(GTK_ENTRY(email)),pass,message);
            else ok=true;
            if(ok) ok=auth_signin(path,gtk_entry_get_text(GTK_ENTRY(email)),pass,session,message);
        }
        if(ok) break;
        gtk_label_set_text(GTK_LABEL(error),message);
        gtk_entry_set_text(GTK_ENTRY(password),"");
        if(confirm) gtk_entry_set_text(GTK_ENTRY(confirm),"");
        if(!setup&&++failures>=5) { gtk_label_set_text(GTK_LABEL(error),"Too many attempts. Close this window and try again later.");gtk_widget_set_sensitive(button,FALSE);gtk_entry_set_activates_default(GTK_ENTRY(password),FALSE); }
    }
    gtk_widget_destroy(dialog);
    return ok;
}
