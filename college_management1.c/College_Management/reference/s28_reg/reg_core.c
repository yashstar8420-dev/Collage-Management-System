#include "internal.h"
static int open_offering(Db *d,int id,const char *today){
 return HAS(d,"SELECT COUNT(*) FROM offerings WHERE id=? AND status='active' AND opens_on<=? AND closes_on>=?",I(id),S(today),S(today));
}
Status reg_promote_locked(Db *d,int offering,const char *today){
 if(!open_offering(d,offering,today))return MISSING;
 int capacity=(int)VAL(d,"SELECT capacity FROM offerings WHERE id=?",I(offering));
 while(confirmed_count(d,offering)<capacity){
  int id=(int)VAL(d,"SELECT r.id FROM registrations r JOIN students s ON s.id=r.student_id WHERE r.offering_id=? AND r.status='waiting' AND s.status='active' ORDER BY r.seq_no,r.id LIMIT 1",I(offering));
  if(!id)break;
  if(!RUN(d,"UPDATE registrations SET status='confirmed',agreed_fee=(SELECT fee FROM offerings WHERE id=?),confirmed_at=CURRENT_TIMESTAMP WHERE id=?",I(offering),I(id))||
     !RUN(d,"INSERT INTO reg_events(registration_id,action,reason) VALUES(?,'promote','FIFO seat released')",I(id)))return DB_ERROR;
 }
 return d->failed?DB_ERROR:OK;
}
Status reg_reserve(Db *d,int student,int off,const char *today,int *out){
 if(!valid_date(today)||!out)return INVALID;
 START(d);CHECK(d,active_student(d,student)&&open_offering(d,off,today),CONFLICT);
 CHECK(d,!HAS(d,"SELECT COUNT(*) FROM registrations WHERE student_id=? AND offering_id=?",I(student),I(off)),CONFLICT);
 Status p=reg_promote_locked(d,off,today);CHECK(d,p==OK,p);
 int seq=(int)VAL(d,"SELECT COALESCE(MAX(seq_no),0)+1 FROM registrations WHERE offering_id=?",I(off));
 int cap=(int)VAL(d,"SELECT capacity FROM offerings WHERE id=?",I(off));
 int confirmed=confirmed_count(d,off)<cap;
 Money fee=confirmed?VAL(d,"SELECT fee FROM offerings WHERE id=?",I(off)):0;
 WRITE(d,"INSERT INTO registrations(student_id,offering_id,agreed_fee,seq_no,status) VALUES(?,?,?,?,?)",I(student),I(off),I(fee),I(seq),S(confirmed?"confirmed":"waiting"));
 *out=id_last(d);
 if(confirmed)WRITE(d,"UPDATE registrations SET confirmed_at=CURRENT_TIMESTAMP WHERE id=?",I(*out));
 WRITE(d,"INSERT INTO reg_events(registration_id,action,reason) VALUES(?,?,?)",I(*out),S(confirmed?"confirmed":"queued"),S("new request"));END(d,confirmed?OK:WAITING);
}
Status reg_promote(Db *d,int off,const char *today){
 if(!valid_date(today))return INVALID;
 START(d);Status s=reg_promote_locked(d,off,today);END(d,s);
}
Status reg_cancel(Db *d,int id,const char *reason,const char *today){
 if(!valid_text(reason,255)||!valid_date(today))return INVALID;
 START(d);int off=(int)VAL(d,"SELECT offering_id FROM registrations WHERE id=? AND status IN ('confirmed','waiting')",I(id));CHECK(d,off,MISSING);
 /* Financial reconciliation must be explicitly completed before cancellation. */
 CHECK(d,!HAS(d,"SELECT COUNT(*) FROM assessments WHERE registration_id=?",I(id)),CONFLICT);
 WRITE(d,"UPDATE registrations SET status='cancelled',cancelled_at=CURRENT_TIMESTAMP WHERE id=?",I(id));
 WRITE(d,"INSERT INTO reg_events(registration_id,action,reason) VALUES(?,'cancel',?)",I(id),S(reason));
 Status s=reg_promote_locked(d,off,today);END(d,s==MISSING?OK:s);
}
