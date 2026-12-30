#ifndef CMS_MODULE_33_H
#define CMS_MODULE_33_H
#include "college_types.h"

Status fees_assess(Db *,int,int *);
Status fees_split(Db *,int,const char **,const Money *,size_t);
Status fees_post(Db *,int,const char *,const char *,Money);
Status fees_reverse(Db *,const char *,const char *,const char *);
Money fees_balance(Db *,int);
Status fees_reconcile(Db *,int,const char *,Money *,Money *,Money *,Money *,Money *);
Status fees_report(Db *,int,Rows *);
#endif
