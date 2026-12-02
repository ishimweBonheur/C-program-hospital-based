#include "auth.h"
#include "constants.h"
#include <glib/gstdio.h>
#include <string.h>

int main(void) {
    char *dir=g_dir_make_tmp("hospital-auth-XXXXXX",NULL);
    g_assert_nonnull(dir);
    char *path=g_build_filename(dir,"admin.ini",NULL);
    char error[LONG_TEXT];
    g_assert_false(auth_account_exists(path));
    g_assert_false(auth_create(path,"invalid","long-test-password",error));
    g_assert_false(auth_create(path,"admin@example.com","short",error));
    g_assert_true(auth_create(path,"Admin@Example.com","long-test-password",error));
    g_assert_true(auth_account_exists(path));
    g_assert_false(auth_create(path,"other@example.com","different-password",error));
    g_assert_true(auth_verify(path," admin@EXAMPLE.com ","long-test-password",error));
    g_assert_false(auth_verify(path,"admin@example.com","incorrect-password",error));
    g_assert_false(auth_verify(path,"other@example.com","long-test-password",error));
    g_assert_false(auth_verify(path,"admin@example.com","",error));
    AuthUser admin={0},staff={0},denied={0};
    g_assert_true(auth_signin(path,"admin@example.com","long-test-password",&admin,error));
    g_assert_cmpstr(admin.role,==,"Admin");
    g_assert_true(admin.authenticated);
    g_assert_true(auth_add_user(path,&admin,"Nurse Test","nurse@example.com","123456789","StaffPass123","Staff",error));
    g_assert_false(auth_add_user(path,&admin,"Duplicate","NURSE@example.com","","StaffPass123","Staff",error));
    g_assert_false(auth_add_user(path,&admin,"Invalid role","bad@example.com","","StaffPass123","Owner",error));
    g_assert_true(auth_signin(path,"nurse@example.com","StaffPass123",&staff,error));
    g_assert_cmpstr(staff.role,==,"Staff");
    g_assert_null(auth_users(path,&staff,error));
    g_assert_false(auth_add_user(path,&staff,"Blocked","blocked@example.com","","StaffPass123","Admin",error));
    g_assert_false(auth_set_access(path,&staff,admin.email,false,error));
    g_assert_false(auth_set_access(path,&admin,admin.email,false,error));
    GPtrArray *users=auth_users(path,&admin,error);g_assert_nonnull(users);g_assert_cmpuint(users->len,==,2);g_ptr_array_unref(users);
    g_assert_true(auth_set_access(path,&admin,staff.email,false,error));
    g_assert_false(auth_signin(path,staff.email,"StaffPass123",&denied,error));
    g_assert_false(denied.authenticated);
    g_assert_true(auth_set_access(path,&admin,staff.email,true,error));
    g_assert_true(auth_signin(path,staff.email,"StaffPass123",&staff,error));
    g_assert_true(*staff.last_login!=0);
    char *contents=NULL;
    g_assert_true(g_file_get_contents(path,&contents,NULL,NULL));
    g_assert_null(strstr(contents,"long-test-password"));
    g_free(contents);
    char *path2=g_build_filename(dir,"second.ini",NULL);
    g_assert_true(auth_create(path2,"admin@example.com","long-test-password",error));
    GKeyFile *a=g_key_file_new(),*b=g_key_file_new();
    g_assert_true(g_key_file_load_from_file(a,path,G_KEY_FILE_NONE,NULL));
    g_assert_true(g_key_file_load_from_file(b,path2,G_KEY_FILE_NONE,NULL));
    char *salt1=g_key_file_get_string(a,"admin","salt",NULL),*salt2=g_key_file_get_string(b,"admin","salt",NULL);
    g_assert_cmpstr(salt1,!=,salt2);
    g_free(salt1);g_free(salt2);g_key_file_unref(a);g_key_file_unref(b);
    g_assert_true(g_file_set_contents(path,"broken",-1,NULL));
    g_assert_false(auth_verify(path,"admin@example.com","long-test-password",error));
    g_assert_false(auth_create(path,"admin@example.com","long-test-password",error));
    g_remove(path);g_remove(path2);g_rmdir(dir);
    g_free(path);g_free(path2);g_free(dir);
    g_print("Authentication checks passed: setup, verification, incorrect credentials, unique salts and damaged-account protection.\n");
    return 0;
}
