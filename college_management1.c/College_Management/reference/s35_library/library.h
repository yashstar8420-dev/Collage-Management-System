#ifndef CMS_MODULE_35_H
#define CMS_MODULE_35_H
#include "college_types.h"

Status library_book(Db *,const char *,const char *,const char *);
Status library_copy(Db *,int,const char *);
Status library_hold(Db *,int,int,int);
Status library_issue(Db *,int,int,const char *,const char *,int);
Status library_renew(Db *,int,const char *);
Status library_return_copy(Db *,int,const char *,Money);
Status library_report(Db *,int,Rows *);
#endif
