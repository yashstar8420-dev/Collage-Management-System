#ifndef CMS_MODULE_26_H
#define CMS_MODULE_26_H
#include "college_types.h"

Status course_create(Db *,const char *,const char *,int,int);
Status course_publish(Db *,int,const char *,Money,int,const char *,const char *);
Status course_resize(Db *,int,int,const char *);
Status course_fee(Db *,int,Money,const char *);
Status course_retire(Db *,int);
Status course_search(Db *,const char *,Money,Money,int,Rows *);
Status course_report(Db *,int,Rows *);
#endif
