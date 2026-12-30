#include "module_test.h"

/* Verify persisted demo rows; the journey exercises mutation and rejection paths. */
Status test_s27(Db *d,int *count){
    CHECK_VALUE(d,count,"SELECT COUNT(*) FROM applications WHERE ref IN ('APP-A','APP-B') AND status='converted'",2);
    CHECK_VALUE(d,count,"SELECT COUNT(*) FROM decisions WHERE decision='accepted'",2);
    for(int report=1;report<=3;report++){
        Rows r={0};
        Status s=admit_report(d,report,&r);
        rows_free(&r);
        if(s!=OK)return s;
        ++*count;
    }
    return OK;
}
