#include "internal.h"
static Status promote(Db *d,int event){
 int cap=(int)VAL(d,"SELECT capacity FROM events WHERE id=?",I(event));
 int used=(int)VAL(d,"SELECT COUNT(*) FROM participants WHERE event_id=? AND status IN ('confirmed','attended')",I(event));
 while(used<cap){
  int id=(int)VAL(d,"SELECT p.id FROM participants p JOIN students s ON s.id=p.student_id WHERE p.event_id=? AND p.status='waiting' AND s.status='active' ORDER BY p.requested_at,p.id LIMIT 1",I(event));
  if(!id)break;
  if(!RUN(d,"UPDATE participants SET status='confirmed' WHERE id=?",I(id)))return DB_ERROR;
  used++;
 }return OK;
}
Status event_schedule(Db *d,const char *title,const char *venue,int fac,const char *start,const char *end,int cap){
 if(!TEXT(title)||!valid_text(venue,64)||!valid_datetime(start)||!valid_datetime(end)||strcmp(start,end)>=0||cap<1)return INVALID;
 START(d);CHECK(d,active_faculty(d,fac),MISSING);
 CHECK(d,!HAS(d,"SELECT COUNT(*) FROM unavailable WHERE faculty_id=? AND day_on BETWEEN DATE(?) AND DATE(?)",I(fac),S(start),S(end)),CONFLICT);
 CHECK(d,!HAS(d,"SELECT COUNT(*) FROM events WHERE (venue=? OR faculty_id=?) AND starts_at<? AND ends_at>?",S(venue),I(fac),S(end),S(start)),CONFLICT);
 CHECK(d,!HAS(d,"SELECT COUNT(*) FROM exam_rooms r JOIN exams e ON r.exam_id=e.id WHERE r.faculty_id=? AND e.status<>'cancelled' AND e.starts_at<? AND e.ends_at>?",I(fac),S(end),S(start)),CONFLICT);
 WRITE(d,"INSERT INTO events(title,venue,faculty_id,starts_at,ends_at,capacity) VALUES(?,?,?,?,?,?)",S(title),S(venue),I(fac),S(start),S(end),I(cap));END(d,OK);
}
Status event_register(Db *d,int event,int stu){
 START(d);int cap=(int)VAL(d,"SELECT capacity FROM events WHERE id=?",I(event));CHECK(d,cap&&active_student(d,stu),MISSING);
 CHECK(d,!HAS(d,"SELECT COUNT(*) FROM participants WHERE event_id=? AND student_id=?",I(event),I(stu)),CONFLICT);
 int yes=VAL(d,"SELECT COUNT(*) FROM participants WHERE event_id=? AND status IN ('confirmed','attended')",I(event))<cap;
 WRITE(d,"INSERT INTO participants(event_id,student_id,status) VALUES(?,?,?)",I(event),I(stu),S(yes?"confirmed":"waiting"));END(d,yes?OK:WAITING);
}
Status event_cancel(Db *d,int id){
 START(d);int event=(int)VAL(d,"SELECT event_id FROM participants WHERE id=? AND status IN ('waiting','confirmed')",I(id));CHECK(d,event,CONFLICT);
 WRITE(d,"UPDATE participants SET status='cancelled' WHERE id=?",I(id));Status s=promote(d,event);END(d,s);
}
Status event_resize(Db *d,int event,int cap){
 if(cap<1)return INVALID;
 START(d);CHECK(d,HAS(d,"SELECT COUNT(*) FROM events WHERE id=?",I(event)),MISSING);CHECK(d,cap>=VAL(d,"SELECT COUNT(*) FROM participants WHERE event_id=? AND status IN ('confirmed','attended')",I(event)),CONFLICT);
 WRITE(d,"UPDATE events SET capacity=? WHERE id=?",I(cap),I(event));Status s=promote(d,event);END(d,s);
}
Status event_check_in(Db *d,int id){
 START(d);if(HAS(d,"SELECT COUNT(*) FROM participants WHERE id=? AND status='attended'",I(id)))END(d,OK);
 CHECK(d,HAS(d,"SELECT COUNT(*) FROM participants WHERE id=? AND status='confirmed'",I(id)),CONFLICT);
 char cert[64];snprintf(cert,sizeof cert,"CERT-%d",id);WRITE(d,"UPDATE participants SET status='attended',checked_at=CURRENT_TIMESTAMP,cert_ref=? WHERE id=?",S(cert),I(id));END(d,OK);
}
