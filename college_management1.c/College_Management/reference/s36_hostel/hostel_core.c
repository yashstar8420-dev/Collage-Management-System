#include "internal.h"
static Status hostel_promote(Db *d,int bed,const char *date){
 int stay=(int)VAL(d,"SELECT s.id FROM stays s JOIN students t ON t.id=s.student_id JOIN hostel_beds b ON b.hostel=s.hostel WHERE b.id=? AND s.status='waiting' AND t.status='active' ORDER BY s.requested_at,s.id LIMIT 1",I(bed));
 if(!stay)return OK;
 if(!RUN(d,"UPDATE stays SET bed_id=?,from_day=?,status='active' WHERE id=?",I(bed),S(date),I(stay))||!RUN(d,"UPDATE hostel_beds SET status='occupied' WHERE id=?",I(bed)))return DB_ERROR;
 return OK;
}
Status hostel_bed(Db *d,const char *hostel,const char *room,const char *bed,int blocked){
 if(!valid_text(hostel,64)||!valid_text(room,16)||!valid_text(bed,16))return INVALID;
 START(d);CHECK(d,!HAS(d,"SELECT COUNT(*) FROM hostel_beds WHERE hostel=? AND room_no=? AND bed_no=?",S(hostel),S(room),S(bed)),CONFLICT);
 WRITE(d,"INSERT INTO hostel_beds(hostel,room_no,bed_no,status) VALUES(?,?,?,?)",S(hostel),S(room),S(bed),S(blocked?"blocked":"free"));END(d,OK);
}
Status hostel_allocate(Db *d,int stu,const char *hostel,const char *date){
 if(!valid_text(hostel,64)||!valid_date(date))return INVALID;
 START(d);CHECK(d,active_student(d,stu)&&HAS(d,"SELECT COUNT(*) FROM hostel_beds WHERE hostel=?",S(hostel)),MISSING);
 CHECK(d,!HAS(d,"SELECT COUNT(*) FROM stays WHERE student_id=? AND status IN ('waiting','active')",I(stu)),CONFLICT);
 int bed=(int)VAL(d,"SELECT id FROM hostel_beds WHERE hostel=? AND status='free' ORDER BY id LIMIT 1",S(hostel));
 WRITE(d,"INSERT INTO stays(student_id,bed_id,hostel,from_day,status) VALUES(?,?,?,?,?)",I(stu),bed?I(bed):N,S(hostel),bed?S(date):N,S(bed?"active":"waiting"));
 if(bed){WRITE(d,"UPDATE hostel_beds SET status='occupied' WHERE id=?",I(bed));}
 END(d,bed?OK:WAITING);
}
Status hostel_move(Db *d,int stay,int dest,const char *date){
 if(!valid_date(date))return INVALID;
 START(d);int old=(int)VAL(d,"SELECT bed_id FROM stays WHERE id=? AND status='active'",I(stay));CHECK(d,old&&HAS(d,"SELECT COUNT(*) FROM hostel_beds WHERE id=? AND status='free'",I(dest)),CONFLICT);
 WRITE(d,"UPDATE stays SET status='moved',to_day=? WHERE id=?",S(date),I(stay));
 WRITE(d,"INSERT INTO stays(student_id,bed_id,hostel,from_day,status) SELECT s.student_id,b.id,b.hostel,?,'active' FROM stays s JOIN hostel_beds b ON b.id=? WHERE s.id=?",S(date),I(dest),I(stay));
 WRITE(d,"UPDATE hostel_beds SET status='inspection' WHERE id=?",I(old));WRITE(d,"UPDATE hostel_beds SET status='occupied' WHERE id=?",I(dest));END(d,OK);
}
Status hostel_vacate(Db *d,int stay,const char *date){
 if(!valid_date(date))return INVALID;
 START(d);int bed=(int)VAL(d,"SELECT bed_id FROM stays WHERE id=? AND status='active'",I(stay));CHECK(d,bed,MISSING);
 WRITE(d,"UPDATE stays SET status='departed',to_day=? WHERE id=?",S(date),I(stay));WRITE(d,"UPDATE hostel_beds SET status='inspection' WHERE id=?",I(bed));END(d,OK);
}
Status hostel_inspect(Db *d,int bed,int pass,const char *date){
 if(!valid_date(date))return INVALID;
 START(d);CHECK(d,HAS(d,"SELECT COUNT(*) FROM hostel_beds WHERE id=? AND status='inspection'",I(bed)),CONFLICT);
 WRITE(d,"INSERT INTO inspections(bed_id,result,day_on) VALUES(?,?,?)",I(bed),S(pass?"pass":"fail"),S(date));
 if(pass){WRITE(d,"UPDATE hostel_beds SET status='free' WHERE id=?",I(bed));Status s=hostel_promote(d,bed,date);END(d,s);}END(d,OK);
}
