#ifndef CMS_MODULE_TEST_H
#define CMS_MODULE_TEST_H
#include "college.h"
#include <stdio.h>
/* The count advances only for a successful check. SQL faults cannot count as passes. */
#define CHECK_VALUE(d,count,query,want) do { \
    long long got = SCALAR(d,query); \
    if((d)->failed || got != (want)){ \
        fprintf(stderr,"Module fixture check failed: %s: expected %lld, got %lld (%s)\n",query,(long long)(want),got,(d)->error); \
        return (d)->failed ? DB_ERROR : CONFLICT; \
    } \
    ++*(count); \
} while(0)
Status test_s21(Db *,int *);
Status test_s22(Db *,int *);
Status test_s23(Db *,int *);
Status test_s24(Db *,int *);
Status test_s25(Db *,int *);
Status test_s26(Db *,int *);
Status test_s27(Db *,int *);
Status test_s28(Db *,int *);
Status test_s29(Db *,int *);
Status test_s30(Db *,int *);
Status test_s31(Db *,int *);
Status test_s32(Db *,int *);
Status test_s33(Db *,int *);
Status test_s34(Db *,int *);
Status test_s35(Db *,int *);
Status test_s36(Db *,int *);
Status test_s37(Db *,int *);
Status test_s38(Db *,int *);
Status test_s39(Db *,int *);
Status test_s40(Db *,int *);
Status test_s41(Db *,int *);
#endif
