#include "module_test.h"

/* Verify persisted demo rows; the journey exercises mutation and rejection paths. */
Status test_s39(Db *d,int *count){
    CHECK_VALUE(d,count,"SELECT COUNT(*) FROM participants WHERE status='attended' AND cert_ref IS NOT NULL",1);
    CHECK_VALUE(d,count,"SELECT COUNT(*) FROM participants WHERE status='waiting'",1);
    for(int report=1;report<=3;report++){
        Rows r={0};
        Status s=event_report(d,report,&r);
        rows_free(&r);
        if(s!=OK)return s;
        ++*count;
    }
    return OK;
}
