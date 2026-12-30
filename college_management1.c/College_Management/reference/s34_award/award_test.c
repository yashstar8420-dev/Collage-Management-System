#include "module_test.h"

/* Verify persisted demo rows; the journey exercises mutation and rejection paths. */
Status test_s34(Db *d,int *count){
    CHECK_VALUE(d,count,"SELECT COUNT(*) FROM awards WHERE status='credited'",1);
    CHECK_VALUE(d,count,"SELECT COUNT(*) FROM fee_entries WHERE kind='credit' AND amount=20000",1);
    for(int report=1;report<=3;report++){
        Rows r={0};
        Status s=award_report(d,report,&r);
        rows_free(&r);
        if(s!=OK)return s;
        ++*count;
    }
    return OK;
}
