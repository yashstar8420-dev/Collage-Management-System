#ifndef CMS_MODULE_25_H
#define CMS_MODULE_25_H
#include "college_types.h"

Status unit_create(Db *,const char *,const char *,const char *);
Status unit_appoint(Db *,int,int);
Status unit_close(Db *,int,int);
Status unit_request_transfer(Db *,int,int);
Status unit_decide_transfer(Db *,int,int);
Status unit_report(Db *,int,Rows *);
#endif
