/*
 * Runtime SQLite adapter for VS Code terminal builds.
 * Windows: load the operating system's winsqlite3.dll using an explicit
 * system-directory path, or an explicitly selected SQLite DLL.
 * Unix: load the system SQLite shared library (for portable test builds).
 *
 * The business / DB layers still call the normal SQLite C API.
 */
#ifdef CMS_DYNAMIC_SQLITE
#include "sqlite_compat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
typedef HMODULE Library;
typedef FARPROC Symbol;
static Library open_library(void) {
    const char *custom = getenv("CMS_SQLITE_DLL");
    if (custom && *custom) return LoadLibraryA(custom);
    char path[MAX_PATH];
    UINT n = GetSystemDirectoryA(path, MAX_PATH);
    static const char dll[] = "\\winsqlite3.dll";
    if (!n || n >= MAX_PATH || n + sizeof dll > MAX_PATH) return NULL;
    memcpy(path + n, dll, sizeof dll);
    return LoadLibraryA(path);
}
static Symbol load_symbol(Library h, const char *name) {return GetProcAddress(h, name);}
static void close_library(Library h) {FreeLibrary(h);}
#else
#include <dlfcn.h>
typedef void *Library;
typedef void *Symbol;
static Library open_library(void) {
    const char *custom = getenv("CMS_SQLITE_DLL");
    if (custom && *custom) return dlopen(custom, RTLD_NOW | RTLD_LOCAL);
    Library h = dlopen("libsqlite3.so.0", RTLD_NOW | RTLD_LOCAL);
    if (!h) h = dlopen("libsqlite3.so", RTLD_NOW | RTLD_LOCAL);
    if (!h) h = dlopen("libsqlite3.dylib", RTLD_NOW | RTLD_LOCAL);
    return h;
}
static Symbol load_symbol(Library h, const char *name) {return dlsym(h, name);}
static void close_library(Library h) {dlclose(h);}
#endif
/* Name, return type, parameters and forwarding arguments. */
#define SQLITE_APIS(X) \
 X(sqlite3_open,int,(const char *p,sqlite3 **d),(p,d)) \
 X(sqlite3_close,int,(sqlite3 *d),(d)) \
 X(sqlite3_errmsg,const char *,(sqlite3 *d),(d)) \
 X(sqlite3_prepare_v2,int,(sqlite3 *d,const char *q,int n,sqlite3_stmt **s,const char **t),(d,q,n,s,t)) \
 X(sqlite3_bind_parameter_count,int,(sqlite3_stmt *s),(s)) \
 X(sqlite3_bind_int64,int,(sqlite3_stmt *s,int i,long long v),(s,i,v)) \
 X(sqlite3_bind_text,int,(sqlite3_stmt *s,int i,const char *v,int n,void(*destructor)(void*)),(s,i,v,n,destructor)) \
 X(sqlite3_bind_null,int,(sqlite3_stmt *s,int i),(s,i)) \
 X(sqlite3_step,int,(sqlite3_stmt *s),(s)) \
 X(sqlite3_finalize,int,(sqlite3_stmt *s),(s)) \
 X(sqlite3_column_count,int,(sqlite3_stmt *s),(s)) \
 X(sqlite3_column_text,const unsigned char *,(sqlite3_stmt *s,int i),(s,i)) \
 X(sqlite3_last_insert_rowid,long long,(sqlite3 *d),(d)) \
 X(sqlite3_changes,int,(sqlite3 *d),(d)) \
 X(sqlite3_busy_timeout,int,(sqlite3 *d,int ms),(d,ms))

#define DECLARE(name,ret,params,args) static ret (*p_##name) params;
SQLITE_APIS(DECLARE)
#undef DECLARE

static Library sqlite_library;
int cms_sqlite_load(char *error, size_t error_size) {
    if (sqlite_library) return 1;
    Library h = open_library();
    if (!h) {
#ifdef _WIN32
        snprintf(error,error_size,"Cannot load system winsqlite3.dll. Set CMS_SQLITE_DLL to the full path of a trusted SQLite DLL matching GCC architecture (Windows error %lu).",(unsigned long)GetLastError());
#else
        snprintf(error,error_size,"Cannot load SQLite runtime shared library. Set CMS_SQLITE_DLL to a trusted SQLite library.");
#endif
        return 0;
    }
#define LOAD(name,ret,params,args) do { \
        Symbol symbol = load_symbol(h,#name); \
        if (!symbol || sizeof(symbol) != sizeof(p_##name)) { \
            snprintf(error,error_size,"SQLite runtime is missing compatible symbol %s",#name); \
            close_library(h); return 0; \
        } \
        memcpy(&p_##name,&symbol,sizeof(p_##name)); \
    } while(0);
    SQLITE_APIS(LOAD)
#undef LOAD
    sqlite_library = h;
    return 1;
}

/* sqlite_library is retained for the process lifetime, so the pointers remain valid. */
#define FORWARD(name,ret,params,args) ret name params {return p_##name args;}
SQLITE_APIS(FORWARD)
#undef FORWARD
#else
typedef int cms_sqlite_dynamic_not_used;
#endif
