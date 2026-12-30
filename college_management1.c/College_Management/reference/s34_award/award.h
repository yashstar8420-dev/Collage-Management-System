#ifndef CMS_MODULE_34_H
#define CMS_MODULE_34_H
#include "college_types.h"

Status award_scheme(Db *,const char *,int,Money,Money);
Status award_apply(Db *,int,int);
Status award_allocate(Db *,int);
Status award_credit(Db *,int,int);
Status award_revoke(Db *,int);
Status award_report(Db *,int,Rows *);
#endif
