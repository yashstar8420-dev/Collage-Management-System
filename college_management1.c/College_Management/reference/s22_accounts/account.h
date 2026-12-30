#ifndef CMS_MODULE_22_H
#define CMS_MODULE_22_H
#include "college_types.h"

Status account_create(Db *,const char *,const char *,int,int);
Status account_permit(Db *,int,int,int,int);
Status account_status(Db *,int,const char *);
Status account_role(Db *,int,const char *);
Status account_right(Db *,int,const char *,int,int,int);
Status account_report(Db *,int,Rows *);
#endif
