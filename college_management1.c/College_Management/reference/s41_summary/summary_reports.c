#include "internal.h"
/* Three module-specific report queries; report number is 1 through 3. */
static const char *queries[3] = {"SELECT s.department_id,o.term,SUM(CASE WHEN m.state='present' THEN 1 ELSE 0 END),COUNT(*) FROM students s JOIN registrations r ON r.student_id=s.id JOIN marks_present m ON m.registration_id=r.id JOIN sessions x ON x.id=m.session_id JOIN offerings o ON o.id=x.offering_id WHERE x.status='closed' GROUP BY s.department_id,o.term","SELECT a.id,a.amount-COALESCE((SELECT SUM(f.amount) FROM fee_entries f WHERE f.assessment_id=a.id),0) FROM assessments a","SELECT v.term,COUNT(DISTINCT a.student_id) FROM career_offers f JOIN applications_jobs a ON a.id=f.application_id JOIN drives v ON v.id=a.drive_id WHERE f.status='accepted' GROUP BY v.term"};
Status summary_report(Db *d,int num,Rows *r){
    if(num<1||num>3||!r)return INVALID;
    return QUERY(d,r,queries[num-1])?OK:DB_ERROR;
}
