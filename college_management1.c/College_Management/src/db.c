#include "db.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef CMS_MYSQL
#include <mysql.h>
#else
#include "sqlite_compat.h"
#endif

static void fail(Db *d,const char *msg){
    d->failed=1; snprintf(d->error,sizeof d->error,"%s",msg?msg:"database error");
}
static char *copystr(const char *s){
    if(!s)return NULL;
    size_t n=strlen(s)+1; char *p=malloc(n);
    if(p)memcpy(p,s,n);
    return p;
}
void rows_free(Rows *r){
    if(!r)return;
    for(size_t i=0;i<r->rows;i++){for(size_t j=0;j<r->cols;j++)free(r->v[i][j]);free(r->v[i]);}
    free(r->v); memset(r,0,sizeof *r);
}
static int append(Rows *r,const char **v){
    if(!r)return 1;
    char ***p=realloc(r->v,(r->rows+1)*sizeof *p);
    if(!p)return 0;
    r->v=p;
    char **row=calloc(r->cols,sizeof *row);
    if(!row)return 0;
    r->v[r->rows++]=row;
    for(size_t j=0;j<r->cols;j++)if(v[j] && !(row[j]=copystr(v[j])))return 0;
    return 1;
}
const char *str(const Rows *r,size_t i,size_t j){
    return r && i<r->rows && j<r->cols && r->v[i][j] ? r->v[i][j] : "";
}
long long cell(const Rows *r,size_t i,size_t j){return atoll(str(r,i,j));}
#ifdef CMS_MYSQL
static const char *env(const char *key,const char *def){const char *s=getenv(key);return s?s:def;}
int db_open(Db *d,const char *unused){
    (void)unused; memset(d,0,sizeof *d);
    MYSQL *m=mysql_init(NULL);
    if(!m){fail(d,"mysql_init failed");return 0;}
    d->conn=m;
    unsigned int timeout=5;
    mysql_options(m,MYSQL_OPT_CONNECT_TIMEOUT,&timeout);
    if(!mysql_real_connect(m,env("CMS_DB_HOST","127.0.0.1"),env("CMS_DB_USER","college_app"),
        env("CMS_DB_PASSWORD",""),env("CMS_DB_NAME","college_lab"),
        (unsigned)atoi(env("CMS_DB_PORT","3306")),NULL,0)){
        fail(d,mysql_error(m));mysql_close(m);d->conn=NULL;return 0;
    }
    mysql_set_character_set(m,"utf8mb4");return 1;
}
void db_close(Db *d){if(d->conn)mysql_close(d->conn);d->conn=NULL;}
int db_run(Db *d,const char *q,const Arg *a,size_t n,Rows *r){
    if(r)memset(r,0,sizeof *r);
    if(!d->conn){fail(d,"connection closed");return 0;}
    MYSQL_STMT *st=mysql_stmt_init(d->conn);
    if(!st){fail(d,"statement allocation");return 0;}
    MYSQL_BIND *in=NULL,*out=NULL;MYSQL_RES *meta=NULL;
    unsigned long *lens=NULL;char (*buf)[1024]=NULL;const char **vals=NULL;
    typedef __typeof__(*(((MYSQL_BIND*)0)->is_null)) BindBool;
    BindBool *nulls=NULL,*errors=NULL;
    int good=0;
    if(mysql_stmt_prepare(st,q,(unsigned long)strlen(q)))goto bad;
    if(mysql_stmt_param_count(st)!=n){fail(d,"parameter count mismatch");goto done;}
    if(n){
        in=calloc(n,sizeof *in);if(!in)goto oom;
        for(size_t i=0;i<n;i++){
            if(a[i].kind==1){in[i].buffer_type=MYSQL_TYPE_LONGLONG;in[i].buffer=(void*)&a[i].i;}
            else if(a[i].kind==2 && a[i].s){in[i].buffer_type=MYSQL_TYPE_STRING;in[i].buffer=(void*)a[i].s;in[i].buffer_length=(unsigned long)strlen(a[i].s);}
            else in[i].buffer_type=MYSQL_TYPE_NULL;
        }
        if(mysql_stmt_bind_param(st,in))goto bad;
    }
    if(mysql_stmt_execute(st))goto bad;
    d->last_id=(long long)mysql_stmt_insert_id(st);d->changes=(long long)mysql_stmt_affected_rows(st);
    meta=mysql_stmt_result_metadata(st);
    if(meta){
        size_t cols=mysql_num_fields(meta);
        if(r)r->cols=cols;
        out=calloc(cols,sizeof *out);buf=calloc(cols,sizeof *buf);lens=calloc(cols,sizeof *lens);
        nulls=calloc(cols,sizeof *nulls);errors=calloc(cols,sizeof *errors);vals=calloc(cols,sizeof *vals);
        if(!out||!buf||!lens||!nulls||!errors||!vals)goto oom;
        for(size_t j=0;j<cols;j++){
            out[j].buffer_type=MYSQL_TYPE_STRING;out[j].buffer=buf[j];out[j].buffer_length=sizeof buf[j];
            out[j].length=&lens[j];out[j].is_null=&nulls[j];out[j].error=&errors[j];
        }
        if(mysql_stmt_bind_result(st,out)||mysql_stmt_store_result(st))goto bad;
        int rc;
        while((rc=mysql_stmt_fetch(st))==0){
            for(size_t j=0;j<cols;j++){buf[j][lens[j]<1024?lens[j]:1023]=0;vals[j]=nulls[j]?NULL:buf[j];}
            if(!append(r,vals))goto oom;
        }
        if(rc!=MYSQL_NO_DATA){fail(d,"result fetch failed or value too long");goto done;}
    }
    good=1;goto done;
oom:fail(d,"out of memory");goto done;
bad:fail(d,mysql_stmt_error(st));
done:
    if(meta)mysql_free_result(meta);
    mysql_stmt_close(st);free(in);free(out);free(buf);free(lens);free(nulls);free(errors);free(vals);
    if(!good)rows_free(r);
    return good;
}
#else
int db_open(Db *d,const char *path){
    memset(d,0,sizeof *d);sqlite3 *s=NULL;
#ifdef CMS_DYNAMIC_SQLITE
    if(!cms_sqlite_load(d->error,sizeof d->error)){d->failed=1;return 0;}
#endif
    if(sqlite3_open(path?path:"college_lab.db",&s)!=SQLITE_OK){fail(d,s?sqlite3_errmsg(s):"SQLite open failed");if(s)sqlite3_close(s);return 0;}
    d->conn=s;sqlite3_busy_timeout(s,5000);
    return RAW(d,"PRAGMA foreign_keys=ON");
}
void db_close(Db *d){if(d->conn)sqlite3_close(d->conn);d->conn=NULL;}
int db_run(Db *d,const char *q,const Arg *a,size_t n,Rows *r){
    if(r)memset(r,0,sizeof *r);
    if(!d->conn){fail(d,"connection closed");return 0;}
    sqlite3 *s=d->conn;sqlite3_stmt *st=NULL;int good=0;
    if(sqlite3_prepare_v2(s,q,-1,&st,NULL)!=SQLITE_OK)goto bad;
    if((size_t)sqlite3_bind_parameter_count(st)!=n){fail(d,"parameter count mismatch");goto done;}
    for(size_t i=0;i<n;i++){
        int rc=a[i].kind==1?sqlite3_bind_int64(st,(int)i+1,a[i].i):
            a[i].kind==2 && a[i].s?sqlite3_bind_text(st,(int)i+1,a[i].s,-1,SQLITE_TRANSIENT):sqlite3_bind_null(st,(int)i+1);
        if(rc!=SQLITE_OK)goto bad;
    }
    int cols=sqlite3_column_count(st),rc;
    if(r)r->cols=(size_t)cols;
    while((rc=sqlite3_step(st))==SQLITE_ROW){
        if(r){const char **v=calloc((size_t)cols,sizeof *v);if(!v){fail(d,"out of memory");goto done;}
            for(int i=0;i<cols;i++)v[i]=(const char*)sqlite3_column_text(st,i);
            int ok=append(r,v);free(v);if(!ok){fail(d,"out of memory");goto done;}}
    }
    if(rc!=SQLITE_DONE)goto bad;
    d->last_id=sqlite3_last_insert_rowid(s);d->changes=sqlite3_changes(s);good=1;goto done;
bad:fail(d,sqlite3_errmsg(s));
done:if(st)sqlite3_finalize(st);if(!good)rows_free(r);return good;
}
#endif
long long db_scalar(Db *d,const char *q,const Arg *a,size_t n){
    Rows r={0};long long x=0;if(db_run(d,q,a,n,&r))x=cell(&r,0,0);rows_free(&r);return x;
}
int db_file(Db *d,const char *path){
    FILE *f=fopen(path,"r");if(!f){fail(d,"SQL file missing");return 0;}
    char line[16384],stmt[65536]="";int good=1;
    while(fgets(line,sizeof line,f)){
        if(!strncmp(line,"--",2))continue;
        if(strlen(stmt)+strlen(line)>=sizeof stmt){fail(d,"SQL statement too long");good=0;break;}
        strcat(stmt,line);
        if(strchr(line,';')){if(!RAW(d,stmt)){good=0;break;}stmt[0]=0;}
    }
    fclose(f);return good;
}
int db_begin(Db *d){
    if(d->tx){fail(d,"nested transaction");return 0;}d->failed=0;d->error[0]=0;
#ifdef CMS_MYSQL
    if(!RAW(d,"START TRANSACTION"))return 0;
    if(!RAW(d,"SELECT id FROM write_guard WHERE id=1 FOR UPDATE")){RAW(d,"ROLLBACK");return 0;}
#else
    if(!RAW(d,"BEGIN IMMEDIATE"))return 0;
#endif
    d->tx=1;return 1;
}
Status db_end(Db *d,Status s){
    if(!d->tx)return DB_ERROR;
    if(d->failed)s=DB_ERROR;
    if(s==OK||s==WAITING||s==REVIEW){if(!RAW(d,"COMMIT")){RAW(d,"ROLLBACK");s=DB_ERROR;}}
    else RAW(d,"ROLLBACK");
    d->tx=0;return s;
}
const char *status_name(Status s){
    static const char *names[]={"OK","INVALID","MISSING","CONFLICT","DENIED","DB_ERROR","WAITING","REVIEW"};
    return s>=0&&s<=REVIEW?names[s]:"UNKNOWN";
}
