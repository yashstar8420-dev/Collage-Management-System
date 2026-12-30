#include "module_test.h"

/* Verify persisted demo rows; the journey exercises mutation and rejection paths. */
Status test_s40(Db *d,int *count){
    CHECK_VALUE(d,count,"SELECT COUNT(*) FROM tickets WHERE category='hostel' AND status='resolved'",1);
    CHECK_VALUE(d,count,"SELECT COUNT(*) FROM tickets WHERE category='transport' AND status<>'resolved'",1);
    for(int report=1;report<=3;report++){
        Rows r={0};
        Status s=ticket_report(d,report,&r);
        rows_free(&r);
        if(s!=OK)return s;
        ++*count;
    }
    return OK;
}
