#include "internal.h"
extern int legacy_career_transition(const char *,const char *);
Status career_drive(Db *d,const char *employer,const char *title,const char *deadline,const char *term,int min,int dep){
 if(!TEXT(employer)||!TEXT(title)||!valid_date(deadline)||!TERM(term)||!PCT(min))return INVALID;
 START(d);CHECK(d,active_unit(d,dep),MISSING);
 WRITE(d,"INSERT INTO drives(employer,title,deadline,term,min_pct) VALUES(?,?,?,?,?)",S(employer),S(title),S(deadline),S(term),I(min));int drive=id_last(d);
 WRITE(d,"INSERT INTO drive_depts(drive_id,department_id) VALUES(?,?)",I(drive),I(dep));END(d,OK);
}
Status career_apply(Db *d,int drive,int stu,const char *today){
 if(!valid_date(today))return INVALID;
 START(d);CHECK(d,active_student(d,stu)&&HAS(d,"SELECT COUNT(*) FROM drives v JOIN drive_depts a ON a.drive_id=v.id JOIN students s ON s.department_id=a.department_id WHERE v.id=? AND s.id=? AND v.deadline>=?",I(drive),I(stu),S(today)),CONFLICT);
 CHECK(d,!HAS(d,"SELECT COUNT(*) FROM applications_jobs WHERE drive_id=? AND student_id=?",I(drive),I(stu)),CONFLICT);
 if(!HAS(d,"SELECT COUNT(*) FROM results r JOIN drives v ON v.term=r.term WHERE v.id=? AND r.student_id=? AND r.status='published'",I(drive),I(stu)))END(d,REVIEW);
 CHECK(d,HAS(d,"SELECT COUNT(*) FROM results r JOIN drives v ON v.term=r.term WHERE v.id=? AND r.student_id=? AND r.status='published' AND 100*r.earned>=v.min_pct*r.possible",I(drive),I(stu)),DENIED);
 WRITE(d,"INSERT INTO applications_jobs(drive_id,student_id) VALUES(?,?)",I(drive),I(stu));END(d,OK);
}
Status career_progress(Db *d,int app,const char *stage){
 if(!stage)return INVALID;
 START(d);Rows r={0};GET(d,&r,"SELECT status FROM applications_jobs WHERE id=?",I(app));char old[20];snprintf(old,sizeof old,"%s",str(&r,0,0));rows_free(&r);
 int transition=legacy_career_transition(old,stage);
 CHECK(d,transition,CONFLICT);
 WRITE(d,"UPDATE applications_jobs SET status=? WHERE id=?",S(stage),I(app));
 WRITE(d,"INSERT INTO rounds_log(application_id,stage,outcome) VALUES(?,?,'recorded')",I(app),S(stage));
 if(SAME(stage,"withdrawn")||SAME(stage,"rejected")){WRITE(d,"UPDATE rounds_log SET outcome='released' WHERE application_id=? AND stage='booking'",I(app));}
 END(d,OK);
}
Status career_slot(Db *d,int drive,const char *slot,int cap){
 if(!valid_datetime(slot)||cap<1)return INVALID;
 START(d);CHECK(d,HAS(d,"SELECT COUNT(*) FROM drives WHERE id=?",I(drive)),MISSING);
 CHECK(d,!HAS(d,"SELECT COUNT(*) FROM interview_slots WHERE drive_id=? AND slot=?",I(drive),S(slot)),CONFLICT);
 WRITE(d,"INSERT INTO interview_slots(drive_id,slot,capacity) VALUES(?,?,?)",I(drive),S(slot),I(cap));END(d,OK);
}
Status career_book(Db *d,int app,int slot){
 START(d);CHECK(d,HAS(d,"SELECT COUNT(*) FROM applications_jobs a JOIN interview_slots s ON s.drive_id=a.drive_id WHERE a.id=? AND s.id=? AND a.status='shortlisted'",I(app),I(slot)),CONFLICT);
 CHECK(d,!HAS(d,"SELECT COUNT(*) FROM rounds_log WHERE application_id=? AND stage='booking' AND outcome='booked'",I(app)),CONFLICT);
 CHECK(d,VAL(d,"SELECT COUNT(*) FROM rounds_log WHERE slot=? AND outcome='booked'",I(slot))<VAL(d,"SELECT capacity FROM interview_slots WHERE id=?",I(slot)),CONFLICT);
 WRITE(d,"INSERT INTO rounds_log(application_id,stage,slot,outcome) VALUES(?,'booking',?,'booked')",I(app),I(slot));END(d,OK);
}
Status career_offer(Db *d,int app,const char *status){
 if(!status||!(SAME(status,"pending")||SAME(status,"accepted")||SAME(status,"declined")))return INVALID;
 START(d);CHECK(d,HAS(d,"SELECT COUNT(*) FROM applications_jobs WHERE id=? AND status='selected'",I(app)),CONFLICT);
 if(HAS(d,"SELECT COUNT(*) FROM career_offers WHERE application_id=?",I(app))){
  CHECK(d,HAS(d,"SELECT COUNT(*) FROM career_offers WHERE application_id=? AND (status='pending' OR status=?)",I(app),S(status)),CONFLICT);
  WRITE(d,"UPDATE career_offers SET status=? WHERE application_id=?",S(status),I(app));
 }else{CHECK(d,SAME(status,"pending"),CONFLICT);WRITE(d,"INSERT INTO career_offers(application_id) VALUES(?)",I(app));}
 END(d,OK);
}
