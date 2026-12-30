#ifndef CMS_MODULE_41_H
#define CMS_MODULE_41_H
#include "college_types.h"

Status summary_aggregate(Db *,const char *,int,Rows *);
Status summary_preset(Db *,int,const char *,const char *,int,const char *);
Status summary_report(Db *,int,Rows *);
#endif
