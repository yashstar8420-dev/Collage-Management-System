#include "module_test.h"

/* Verify persisted demo rows; the journey exercises mutation and rejection paths. */
Status test_s23(Db *d,int *count){
    CHECK_VALUE(d,count,"SELECT COUNT(*) FROM students WHERE roll_no IN ('R001','R002')",2);
    CHECK_VALUE(d,count,"SELECT COUNT(*) FROM students WHERE roll_no='R002' AND phone='0012345678'",1);
    for(int report=1;report<=3;report++){
        Rows r={0};
        Status s=student_report(d,report,&r);
        rows_free(&r);
        if(s!=OK)return s;
        ++*count;
    }
    return OK;
}
