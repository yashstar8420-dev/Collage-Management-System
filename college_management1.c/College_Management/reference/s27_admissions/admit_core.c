#include "internal.h"
Status admit_apply(Db *d,const char *ref,const char *name,int dep,const char *intake,int docs){
    if(!valid_text(ref,32)||!TEXT(name)||!TERM(intake)||(docs!=0&&docs!=1))return INVALID;
    START(d);CHECK(d,active_unit(d,dep),MISSING);CHECK(d,!HAS(d,"SELECT COUNT(*) FROM applications WHERE ref=?",S(ref)),CONFLICT);
    WRITE(d,"INSERT INTO applications(ref,name,department_id,intake,docs_ok,status) VALUES(?,?,?,?,?,?)",S(ref),S(name),I(dep),S(intake),I(docs),S(docs?"submitted":"incomplete"));END(d,OK);
}
Status admit_documents(Db *d,int id,int complete){
    if(complete!=0&&complete!=1)return INVALID;
    START(d);CHECK(d,HAS(d,"SELECT COUNT(*) FROM applications WHERE id=? AND status IN ('incomplete','submitted')",I(id)),CONFLICT);
    WRITE(d,"UPDATE applications SET docs_ok=?,status=? WHERE id=?",I(complete),S(complete?"submitted":"incomplete"),I(id));END(d,OK);
}
Status admit_assign(Db *d,int id,int reviewer){
    START(d);CHECK(d,HAS(d,"SELECT COUNT(*) FROM accounts WHERE id=? AND status='active' AND role IN ('admin','faculty')",I(reviewer)),DENIED);
    CHECK(d,HAS(d,"SELECT COUNT(*) FROM applications WHERE id=? AND docs_ok=1 AND reviewer_id IS NULL AND status='submitted'",I(id)),CONFLICT);
    WRITE(d,"UPDATE applications SET reviewer_id=? WHERE id=?",I(reviewer),I(id));END(d,OK);
}
Status admit_decide(Db *d,int id,int reviewer,const char *decision,const char *reason,const char *expiry){
    if(!decision||!valid_text(reason,255)||!(SAME(decision,"accepted")||SAME(decision,"declined")||SAME(decision,"waitlisted"))||(SAME(decision,"accepted")&&!valid_date(expiry)))return INVALID;
    START(d);CHECK(d,HAS(d,"SELECT COUNT(*) FROM applications WHERE id=? AND docs_ok=1 AND reviewer_id=? AND status IN ('submitted','waitlisted')",I(id),I(reviewer)),CONFLICT);
    WRITE(d,"INSERT INTO decisions(application_id,reviewer_id,reason,decision,expires_on) VALUES(?,?,?,?,?)",I(id),I(reviewer),S(reason),S(decision),expiry?S(expiry):N);
    WRITE(d,"UPDATE applications SET status=? WHERE id=?",S(decision),I(id));END(d,OK);
}
Status admit_expire(Db *d,int id,const char *today,const char *new_expiry){
    if(!valid_date(today)||!valid_date(new_expiry)||strcmp(today,new_expiry)>=0)return INVALID;
    START(d);CHECK(d,HAS(d,"SELECT COUNT(*) FROM applications a JOIN decisions b ON b.application_id=a.id WHERE a.id=? AND a.status='accepted' AND b.id=(SELECT MAX(id) FROM decisions WHERE application_id=a.id) AND b.expires_on<?",I(id),S(today)),CONFLICT);
    WRITE(d,"UPDATE applications SET status='expired' WHERE id=?",I(id));
    int next=(int)VAL(d,"SELECT b.id FROM applications a JOIN applications b ON a.intake=b.intake AND a.department_id=b.department_id WHERE a.id=? AND b.status='waitlisted' AND b.docs_ok=1 ORDER BY b.submitted_at,b.id LIMIT 1",I(id));
    if(next){WRITE(d,"INSERT INTO decisions(application_id,reviewer_id,reason,decision,expires_on) SELECT id,reviewer_id,'waitlist promotion','accepted',? FROM applications WHERE id=?",S(new_expiry),I(next));WRITE(d,"UPDATE applications SET status='accepted' WHERE id=?",I(next));}
    END(d,OK);
}
