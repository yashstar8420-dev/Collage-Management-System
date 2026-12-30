#ifndef CMS_MODULE_40_H
#define CMS_MODULE_40_H
#include "college_types.h"

Status ticket_submit(Db *,int,const char *,int,const char *);
Status ticket_assign(Db *,int,int);
Status ticket_resolve(Db *,int,const char *);
Status ticket_reopen(Db *,int,const char *);
Status ticket_overdue(Db *,const char *,Rows *);
Status ticket_report(Db *,int,Rows *);
#endif
