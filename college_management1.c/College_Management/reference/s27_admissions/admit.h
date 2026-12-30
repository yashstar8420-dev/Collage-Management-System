#ifndef CMS_MODULE_27_H
#define CMS_MODULE_27_H
#include "college_types.h"

Status admit_apply(Db *,const char *,const char *,int,const char *,int);
Status admit_documents(Db *,int,int);
Status admit_assign(Db *,int,int);
Status admit_decide(Db *,int,int,const char *,const char *,const char *);
Status admit_expire(Db *,int,const char *,const char *);
Status admit_report(Db *,int,Rows *);
#endif
