#include "module_test.h"

/* Verify persisted demo rows; the journey exercises mutation and rejection paths. */
Status test_s26(Db *d,int *count){
    CHECK_VALUE(d,count,"SELECT COUNT(*) FROM courses WHERE code IN ('CS101','CS102')",2);
    CHECK_VALUE(d,count,"SELECT COUNT(*) FROM offerings WHERE term='DEMO-2030' AND fee=120000 AND capacity=1",1);
    for(int report=1;report<=3;report++){
        Rows r={0};
        Status s=course_report(d,report,&r);
        rows_free(&r);
        if(s!=OK)return s;
        ++*count;
    }
    return OK;
}
