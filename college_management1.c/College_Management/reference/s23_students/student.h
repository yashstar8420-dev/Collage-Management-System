#ifndef CMS_MODULE_23_H
#define CMS_MODULE_23_H
#include "college_types.h"

Status cms_student_enroll(Db *,int,const char *,int,int *);
Status student_edit(Db *,int,const char *,const char *,const char *);
Status student_status(Db *,int,const char *);
Status student_profile(Db *,int,Rows *);
Status student_find(Db *,const char *,int,Rows *);
Status student_report(Db *,int,Rows *);
#endif
