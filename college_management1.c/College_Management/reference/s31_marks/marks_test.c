#include "module_test.h"

/* Verify persisted demo rows; the journey exercises mutation and rejection paths. */
Status test_s31(Db *d,int *count){
    CHECK_VALUE(d,count,"SELECT COUNT(*) FROM scores WHERE state='verified' AND marks=80",1);
    CHECK_VALUE(d,count,"SELECT COUNT(*) FROM scores WHERE marks>100",0);
    for(int report=1;report<=3;report++){
        Rows r={0};
        Status s=marks_report(d,report,&r);
        rows_free(&r);
        if(s!=OK)return s;
        ++*count;
    }
    return OK;
}
