#ifndef HOSPITAL_AUTH_H
#define HOSPITAL_AUTH_H
#include <gtk/gtk.h>
#include <stdbool.h>
#include "constants.h"
typedef struct {
    char email[255], name[TEXT], phone[TEXT], role[16], last_login[32];
    bool active, authenticated;
} AuthUser;
bool auth_account_exists(const char *path);
bool auth_create(const char *path, const char *email, const char *password, char *error);
bool auth_verify(const char *path, const char *email, const char *password, char *error);
bool auth_login_show(AuthUser *session);
bool auth_signin(const char *path,const char *email,const char *password,AuthUser *session,char *error);
GPtrArray *auth_users(const char *path,const AuthUser *actor,char *error);
bool auth_add_user(const char *path,const AuthUser *actor,const char *name,const char *email,const char *phone,const char *password,const char *role,char *error);
bool auth_set_access(const char *path,const AuthUser *actor,const char *email,bool active,char *error);
#endif
