#ifndef CMS_MODULE_38_H
#define CMS_MODULE_38_H
#include "college_types.h"

Status career_drive(Db *,const char *,const char *,const char *,const char *,int,int);
Status career_apply(Db *,int,int,const char *);
Status career_progress(Db *,int,const char *);
Status career_slot(Db *,int,const char *,int);
Status career_book(Db *,int,int);
Status career_offer(Db *,int,const char *);
Status career_report(Db *,int,Rows *);
#endif
