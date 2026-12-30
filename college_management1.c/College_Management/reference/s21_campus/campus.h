#ifndef CMS_MODULE_21_H
#define CMS_MODULE_21_H
#include "college_types.h"

typedef struct { int account, history[64], records[64], depth; char term[32]; } Campus;
typedef struct { int number; const char *title; const char *prefix; } Module;
extern const Module campus_modules[21];
Status campus_login(Db *,Campus *,const char *,const char *);
void campus_logout(Campus *);
Status campus_route(Db *,Campus *,int,int,int);
Status campus_resume(Db *,Campus *,int *,int *);
Status campus_pin(Db *,Campus *,int,int);
Status campus_modules_search(const char *,int *,size_t,size_t *);
Status campus_report(Db *,int,Rows *);
#endif
