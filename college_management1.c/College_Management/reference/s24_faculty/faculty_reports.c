#include "internal.h"
/* Three module-specific report queries; report number is 1 through 3. */
static const char *queries[3] = {"SELECT f.id,f.code,t.term,f.hour_limit,COALESCE(SUM(t.hours_week),0) AS allocated FROM faculty f LEFT JOIN teaching t ON f.id=t.faculty_id GROUP BY f.id,f.code,t.term,f.hour_limit ORDER BY f.id,t.term","SELECT faculty_id,day_on,reason FROM unavailable ORDER BY day_on","SELECT c.id,c.code,o.term FROM courses c JOIN offerings o ON o.course_id=c.id WHERE NOT EXISTS(SELECT 1 FROM teaching t WHERE t.course_id=c.id AND t.term=o.term)"};
Status faculty_report(Db *d,int num,Rows *r){
    if(num<1||num>3||!r)return INVALID;
    return QUERY(d,r,queries[num-1])?OK:DB_ERROR;
}
