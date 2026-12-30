#ifndef CMS_MODULE_30_H
#define CMS_MODULE_30_H
#include "college_types.h"

Status exam_create(Db *,int,const char *,const char *,int,int,int);
Status exam_room(Db *,int,const char *,int,int);
Status exam_publish(Db *,int);
Status exam_reschedule(Db *,int,const char *,const char *,int);
Status exam_report(Db *,int,Rows *);
#endif
