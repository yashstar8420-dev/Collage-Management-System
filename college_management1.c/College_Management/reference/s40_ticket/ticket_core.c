#include "internal.h"
Status ticket_submit(Db *d,int stu,const char *category,int source,const char *desc){
 if(!category||!valid_text(desc,255))return INVALID;
 START(d);CHECK(d,active_student(d,stu),MISSING);
 CHECK(d,(SAME(category,"hostel")&&HAS(d,"SELECT COUNT(*) FROM hostel_beds WHERE id=?",I(source)))||(SAME(category,"transport")&&HAS(d,"SELECT COUNT(*) FROM trips WHERE id=?",I(source))),INVALID);
 WRITE(d,"INSERT INTO tickets(student_id,category,source_id,description) VALUES(?,?,?,?)",I(stu),S(category),I(source),S(desc));END(d,OK);
}
Status ticket_assign(Db *d,int ticket,int staff){
 START(d);CHECK(d,HAS(d,"SELECT COUNT(*) FROM accounts WHERE id=? AND role IN ('admin','faculty') AND status='active'",I(staff)),DENIED);
 CHECK(d,HAS(d,"SELECT COUNT(*) FROM tickets WHERE id=? AND status<>'resolved'",I(ticket)),CONFLICT);
 WRITE(d,"UPDATE tickets SET assigned_to=?,status='active' WHERE id=?",I(staff),I(ticket));
 WRITE(d,"INSERT INTO responses(ticket_id,action,note) VALUES(?,'assign','assigned to staff')",I(ticket));END(d,OK);
}
Status ticket_resolve(Db *d,int ticket,const char *note){
 if(!valid_text(note,255))return INVALID;
 START(d);CHECK(d,HAS(d,"SELECT COUNT(*) FROM tickets WHERE id=? AND status IN ('active','reopened') AND assigned_to IS NOT NULL",I(ticket)),CONFLICT);
 WRITE(d,"INSERT INTO responses(ticket_id,action,note) VALUES(?,'resolve',?)",I(ticket),S(note));WRITE(d,"UPDATE tickets SET status='resolved' WHERE id=?",I(ticket));END(d,OK);
}
Status ticket_reopen(Db *d,int ticket,const char *note){
 if(!valid_text(note,255))return INVALID;
 START(d);CHECK(d,HAS(d,"SELECT COUNT(*) FROM tickets WHERE id=? AND status='resolved'",I(ticket)),CONFLICT);
 WRITE(d,"INSERT INTO responses(ticket_id,action,note) VALUES(?,'reopen',?)",I(ticket),S(note));WRITE(d,"UPDATE tickets SET status='reopened' WHERE id=?",I(ticket));END(d,OK);
}
