#ifndef COLLEGE_DB_H
#define COLLEGE_DB_H
#include <stddef.h>
#include <stdint.h>
typedef enum { OK=0, INVALID, MISSING, CONFLICT, DENIED, DB_ERROR, WAITING, REVIEW } Status;
typedef struct { void *conn; int failed, tx; long long last_id, changes; char error[512]; } Db;
typedef struct { const char *s; long long i; int kind; } Arg;
#define I(v) ((Arg){NULL,(long long)(v),1})
#define S(v) ((Arg){(v),0,2})
#define N ((Arg){NULL,0,0})
typedef struct { size_t rows, cols; char ***v; } Rows;
int db_open(Db *, const char *sqlite_path);
void db_close(Db *);
int db_run(Db *, const char *, const Arg *, size_t, Rows *);
void rows_free(Rows *);
long long cell(const Rows *,size_t,size_t);
const char *str(const Rows *,size_t,size_t);
long long db_scalar(Db *,const char *,const Arg *,size_t);
int db_file(Db *,const char *);
int db_begin(Db *);
Status db_end(Db *,Status);
const char *status_name(Status);
#define ARGS(...) (Arg[]){__VA_ARGS__}
#define NUM(...) (sizeof(ARGS(__VA_ARGS__))/sizeof(Arg))
#define RUN(d,q,...) db_run(d,q,ARGS(__VA_ARGS__),NUM(__VA_ARGS__),NULL)
#define GET(d,r,q,...) db_run(d,q,ARGS(__VA_ARGS__),NUM(__VA_ARGS__),r)
#define VAL(d,q,...) db_scalar(d,q,ARGS(__VA_ARGS__),NUM(__VA_ARGS__))
#define RAW(d,q) db_run(d,q,NULL,0,NULL)
#define QUERY(d,r,q) db_run(d,q,NULL,0,r)
#define SCALAR(d,q) db_scalar(d,q,NULL,0)
#endif
