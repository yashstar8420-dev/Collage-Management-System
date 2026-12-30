#include "internal.h"
/* Three module-specific report queries; report number is 1 through 3. */
static const char *queries[3] = {"SELECT r.student_id,s.offering_id,SUM(CASE WHEN m.state='present' THEN 1 ELSE 0 END),COUNT(*) FROM marks_present m JOIN sessions s ON s.id=m.session_id JOIN registrations r ON r.id=m.registration_id WHERE s.status='closed' GROUP BY r.student_id,s.offering_id","SELECT m.session_id,m.registration_id FROM marks_present m JOIN sessions s ON s.id=m.session_id WHERE m.state='unmarked' AND s.status='open'","SELECT r.student_id,s.offering_id,100.0*SUM(CASE WHEN m.state='present' THEN 1 ELSE 0 END)/COUNT(*) FROM marks_present m JOIN sessions s ON s.id=m.session_id JOIN registrations r ON r.id=m.registration_id WHERE s.status='closed' GROUP BY r.student_id,s.offering_id HAVING 100*SUM(CASE WHEN m.state='present' THEN 1 ELSE 0 END)<75*COUNT(*)"};
Status attendance_report(Db *d,int num,Rows *r){
    if(num<1||num>3||!r)return INVALID;
    return QUERY(d,r,queries[num-1])?OK:DB_ERROR;
}
