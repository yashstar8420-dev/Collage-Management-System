#ifndef CMS_MODULE_29_H
#define CMS_MODULE_29_H
#include "college_types.h"

Status attendance_session(Db *,int,const char *,int *);
Status attendance_mark(Db *,int,int,const char *,const char *);
Status attendance_close(Db *,int,int);
Status attendance_counts(Db *,int,int,int *,int *);
Status attendance_report(Db *,int,Rows *);
#endif
