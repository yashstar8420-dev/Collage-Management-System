#include "module_test.h"

/* Verify persisted demo rows; the journey exercises mutation and rejection paths. */
Status test_s38(Db *d,int *count){
    CHECK_VALUE(d,count,"SELECT COUNT(*) FROM applications_jobs WHERE status='applied'",1);
    CHECK_VALUE(d,count,"SELECT COUNT(*) FROM drives WHERE term='DEMO-2030' AND min_pct=70",1);
    for(int report=1;report<=3;report++){
        Rows r={0};
        Status s=career_report(d,report,&r);
        rows_free(&r);
        if(s!=OK)return s;
        ++*count;
    }
    return OK;
}
