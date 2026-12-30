#include "module_test.h"

/* Verify persisted demo rows; the journey exercises mutation and rejection paths. */
Status test_s25(Db *d,int *count){
    CHECK_VALUE(d,count,"SELECT COUNT(*) FROM departments d JOIN faculty f ON f.id=d.head_id WHERE d.code='CS' AND f.code='FAC1'",1);
    CHECK_VALUE(d,count,"SELECT COUNT(*) FROM departments WHERE code='ROLLBACK'",0);
    for(int report=1;report<=3;report++){
        Rows r={0};
        Status s=unit_report(d,report,&r);
        rows_free(&r);
        if(s!=OK)return s;
        ++*count;
    }
    return OK;
}
