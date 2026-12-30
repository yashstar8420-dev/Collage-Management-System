#include "internal.h"
extern int course_rules_check_capacity(int,int);
Status course_create(Db *d,const char *code,const char *title,int dep,int weeks){
    if(!valid_text(code,32)||!TEXT(title)||weeks<1||weeks>260)return INVALID;
    START(d);CHECK(d,active_unit(d,dep),MISSING);CHECK(d,!HAS(d,"SELECT COUNT(*) FROM courses WHERE code=?",S(code)),CONFLICT);
    WRITE(d,"INSERT INTO courses(code,title,department_id,duration_weeks) VALUES(?,?,?,?)",S(code),S(title),I(dep),I(weeks));END(d,OK);
}
Status course_publish(Db *d,int course,const char *term,Money fee,int cap,const char *open,const char *close){
    if(!TERM(term)||!CASH(fee)||cap<1||!valid_date(open)||!valid_date(close)||strcmp(open,close)>0)return INVALID;
    START(d);CHECK(d,HAS(d,"SELECT COUNT(*) FROM courses c JOIN departments u ON u.id=c.department_id WHERE c.id=? AND c.status='active' AND u.status='active'",I(course)),MISSING);
    CHECK(d,!HAS(d,"SELECT COUNT(*) FROM offerings WHERE course_id=? AND term=?",I(course),S(term)),CONFLICT);
    WRITE(d,"INSERT INTO offerings(course_id,term,fee,capacity,opens_on,closes_on) VALUES(?,?,?,?,?,?)",I(course),S(term),I(fee),I(cap),S(open),S(close));END(d,OK);
}
Status course_resize(Db *d,int offering,int cap,const char *today){
    if(!valid_date(today)||cap<1)return INVALID;
    START(d);CHECK(d,HAS(d,"SELECT COUNT(*) FROM offerings WHERE id=? AND status='active'",I(offering)),MISSING);
    CHECK(d,course_rules_check_capacity(cap,confirmed_count(d,offering))==0,CONFLICT);
    WRITE(d,"UPDATE offerings SET capacity=? WHERE id=?",I(cap),I(offering));
    Status s=reg_promote_locked(d,offering,today);END(d,s==MISSING?OK:s);
}
Status course_fee(Db *d,int offering,Money fee,const char *date){
    if(!CASH(fee)||!valid_date(date))return INVALID;
    START(d);CHECK(d,HAS(d,"SELECT COUNT(*) FROM offerings WHERE id=?",I(offering)),MISSING);
    WRITE(d,"UPDATE offerings SET fee=? WHERE id=?",I(fee),I(offering));
    WRITE(d,"INSERT INTO fee_history(offering_id,amount,since_date) VALUES(?,?,?)",I(offering),I(fee),S(date));END(d,OK);
}
Status course_retire(Db *d,int offering){
    START(d);CHECK(d,HAS(d,"SELECT COUNT(*) FROM offerings WHERE id=?",I(offering)),MISSING);
    WRITE(d,"UPDATE offerings SET status='closed' WHERE id=?",I(offering));END(d,OK);
}
