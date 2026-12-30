#include "module_test.h"

/* Verify persisted demo rows; the journey exercises mutation and rejection paths. */
Status test_s22(Db *d,int *count){
    CHECK_VALUE(d,count,"SELECT COUNT(*) FROM accounts WHERE alias IN ('demo_admin','student-b') AND status='active'",2);
    CHECK_VALUE(d,count,"SELECT COUNT(*) FROM campus_rights WHERE role='student' AND module_no=21 AND can_read=0",1);
    for(int report=1;report<=3;report++){
        Rows r={0};
        Status s=account_report(d,report,&r);
        rows_free(&r);
        if(s!=OK)return s;
        ++*count;
    }
    return OK;
}
