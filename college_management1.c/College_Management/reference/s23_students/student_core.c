#include "internal.h"
#include "original/student.h"
Status cms_student_enroll(Db *d,int app,const char *roll,int year,int *out){
    if(!valid_text(roll,32)||year<1900||year>2200||!out)return INVALID;
    START(d);*out=(int)VAL(d,"SELECT id FROM students WHERE application_id=?",I(app));if(*out)END(d,OK);
    CHECK(d,HAS(d,"SELECT COUNT(*) FROM applications WHERE id=? AND status='accepted' AND docs_ok=1 AND EXISTS(SELECT 1 FROM decisions x WHERE x.application_id=applications.id AND x.id=(SELECT MAX(id) FROM decisions WHERE application_id=applications.id) AND x.expires_on>=CURRENT_DATE)",I(app)),CONFLICT);
    CHECK(d,!HAS(d,"SELECT COUNT(*) FROM students WHERE roll_no=?",S(roll)),CONFLICT);
    WRITE(d,"INSERT INTO students(application_id,roll_no,name,department_id,entry_year) SELECT id,?,name,department_id,? FROM applications WHERE id=?",S(roll),I(year),I(app));
    *out=id_last(d);WRITE(d,"UPDATE applications SET status='converted' WHERE id=?",I(app));END(d,OK);
}
Status student_edit(Db *d,int stu,const char *field,const char *old,const char *val){
    if(!field||!old||!val||strlen(val)>120)return INVALID;
    const char *q=NULL,*u=NULL;
    if(SAME(field,"name")&&TEXT(val)){q="SELECT name FROM students WHERE id=?";u="UPDATE students SET name=? WHERE id=?";}
    if(SAME(field,"phone")&&strlen(val)<=32){q="SELECT phone FROM students WHERE id=?";u="UPDATE students SET phone=? WHERE id=?";}
    if(SAME(field,"email")){q="SELECT email FROM students WHERE id=?";u="UPDATE students SET email=? WHERE id=?";}
    if(!q)return INVALID;
    START(d);Rows r={0};GET(d,&r,q,I(stu));int found=r.rows>0,match=SAME(str(&r,0,0),old);rows_free(&r);
    CHECK(d,found,MISSING);CHECK(d,match,CONFLICT);
    EditStack edits;edit_stack_init(&edits);
    if(edit_stack_push(&edits,stu,field,old,val,"pending")!=STU_OK){edit_stack_clear(&edits);END(d,DB_ERROR);}
    EditStackNode e;edit_stack_pop(&edits,&e);edit_stack_clear(&edits);
    WRITE(d,u,S(e.new_value),I(stu));WRITE(d,"INSERT INTO student_edits(student_id,field_name,old_value,new_value) VALUES(?,?,?,?)",I(stu),S(e.field_name),S(e.old_value),S(e.new_value));END(d,OK);
}
Status student_status(Db *d,int id,const char *state){
    if(!state||!(SAME(state,"active")||SAME(state,"paused")||SAME(state,"graduated")||SAME(state,"archived")))return INVALID;
    START(d);CHECK(d,HAS(d,"SELECT COUNT(*) FROM students WHERE id=?",I(id)),MISSING);
    CHECK(d,!SAME(state,"archived")||!HAS(d,"SELECT COUNT(*) FROM registrations WHERE student_id=? AND status IN ('confirmed','waiting')",I(id)),CONFLICT);
    WRITE(d,"INSERT INTO student_edits(student_id,field_name,old_value,new_value) SELECT id,'status',status,? FROM students WHERE id=?",S(state),I(id));
    WRITE(d,"UPDATE students SET status=? WHERE id=?",S(state),I(id));END(d,OK);
}
Status student_profile(Db *d,int student,Rows *r){
    return GET(d,r,"SELECT s.roll_no,s.name,s.status,o.term,c.title,g.status,g.agreed_fee,COALESCE(a.amount,0),COALESCE((SELECT SUM(f.amount) FROM fee_entries f WHERE f.assessment_id=a.id),0) FROM students s LEFT JOIN registrations g ON g.student_id=s.id LEFT JOIN offerings o ON o.id=g.offering_id LEFT JOIN courses c ON c.id=o.course_id LEFT JOIN assessments a ON a.registration_id=g.id WHERE s.id=? ORDER BY g.requested_at,g.id",I(student))?OK:DB_ERROR;
}
