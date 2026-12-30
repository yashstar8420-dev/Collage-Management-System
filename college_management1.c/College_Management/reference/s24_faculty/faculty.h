#ifndef CMS_MODULE_24_H
#define CMS_MODULE_24_H
#include "college_types.h"

Status faculty_appoint(Db *,const char *,const char *,int,const char *,int);
Status faculty_allocate(Db *,int,int,const char *,int);
Status faculty_unavailable(Db *,int,const char *,const char *);
Status faculty_transfer(Db *,int,int);
Status faculty_find(Db *,const char *,const char *,Rows *);
Status faculty_close(Db *,int);
Status faculty_report(Db *,int,Rows *);
#endif
