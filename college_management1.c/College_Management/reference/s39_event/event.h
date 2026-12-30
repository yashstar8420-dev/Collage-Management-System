#ifndef CMS_MODULE_39_H
#define CMS_MODULE_39_H
#include "college_types.h"

Status event_schedule(Db *,const char *,const char *,int,const char *,const char *,int);
Status event_register(Db *,int,int);
Status event_cancel(Db *,int);
Status event_resize(Db *,int,int);
Status event_check_in(Db *,int);
Status event_no_show(Db *,int);
Status event_report(Db *,int,Rows *);
#endif
