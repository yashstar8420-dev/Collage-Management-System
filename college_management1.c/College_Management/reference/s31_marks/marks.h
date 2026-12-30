#ifndef CMS_MODULE_31_H
#define CMS_MODULE_31_H
#include "college_types.h"

Status marks_enter(Db *,int,int,int);
Status marks_finalize(Db *,int);
Status marks_correct(Db *,int,int,const char *);
Status marks_report(Db *,int,Rows *);
#endif
