#include "module_test.h"

/* Verify persisted demo rows; the journey exercises mutation and rejection paths. */
Status test_s35(Db *d,int *count){
    CHECK_VALUE(d,count,"SELECT COUNT(*) FROM loans WHERE returned_on IS NOT NULL AND fine=1500",1);
    CHECK_VALUE(d,count,"SELECT COUNT(*) FROM copies WHERE tag='COPY1' AND status='free'",1);
    for(int report=1;report<=3;report++){
        Rows r={0};
        Status s=library_report(d,report,&r);
        rows_free(&r);
        if(s!=OK)return s;
        ++*count;
    }
    return OK;
}
