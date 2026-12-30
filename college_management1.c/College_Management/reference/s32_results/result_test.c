#include "module_test.h"

/* Verify persisted demo rows; the journey exercises mutation and rejection paths. */
Status test_s32(Db *d,int *count){
    CHECK_VALUE(d,count,"SELECT COUNT(*) FROM results WHERE term='DEMO-2030' AND status='published' AND earned=80 AND possible=100",1);
    CHECK_VALUE(d,count,"SELECT COUNT(*) FROM grade_bands WHERE term='DEMO-2030'",3);
    for(int report=1;report<=3;report++){
        Rows r={0};
        Status s=result_report(d,report,&r);
        rows_free(&r);
        if(s!=OK)return s;
        ++*count;
    }
    return OK;
}
