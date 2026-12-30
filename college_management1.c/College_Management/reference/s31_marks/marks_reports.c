#include "internal.h"
/* Three module-specific report queries; report number is 1 through 3. */
static const char *queries[3] = {"SELECT c.exam_id,c.id,c.student_id FROM candidates c LEFT JOIN scores s ON s.candidate_id=c.id WHERE c.status='seated' AND s.id IS NULL","SELECT c.exam_id,AVG(s.marks) AS average FROM scores s JOIN candidates c ON c.id=s.candidate_id WHERE s.state='verified' GROUP BY c.exam_id","SELECT score_id,COUNT(*) FROM score_edits GROUP BY score_id"};
Status marks_report(Db *d,int num,Rows *r){
    if(num<1||num>3||!r)return INVALID;
    return QUERY(d,r,queries[num-1])?OK:DB_ERROR;
}
