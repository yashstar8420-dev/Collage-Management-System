#include "internal.h"
extern int fac_valid_hour_limit(int);
extern int fac_valid_hours_week(int);
Status faculty_appoint(Db *d,const char *code,const char *name,int dep,const char *qual,int hours){
    if(!valid_text(code,32)||!TEXT(name)||!TEXT(qual)||!fac_valid_hour_limit(hours))return INVALID;
    START(d);CHECK(d,active_unit(d,dep),MISSING);
    CHECK(d,!HAS(d,"SELECT COUNT(*) FROM faculty WHERE code=?",S(code)),CONFLICT);
    WRITE(d,"INSERT INTO faculty(code,name,department_id,qualification,hour_limit) VALUES(?,?,?,?,?)",S(code),S(name),I(dep),S(qual),I(hours));END(d,OK);
}
Status faculty_allocate(Db *d,int fac,int course,const char *term,int hours){
    if(!TERM(term)||!fac_valid_hours_week(hours))return INVALID;
    START(d);CHECK(d,HAS(d,"SELECT COUNT(*) FROM faculty f JOIN courses c ON c.department_id=f.department_id WHERE f.id=? AND c.id=? AND f.status='active' AND c.status='active'",I(fac),I(course)),MISSING);
    long long lim=VAL(d,"SELECT hour_limit FROM faculty WHERE id=?",I(fac));
    long long load=VAL(d,"SELECT COALESCE(SUM(hours_week),0) FROM teaching WHERE faculty_id=? AND term=?",I(fac),S(term));
    CHECK(d,load+hours<=lim&&!HAS(d,"SELECT COUNT(*) FROM teaching WHERE faculty_id=? AND course_id=? AND term=?",I(fac),I(course),S(term)),CONFLICT);
    WRITE(d,"INSERT INTO teaching(faculty_id,course_id,term,hours_week) VALUES(?,?,?,?)",I(fac),I(course),S(term),I(hours));END(d,OK);
}
Status faculty_unavailable(Db *d,int fac,const char *day,const char *reason){
    if(!valid_date(day)||!valid_text(reason,255))return INVALID;
    START(d);CHECK(d,active_faculty(d,fac),MISSING);
    CHECK(d,!HAS(d,"SELECT COUNT(*) FROM exam_rooms r JOIN exams e ON e.id=r.exam_id WHERE r.faculty_id=? AND DATE(e.starts_at)=? AND e.status<>'cancelled'",I(fac),S(day)),CONFLICT);
    CHECK(d,!HAS(d,"SELECT COUNT(*) FROM unavailable WHERE faculty_id=? AND day_on=?",I(fac),S(day)),CONFLICT);
    WRITE(d,"INSERT INTO unavailable(faculty_id,day_on,reason) VALUES(?,?,?)",I(fac),S(day),S(reason));END(d,OK);
}
Status faculty_transfer(Db *d,int fac,int dep){
    START(d);CHECK(d,active_faculty(d,fac)&&active_unit(d,dep),MISSING);
    CHECK(d,!HAS(d,"SELECT COUNT(*) FROM departments WHERE head_id=?",I(fac)),CONFLICT);
    WRITE(d,"UPDATE faculty SET department_id=? WHERE id=?",I(dep),I(fac));
    WRITE(d,"INSERT INTO faculty_changes(faculty_id,detail) VALUES(?,?)",I(fac),S("department transfer"));END(d,OK);
}
