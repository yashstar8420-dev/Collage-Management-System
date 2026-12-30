#include "internal.h"
/* Aggregate each fact independently; joining raw fee and attendance rows would multiply values. */
Status summary_aggregate(Db *d,const char *term,int dep,Rows *r){
 if(!TERM(term)||!r||dep<0)return INVALID;
 const char *q="SELECT d.id,d.code,"
 "(SELECT COUNT(*) FROM registrations g JOIN offerings o ON g.offering_id=o.id JOIN students s ON s.id=g.student_id WHERE g.status='confirmed' AND o.term=? AND s.department_id=d.id),"
 "(SELECT COUNT(DISTINCT g.student_id) FROM registrations g JOIN offerings o ON g.offering_id=o.id JOIN students s ON s.id=g.student_id WHERE g.status='confirmed' AND o.term=? AND s.department_id=d.id),"
 "(SELECT COUNT(*) FROM marks_present m JOIN sessions x ON x.id=m.session_id JOIN offerings o ON o.id=x.offering_id JOIN registrations g ON g.id=m.registration_id JOIN students s ON s.id=g.student_id WHERE x.status='closed' AND o.term=? AND s.department_id=d.id AND m.state='present'),"
 "(SELECT COUNT(*) FROM marks_present m JOIN sessions x ON x.id=m.session_id JOIN offerings o ON o.id=x.offering_id JOIN registrations g ON g.id=m.registration_id JOIN students s ON s.id=g.student_id WHERE x.status='closed' AND o.term=? AND s.department_id=d.id),"
 "(SELECT COALESCE(SUM(a.amount),0) FROM assessments a JOIN registrations g ON g.id=a.registration_id JOIN offerings o ON o.id=g.offering_id JOIN students s ON s.id=g.student_id WHERE o.term=? AND s.department_id=d.id),"
 "(SELECT COALESCE(SUM(f.amount),0) FROM fee_entries f JOIN assessments a ON a.id=f.assessment_id JOIN registrations g ON g.id=a.registration_id JOIN offerings o ON o.id=g.offering_id JOIN students s ON s.id=g.student_id WHERE o.term=? AND s.department_id=d.id AND (f.kind='credit' OR (f.kind='reversal' AND EXISTS(SELECT 1 FROM fee_entries x WHERE x.id=f.reversed_id AND x.kind='credit')))),"
 "(SELECT COALESCE(SUM(f.amount),0) FROM fee_entries f JOIN assessments a ON a.id=f.assessment_id JOIN registrations g ON g.id=a.registration_id JOIN offerings o ON o.id=g.offering_id JOIN students s ON s.id=g.student_id WHERE o.term=? AND s.department_id=d.id AND (f.kind='payment' OR (f.kind='reversal' AND EXISTS(SELECT 1 FROM fee_entries x WHERE x.id=f.reversed_id AND x.kind='payment')))),"
 "(SELECT COUNT(*) FROM results r JOIN students s ON s.id=r.student_id WHERE r.term=? AND r.status='published' AND s.department_id=d.id),"
 "(SELECT COUNT(DISTINCT a.student_id) FROM career_offers f JOIN applications_jobs a ON a.id=f.application_id JOIN drives v ON v.id=a.drive_id JOIN students s ON s.id=a.student_id WHERE f.status='accepted' AND v.term=? AND s.department_id=d.id)"
 " FROM departments d WHERE (?=0 OR d.id=?) ORDER BY d.code";
 return GET(d,r,q,S(term),S(term),S(term),S(term),S(term),S(term),S(term),S(term),S(term),I(dep),I(dep))?OK:DB_ERROR;
}
Status summary_preset(Db *d,int acct,const char *label,const char *term,int dep,const char *metric){
 if(!valid_text(label,64)||!TERM(term)||!valid_text(metric,32)||dep<0)return INVALID;
 if(account_permit(d,acct,21,0,0)!=OK)return DENIED;
 START(d);CHECK(d,!dep||HAS(d,"SELECT COUNT(*) FROM departments WHERE id=?",I(dep)),MISSING);
 CHECK(d,!HAS(d,"SELECT COUNT(*) FROM campus_presets WHERE account_id=? AND label=?",I(acct),S(label)),CONFLICT);
 WRITE(d,"INSERT INTO campus_presets(account_id,label,term,department_id,metric) VALUES(?,?,?,?,?)",I(acct),S(label),S(term),dep?I(dep):N,S(metric));END(d,OK);
}
