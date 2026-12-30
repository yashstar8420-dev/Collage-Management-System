#include "module_test.h"

/* Verify persisted demo rows; the journey exercises mutation and rejection paths. */
Status test_s36(Db *d,int *count){
    CHECK_VALUE(d,count,"SELECT COUNT(*) FROM hostel_beds WHERE hostel='H1' AND status='occupied'",1);
    CHECK_VALUE(d,count,"SELECT COUNT(*) FROM stays WHERE status='waiting'",1);
    for(int report=1;report<=3;report++){
        Rows r={0};
        Status s=hostel_report(d,report,&r);
        rows_free(&r);
        if(s!=OK)return s;
        ++*count;
    }
    return OK;
}
