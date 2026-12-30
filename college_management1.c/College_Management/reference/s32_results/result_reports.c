#include "internal.h"
/* Three module-specific report queries; report number is 1 through 3. */
static const char *queries[3] = {"SELECT term,grade,COUNT(*) FROM results WHERE status='published' GROUP BY term,grade","SELECT term,student_id,rank_no,100.0*earned/possible FROM results WHERE status='published' ORDER BY term,rank_no,student_id","SELECT DISTINCT c.student_id,o.term FROM candidates c JOIN exams e ON e.id=c.exam_id JOIN offerings o ON o.id=e.offering_id LEFT JOIN scores s ON s.candidate_id=c.id WHERE e.status='published' AND (s.id IS NULL OR s.state<>'verified')"};
Status result_report(Db *d,int num,Rows *r){
    if(num<1||num>3||!r)return INVALID;
    return QUERY(d,r,queries[num-1])?OK:DB_ERROR;
}
