#include "internal.h"
/* Three module-specific report queries; report number is 1 through 3. */
static const char *queries[3] = {"SELECT exam_id,COUNT(*) AS shortfall FROM candidates WHERE status='unassigned' GROUP BY exam_id","SELECT a.exam_id,b.exam_id,a.faculty_id FROM exam_rooms a JOIN exam_rooms b ON a.faculty_id=b.faculty_id AND a.exam_id<b.exam_id JOIN exams x ON x.id=a.exam_id JOIN exams y ON y.id=b.exam_id WHERE x.status<>'cancelled' AND y.status<>'cancelled' AND x.starts_at<y.ends_at AND y.starts_at<x.ends_at","SELECT exam_id,status,COUNT(*) FROM candidates GROUP BY exam_id,status"};
Status exam_report(Db *d,int num,Rows *r){
    if(num<1||num>3||!r)return INVALID;
    return QUERY(d,r,queries[num-1])?OK:DB_ERROR;
}
