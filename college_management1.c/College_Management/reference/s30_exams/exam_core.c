#include "internal.h"
extern int exam_qualify(int,int,double);
extern int exam_validate_duration(int);
extern int exam_validate_marks(int);
static int timeline(const char *a,const char *b,int duration){
 if(!valid_datetime(a)||!valid_datetime(b)||strcmp(a,b)>=0||!exam_validate_duration(duration))return 0;
 /* Current exam slots are within a calendar day. */
 if(strncmp(a,b,10))return 0;
 int start=atoi(a+11)*60+atoi(a+14),end=atoi(b+11)*60+atoi(b+14);
 return end-start==duration;
}
Status exam_create(Db *d,int off,const char *start,const char *end,int duration,int max,int threshold){
 if(!timeline(start,end,duration)||!exam_validate_marks(max)||!PCT(threshold))return INVALID;
 START(d);CHECK(d,HAS(d,"SELECT COUNT(*) FROM offerings WHERE id=?",I(off)),MISSING);
 WRITE(d,"INSERT INTO exams(offering_id,starts_at,ends_at,duration_min,max_marks,threshold) VALUES(?,?,?,?,?,?)",I(off),S(start),S(end),I(duration),I(max),I(threshold));END(d,OK);
}
static int room_conflict(Db *d,int exam,const char *room,int fac,const char *start,const char *end){
 return HAS(d,"SELECT COUNT(*) FROM exam_rooms r JOIN exams e ON e.id=r.exam_id WHERE e.id<>? AND e.status<>'cancelled' AND (r.room=? OR r.faculty_id=?) AND e.starts_at<? AND e.ends_at>?",I(exam),S(room),I(fac),S(end),S(start))||
 HAS(d,"SELECT COUNT(*) FROM unavailable WHERE faculty_id=? AND day_on=DATE(?)",I(fac),S(start));
}
Status exam_room(Db *d,int exam,const char *room,int cap,int fac){
 if(!valid_text(room,64)||cap<=0)return INVALID;
 START(d);CHECK(d,active_faculty(d,fac),MISSING);
 Rows r={0};GET(d,&r,"SELECT starts_at,ends_at FROM exams WHERE id=? AND status='draft'",I(exam));
 char start[32],end[32];snprintf(start,sizeof start,"%s",str(&r,0,0));snprintf(end,sizeof end,"%s",str(&r,0,1));rows_free(&r);
 CHECK(d,start[0],MISSING);CHECK(d,!room_conflict(d,exam,room,fac,start,end),CONFLICT);
 CHECK(d,!HAS(d,"SELECT COUNT(*) FROM exam_rooms WHERE exam_id=? AND (room=? OR faculty_id=?)",I(exam),S(room),I(fac)),CONFLICT);
 WRITE(d,"INSERT INTO exam_rooms(exam_id,room,capacity,faculty_id) VALUES(?,?,?,?)",I(exam),S(room),I(cap),I(fac));END(d,OK);
}
static Status publish_locked(Db *d,int exam){
 Rows e={0},students={0},rooms={0};Status s=OK;
 GET(d,&e,"SELECT offering_id,threshold,starts_at,ends_at,version_no,status FROM exams WHERE id=?",I(exam));
 if(!e.rows){s=MISSING;goto done;}
 int off=(int)cell(&e,0,0),threshold=(int)cell(&e,0,1),version=(int)cell(&e,0,4)+1;
 if(!SAME(str(&e,0,5),"draft")){s=CONFLICT;goto done;}
 GET(d,&rooms,"SELECT id,capacity,room,faculty_id FROM exam_rooms WHERE exam_id=? ORDER BY id",I(exam));
 if(!rooms.rows){s=CONFLICT;goto done;}
 for(size_t j=0;j<rooms.rows;j++)if(room_conflict(d,exam,str(&rooms,j,2),(int)cell(&rooms,j,3),str(&e,0,2),str(&e,0,3))){s=CONFLICT;goto done;}
 GET(d,&students,"SELECT s.id FROM students s JOIN registrations r ON r.student_id=s.id WHERE r.offering_id=? AND r.status='confirmed' AND s.status='active' ORDER BY s.roll_no,s.id",I(off));
 if(!RUN(d,"DELETE FROM candidates WHERE exam_id=?",I(exam))){s=DB_ERROR;goto done;}
 size_t room=0;int seat=1;
 for(size_t i=0;i<students.rows;i++){
  int stu=(int)cell(&students,i,0),p=0,t=0;
  attendance_counts(d,stu,off,&p,&t);
  int qual=exam_qualify(p,t,(double)threshold);
  const char *state=qual==1?"eligible":qual==0?"ineligible":"review";
  Arg rid=N,sid=N;
  if(qual==1){
   if(HAS(d,"SELECT COUNT(*) FROM candidates c JOIN exams x ON x.id=c.exam_id WHERE c.student_id=? AND x.id<>? AND x.status='published' AND c.status='seated' AND x.starts_at<? AND x.ends_at>?",I(stu),I(exam),S(str(&e,0,3)),S(str(&e,0,2)))){s=CONFLICT;goto done;}
   while(room<rooms.rows&&seat>cell(&rooms,room,1)){room++;seat=1;}
   if(room<rooms.rows){rid=I(cell(&rooms,room,0));sid=I(seat++);state="seated";}else state="unassigned";
  }
  if(!RUN(d,"INSERT INTO candidates(exam_id,student_id,room_id,seat,status) VALUES(?,?,?,?,?)",I(exam),I(stu),rid,sid,S(state))){s=DB_ERROR;goto done;}
 }
 if(!RUN(d,"INSERT INTO roster_versions(exam_id,version_no,starts_at,ends_at) VALUES(?,?,?,?)",I(exam),I(version),S(str(&e,0,2)),S(str(&e,0,3)))){s=DB_ERROR;goto done;}
 int ver=id_last(d);
 if(!RUN(d,"INSERT INTO roster_members(version_id,student_id,room_id,seat,status) SELECT ?,student_id,room_id,seat,status FROM candidates WHERE exam_id=?",I(ver),I(exam))||
 !RUN(d,"UPDATE exams SET status='published',version_no=? WHERE id=?",I(version),I(exam)))s=DB_ERROR;
done:rows_free(&e);rows_free(&students);rows_free(&rooms);return s;
}
Status exam_publish(Db *d,int exam){START(d);Status s=publish_locked(d,exam);END(d,s);}
Status exam_reschedule(Db *d,int exam,const char *start,const char *end,int duration){
 if(!timeline(start,end,duration))return INVALID;
 START(d);CHECK(d,HAS(d,"SELECT COUNT(*) FROM exams WHERE id=? AND status='published'",I(exam)),MISSING);
 CHECK(d,!HAS(d,"SELECT COUNT(*) FROM scores s JOIN candidates c ON c.id=s.candidate_id WHERE c.exam_id=?",I(exam)),CONFLICT);
 WRITE(d,"UPDATE exams SET starts_at=?,ends_at=?,duration_min=?,status='draft' WHERE id=?",S(start),S(end),I(duration),I(exam));
 Status s=publish_locked(d,exam);END(d,s);
}
