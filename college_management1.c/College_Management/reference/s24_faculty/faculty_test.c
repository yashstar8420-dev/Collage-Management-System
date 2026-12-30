#include "module_test.h"

/* Verify persisted demo rows; the journey exercises mutation and rejection paths. */
Status test_s24(Db *d,int *count){
    CHECK_VALUE(d,count,"SELECT COUNT(*) FROM faculty WHERE code='FAC1' AND hour_limit=18 AND status='active'",1);
    CHECK_VALUE(d,count,"SELECT SUM(hours_week) FROM teaching WHERE term='DEMO-2030'",18);
    for(int report=1;report<=3;report++){
        Rows r={0};
        Status s=faculty_report(d,report,&r);
        rows_free(&r);
        if(s!=OK)return s;
        ++*count;
    }
    return OK;
}
