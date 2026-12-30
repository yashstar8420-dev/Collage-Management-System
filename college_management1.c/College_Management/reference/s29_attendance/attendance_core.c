#include "internal.h"
Status attendance_session(Db *d,int off,const char *starts,int *out){
 if(!valid_datetime(starts)||!out)return INVALID;
 START(d);CHECK(d,HAS(d,"SELECT COUNT(*) FROM offerings WHERE id=?",I(off)),MISSING);
 CHECK(d,!HAS(d,"SELECT COUNT(*) FROM sessions WHERE offering_id=? AND starts_at=?",I(off),S(starts)),CONFLICT);
 WRITE(d,"INSERT INTO sessions(offering_id,starts_at) VALUES(?,?)",I(off),S(starts));*out=id_last(d);
 WRITE(d,"INSERT INTO marks_present(session_id,registration_id) SELECT ?,id FROM registrations WHERE offering_id=? AND confirmed_at IS NOT NULL AND confirmed_at<=? AND (cancelled_at IS NULL OR cancelled_at>?)",I(*out),I(off),S(starts),S(starts));END(d,OK);
}
Status attendance_mark(Db *d,int session,int reg,const char *state,const char *reason){
 if(!state||!(SAME(state,"present")||SAME(state,"absent")||SAME(state,"unmarked")))return INVALID;
 START(d);Rows r={0};GET(d,&r,"SELECT m.id,m.state,s.status FROM marks_present m JOIN sessions s ON s.id=m.session_id WHERE m.session_id=? AND m.registration_id=?",I(session),I(reg));
 int id=(int)cell(&r,0,0),closed=SAME(str(&r,0,2),"closed"),cancel=SAME(str(&r,0,2),"cancelled");
 char old[20];snprintf(old,sizeof old,"%s",str(&r,0,1));rows_free(&r);
 CHECK(d,id,MISSING);CHECK(d,!cancel&&(!closed||(valid_text(reason,255)&&!SAME(state,"unmarked"))),CONFLICT);
 if(closed){WRITE(d,"INSERT INTO attendance_edits(entry_id,before_state,after_state,reason) VALUES(?,?,?,?)",I(id),S(old),S(state),S(reason));}
 WRITE(d,"UPDATE marks_present SET state=? WHERE id=?",S(state),I(id));END(d,OK);
}
Status attendance_close(Db *d,int id,int cancel){
 START(d);CHECK(d,HAS(d,"SELECT COUNT(*) FROM sessions WHERE id=? AND status='open'",I(id)),CONFLICT);
 CHECK(d,cancel||!HAS(d,"SELECT COUNT(*) FROM marks_present WHERE session_id=? AND state='unmarked'",I(id)),CONFLICT);
 WRITE(d,"UPDATE sessions SET status=? WHERE id=?",S(cancel?"cancelled":"closed"),I(id));END(d,OK);
}
Status attendance_counts(Db *d,int student,int off,int *present,int *total){
 if(!present||!total)return INVALID;
 Rows r={0};if(!GET(d,&r,"SELECT COALESCE(SUM(CASE WHEN m.state='present' THEN 1 ELSE 0 END),0),COUNT(*) FROM marks_present m JOIN sessions s ON s.id=m.session_id JOIN registrations r ON r.id=m.registration_id WHERE s.status='closed' AND r.student_id=? AND s.offering_id=?",I(student),I(off)))return DB_ERROR;
 *present=(int)cell(&r,0,0);*total=(int)cell(&r,0,1);rows_free(&r);return *total?OK:REVIEW;
}
