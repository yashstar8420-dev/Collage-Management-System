#ifndef CMS_MODULE_37_H
#define CMS_MODULE_37_H
#include "college_types.h"

Status bus_route(Db *,const char *,const char *);
Status bus_stop(Db *,int,int,const char *,const char *);
Status bus_trip(Db *,int,const char *,const char *,int);
Status bus_reserve(Db *,int,int,int,int);
Status bus_cancel(Db *,int);
Status bus_transfer(Db *,int,int,int);
Status bus_report(Db *,int,Rows *);
#endif
