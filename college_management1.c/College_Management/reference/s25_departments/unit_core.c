#include "internal.h"
Status unit_create(Db *d,const char *code,const char *name,const char *office){
    if(!valid_text(code,32)||!TEXT(name)||!TEXT(office))return INVALID;
    START(d);CHECK(d,!HAS(d,"SELECT COUNT(*) FROM departments WHERE code=? OR name=?",S(code),S(name)),CONFLICT);
    WRITE(d,"INSERT INTO departments(code,name,office) VALUES(?,?,?)",S(code),S(name),S(office));END(d,OK);
}
Status unit_appoint(Db *d,int unit,int fac){
    START(d);CHECK(d,active_unit(d,unit),MISSING);
    CHECK(d,!fac||HAS(d,"SELECT COUNT(*) FROM faculty WHERE id=? AND department_id=? AND status='active'",I(fac),I(unit)),CONFLICT);
    WRITE(d,"UPDATE departments SET head_id=? WHERE id=?",fac?I(fac):N,I(unit));
    WRITE(d,"INSERT INTO unit_changes(department_id,detail) VALUES(?,?)",I(unit),S(fac?"head appointed":"head cleared"));END(d,OK);
}
Status unit_close(Db *d,int unit,int reopen){
    START(d);CHECK(d,HAS(d,"SELECT COUNT(*) FROM departments WHERE id=?",I(unit)),MISSING);
    CHECK(d,reopen||!HAS(d,"SELECT COUNT(*) FROM departments WHERE id=? AND (head_id IS NOT NULL OR EXISTS(SELECT 1 FROM students WHERE department_id=? AND status='active') OR EXISTS(SELECT 1 FROM faculty WHERE department_id=? AND status='active') OR EXISTS(SELECT 1 FROM courses WHERE department_id=? AND status='active'))",I(unit),I(unit),I(unit),I(unit)),CONFLICT);
    WRITE(d,"UPDATE departments SET status=? WHERE id=?",S(reopen?"active":"archived"),I(unit));
    WRITE(d,"INSERT INTO unit_changes(department_id,detail) VALUES(?,?)",I(unit),S(reopen?"reopened":"closed"));END(d,OK);
}
Status unit_request_transfer(Db *d,int course,int target){
    START(d);CHECK(d,active_unit(d,target)&&HAS(d,"SELECT COUNT(*) FROM courses WHERE id=? AND department_id<>?",I(course),I(target)),INVALID);
    CHECK(d,!HAS(d,"SELECT COUNT(*) FROM move_requests WHERE course_id=? AND status='pending'",I(course)),CONFLICT);
    WRITE(d,"INSERT INTO move_requests(course_id,target_id) VALUES(?,?)",I(course),I(target));END(d,OK);
}
Status unit_decide_transfer(Db *d,int request,int approve){
    START(d);Rows r={0};GET(d,&r,"SELECT course_id,target_id FROM move_requests WHERE id=? AND status='pending'",I(request));
    int course=(int)cell(&r,0,0),target=(int)cell(&r,0,1);rows_free(&r);CHECK(d,course,MISSING);
    if(approve){CHECK(d,active_unit(d,target),CONFLICT);WRITE(d,"UPDATE courses SET department_id=? WHERE id=?",I(target),I(course));}
    WRITE(d,"UPDATE move_requests SET status=? WHERE id=?",S(approve?"approved":"declined"),I(request));END(d,OK);
}
