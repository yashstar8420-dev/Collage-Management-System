#include "internal.h"
static int stop_ok(Db *d,int trip,int stop){return HAS(d,"SELECT COUNT(*) FROM trips t JOIN stops s ON s.route_id=t.route_id WHERE t.id=? AND s.id=?",I(trip),I(stop));}
static int free_seat(Db *d,int trip,int requested){
 int cap=(int)VAL(d,"SELECT capacity FROM trips WHERE id=?",I(trip));if(requested<0||requested>cap)return -1;
 for(int k=requested?requested:1;k<=(requested?requested:cap);k++)
  if(!HAS(d,"SELECT COUNT(*) FROM passes WHERE trip_id=? AND seat=? AND status='confirmed'",I(trip),I(k)))return k;
 return 0;
}
static Status promote(Db *d,int trip){
 int seat=free_seat(d,trip,0);if(seat<=0)return OK;
 int id=(int)VAL(d,"SELECT p.id FROM passes p JOIN students s ON s.id=p.student_id JOIN trips t ON t.id=p.trip_id JOIN stops x ON x.id=p.stop_id AND x.route_id=t.route_id WHERE p.trip_id=? AND p.status='waiting' AND s.status='active' ORDER BY p.requested_at,p.id LIMIT 1",I(trip));
 if(id&&!RUN(d,"UPDATE passes SET seat=?,status='confirmed' WHERE id=?",I(seat),I(id)))return DB_ERROR;
 return OK;
}
Status bus_route(Db *d,const char *label,const char *direction){
 if(!valid_text(label,100)||!valid_text(direction,20))return INVALID;
 START(d);CHECK(d,!HAS(d,"SELECT COUNT(*) FROM routes WHERE label=? AND direction=?",S(label),S(direction)),CONFLICT);
 WRITE(d,"INSERT INTO routes(label,direction) VALUES(?,?)",S(label),S(direction));END(d,OK);
}
Status bus_stop(Db *d,int route,int pos,const char *name,const char *time){
 if(pos<1||!valid_text(name,100)||!time||strlen(time)!=5||time[2]!=':'||atoi(time)>23||atoi(time+3)>59)return INVALID;
 START(d);CHECK(d,HAS(d,"SELECT COUNT(*) FROM routes WHERE id=?",I(route)),MISSING);
 CHECK(d,!HAS(d,"SELECT COUNT(*) FROM stops WHERE route_id=? AND position=?",I(route),I(pos)),CONFLICT);
 WRITE(d,"INSERT INTO stops(route_id,position,name,dep_time) VALUES(?,?,?,?)",I(route),I(pos),S(name),S(time));END(d,OK);
}
Status bus_trip(Db *d,int route,const char *vehicle,const char *term,int cap){
 if(!valid_text(vehicle,64)||!TERM(term)||cap<1||cap>500)return INVALID;
 START(d);CHECK(d,HAS(d,"SELECT COUNT(*) FROM routes WHERE id=?",I(route)),MISSING);
 CHECK(d,!HAS(d,"SELECT COUNT(*) FROM trips WHERE route_id=? AND vehicle=? AND term=?",I(route),S(vehicle),S(term)),CONFLICT);
 WRITE(d,"INSERT INTO trips(route_id,vehicle,term,capacity) VALUES(?,?,?,?)",I(route),S(vehicle),S(term),I(cap));END(d,OK);
}
Status bus_reserve(Db *d,int trip,int stu,int stop,int requested){
 START(d);CHECK(d,active_student(d,stu)&&stop_ok(d,trip,stop),INVALID);
 CHECK(d,!HAS(d,"SELECT COUNT(*) FROM passes WHERE trip_id=? AND student_id=?",I(trip),I(stu)),CONFLICT);
 int seat=free_seat(d,trip,requested);CHECK(d,seat>=0,INVALID);CHECK(d,!requested||seat,CONFLICT);
 WRITE(d,"INSERT INTO passes(trip_id,student_id,stop_id,seat,status) VALUES(?,?,?,?,?)",I(trip),I(stu),I(stop),seat?I(seat):N,S(seat?"confirmed":"waiting"));END(d,seat?OK:WAITING);
}
Status bus_cancel(Db *d,int id){
 START(d);int trip=(int)VAL(d,"SELECT trip_id FROM passes WHERE id=? AND status IN ('confirmed','waiting')",I(id));CHECK(d,trip,MISSING);
 WRITE(d,"UPDATE passes SET seat=NULL,status='cancelled' WHERE id=?",I(id));WRITE(d,"INSERT INTO pass_history(pass_id,detail) VALUES(?,'cancelled')",I(id));
 Status s=promote(d,trip);END(d,s);
}
Status bus_transfer(Db *d,int id,int trip,int stop){
 START(d);int old=(int)VAL(d,"SELECT trip_id FROM passes WHERE id=? AND status='confirmed'",I(id));CHECK(d,old&&old!=trip&&stop_ok(d,trip,stop),INVALID);
 int seat=free_seat(d,trip,0);CHECK(d,seat>0,CONFLICT);
 CHECK(d,!HAS(d,"SELECT COUNT(*) FROM passes p JOIN passes q ON p.student_id=q.student_id WHERE p.id=? AND q.trip_id=?",I(id),I(trip)),CONFLICT);
 WRITE(d,"UPDATE passes SET trip_id=?,stop_id=?,seat=? WHERE id=?",I(trip),I(stop),I(seat),I(id));WRITE(d,"INSERT INTO pass_history(pass_id,detail) VALUES(?,'trip transfer')",I(id));Status s=promote(d,old);END(d,s);
}
