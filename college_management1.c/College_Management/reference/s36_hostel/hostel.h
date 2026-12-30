#ifndef CMS_MODULE_36_H
#define CMS_MODULE_36_H
#include "college_types.h"

Status hostel_bed(Db *,const char *,const char *,const char *,int);
Status hostel_allocate(Db *,int,const char *,const char *);
Status hostel_move(Db *,int,int,const char *);
Status hostel_vacate(Db *,int,const char *);
Status hostel_inspect(Db *,int,int,const char *);
Status hostel_report(Db *,int,Rows *);
#endif
