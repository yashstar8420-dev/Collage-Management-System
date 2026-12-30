#ifndef COLLEGE_INTERNAL_H
#define COLLEGE_INTERNAL_H
#include "college.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define START(d) do{if(!db_begin(d))return DB_ERROR;}while(0)
#define END(d,s) return db_end(d,s)
#define CHECK(d,p,s) do{if(!(p))END(d,s);}while(0)
#define WRITE(d,q,...) CHECK(d,RUN(d,q,__VA_ARGS__),DB_ERROR)
#define HAS(d,q,...) (VAL(d,q,__VA_ARGS__)>0)
#define SAME(a,b) (!strcmp((a),(b)))
#define TEXT(v) valid_text(v,120)
#define TERM(v) valid_text(v,32)
#define ID(v) ((v)>0)
#define PCT(v) ((v)>=0&&(v)<=100)
#define CASH(v) ((v)>=0&&(v)<=999999999999LL)
Status reg_promote_locked(Db *,int,const char *);
Status fees_post_locked(Db *,int,const char *,const char *,Money);
Status fees_reverse_locked(Db *,const char *,const char *,const char *);
#endif
