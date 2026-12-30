#include "module_test.h"

/* Verify persisted demo rows; the journey exercises mutation and rejection paths. */
Status test_s29(Db *d,int *count){
    CHECK_VALUE(d,count,"SELECT COUNT(*) FROM sessions WHERE status='closed'",4);
    CHECK_VALUE(d,count,"SELECT COUNT(*) FROM marks_present m JOIN sessions s ON s.id=m.session_id WHERE s.status='closed' AND m.state='present'",3);
    for(int report=1;report<=3;report++){
        Rows r={0};
        Status s=attendance_report(d,report,&r);
        rows_free(&r);
        if(s!=OK)return s;
        ++*count;
    }
    return OK;
}
