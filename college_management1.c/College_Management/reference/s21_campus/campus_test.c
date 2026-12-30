#include "module_test.h"

/* Verify persisted demo rows; the journey exercises mutation and rejection paths. */
Status test_s21(Db *d,int *count){
    CHECK_VALUE(d,count,"SELECT COUNT(*) FROM screen_log WHERE term='DEMO-2030' AND outcome='OK'",2);
    CHECK_VALUE(d,count,"SELECT COUNT(*) FROM campus_pins WHERE module_no=3",1);
    for(int report=1;report<=3;report++){
        Rows r={0};
        Status s=campus_report(d,report,&r);
        rows_free(&r);
        if(s!=OK)return s;
        ++*count;
    }
    return OK;
}
