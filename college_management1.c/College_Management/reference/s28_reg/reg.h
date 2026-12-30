#ifndef CMS_MODULE_28_H
#define CMS_MODULE_28_H
#include "college_types.h"

Status reg_reserve(Db *,int,int,const char *,int *);
Status reg_promote(Db *,int,const char *);
Status reg_cancel(Db *,int,const char *,const char *);
Status reg_position(Db *,int,int *);
Status reg_report(Db *,int,Rows *);
#endif
