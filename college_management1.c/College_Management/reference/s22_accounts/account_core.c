#include "internal.h"
static int role_valid(const char *r){return r&&(SAME(r,"admin")||SAME(r,"faculty")||SAME(r,"student"));}
Status account_create(Db *d,const char *alias,const char *role,int stu,int fac){
    if(!valid_text(alias,50)||!role_valid(role))return INVALID;
    START(d);
    CHECK(d,(!stu&&!fac&&SAME(role,"admin"))||(stu&&!fac&&SAME(role,"student")&&active_student(d,stu))||(!stu&&fac&&SAME(role,"faculty")&&active_faculty(d,fac)),INVALID);
    CHECK(d,!HAS(d,"SELECT COUNT(*) FROM accounts WHERE alias=? OR (status='active' AND (student_id=? OR faculty_id=?))",S(alias),stu?I(stu):N,fac?I(fac):N),CONFLICT);
    WRITE(d,"INSERT INTO accounts(alias,role,student_id,faculty_id) VALUES(?,?,?,?)",S(alias),S(role),stu?I(stu):N,fac?I(fac):N);END(d,OK);
}
Status account_permit(Db *d,int account,int module,int edit,int target){
    if(!ID(account)||module<1||module>21)return INVALID;
    Rows r={0};d->failed=0;
    GET(d,&r,"SELECT a.role,a.student_id,a.status,cr.can_read,cr.can_edit FROM accounts a LEFT JOIN campus_rights cr ON a.role=cr.role AND cr.module_no=? WHERE a.id=?",I(module),I(account));
    Status s=DENIED;
    if(r.rows&&SAME(str(&r,0,2),"active")&&cell(&r,0,edit?4:3)){
        if(!SAME(str(&r,0,0),"student")||(target>0&&target==cell(&r,0,1)&&!edit))s=OK;
    }
    int known=r.rows>0;rows_free(&r);
    if(d->failed)return DB_ERROR;
    if(known&&!RUN(d,"INSERT INTO access_log(account_id,module_no,action,outcome) VALUES(?,?,?,?)",I(account),I(module),S(edit?"edit":"read"),S(status_name(s))))return DB_ERROR;
    return s;
}
Status account_status(Db *d,int id,const char *state){
    if(!state||!(SAME(state,"active")||SAME(state,"suspended")||SAME(state,"inactive")))return INVALID;
    START(d);CHECK(d,HAS(d,"SELECT COUNT(*) FROM accounts WHERE id=?",I(id)),MISSING);
    CHECK(d,SAME(state,"active")||!HAS(d,"SELECT COUNT(*) FROM accounts WHERE id=? AND role='admin' AND status='active' AND (SELECT COUNT(*) FROM accounts WHERE role='admin' AND status='active')=1",I(id)),CONFLICT);
    CHECK(d,!SAME(state,"active")||!HAS(d,"SELECT COUNT(*) FROM accounts a JOIN accounts b ON a.id<>b.id AND (a.student_id=b.student_id OR a.faculty_id=b.faculty_id) WHERE a.id=? AND b.status='active'",I(id)),CONFLICT);
    WRITE(d,"UPDATE accounts SET status=? WHERE id=?",S(state),I(id));END(d,OK);
}
Status account_role(Db *d,int id,const char *role){
    if(!role_valid(role))return INVALID;
    START(d);CHECK(d,HAS(d,"SELECT COUNT(*) FROM accounts WHERE id=?",I(id)),MISSING);
    CHECK(d,SAME(role,"admin")||!HAS(d,"SELECT COUNT(*) FROM accounts WHERE id=? AND role='admin' AND status='active' AND (SELECT COUNT(*) FROM accounts WHERE role='admin' AND status='active')=1",I(id)),CONFLICT);
    CHECK(d,SAME(role,"admin")||HAS(d,"SELECT COUNT(*) FROM accounts WHERE id=? AND ((?='student' AND student_id IS NOT NULL) OR (?='faculty' AND faculty_id IS NOT NULL))",I(id),S(role),S(role)),INVALID);
    WRITE(d,"UPDATE accounts SET role=? WHERE id=?",S(role),I(id));WRITE(d,"DELETE FROM campus_pins WHERE account_id=?",I(id));END(d,OK);
}
