#include "module_test.h"

/* Verify persisted demo rows; the journey exercises mutation and rejection paths. */
Status test_s33(Db *d,int *count){
    CHECK_VALUE(d,count,"SELECT SUM(amount) FROM assessments",100000);
    CHECK_VALUE(d,count,"SELECT SUM(CASE WHEN kind='payment' OR kind='credit' THEN amount ELSE 0 END) FROM fee_entries",100000);
    for(int report=1;report<=3;report++){
        Rows r={0};
        Status s=fees_report(d,report,&r);
        rows_free(&r);
        if(s!=OK)return s;
        ++*count;
    }
    return OK;
}
