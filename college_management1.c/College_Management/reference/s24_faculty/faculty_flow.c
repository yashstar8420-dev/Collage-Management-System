#include "internal.h"
Status faculty_find(Db *d,const char *term,const char *qual,Rows *r){
 if(!TERM(term)||!qual||strlen(qual)>120||!r)return INVALID;
 char p[124];snprintf(p,sizeof p,"%%%s%%",qual);
 return GET(d,r,"SELECT f.id,f.code,f.name,f.qualification,f.hour_limit-COALESCE((SELECT SUM(t.hours_week) FROM teaching t WHERE t.faculty_id=f.id AND t.term=?),0) AS remaining FROM faculty f WHERE f.status='active' AND f.qualification LIKE ? ORDER BY remaining DESC,f.code",S(term),S(p))?OK:DB_ERROR;
}
Status faculty_close(Db *d,int id){
 START(d);CHECK(d,active_faculty(d,id),MISSING);
 CHECK(d,!HAS(d,"SELECT COUNT(*) FROM departments WHERE head_id=?",I(id)),CONFLICT);
 CHECK(d,!HAS(d,"SELECT COUNT(*) FROM exam_rooms r JOIN exams e ON e.id=r.exam_id WHERE r.faculty_id=? AND e.ends_at>=CURRENT_TIMESTAMP AND e.status<>'cancelled'",I(id)),CONFLICT);
 CHECK(d,!HAS(d,"SELECT COUNT(*) FROM events WHERE faculty_id=? AND ends_at>=CURRENT_TIMESTAMP",I(id)),CONFLICT);
 CHECK(d,!HAS(d,"SELECT COUNT(*) FROM teaching t JOIN offerings o ON o.course_id=t.course_id AND o.term=t.term WHERE t.faculty_id=? AND o.status='active'",I(id)),CONFLICT);
 WRITE(d,"UPDATE faculty SET status='inactive' WHERE id=?",I(id));END(d,OK);
}
