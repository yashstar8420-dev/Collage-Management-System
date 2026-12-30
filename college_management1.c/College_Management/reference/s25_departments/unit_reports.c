#include "internal.h"
/* Three module-specific report queries; report number is 1 through 3. */
static const char *queries[3] = {"SELECT d.id,d.code,COUNT(f.id) FROM departments d LEFT JOIN faculty f ON f.department_id=d.id AND f.status='active' GROUP BY d.id,d.code","SELECT department_id,COUNT(*) FROM courses GROUP BY department_id","SELECT id,course_id,target_id,requested_at FROM move_requests WHERE status='pending' ORDER BY requested_at,id"};
Status unit_report(Db *d,int num,Rows *r){
    if(num<1||num>3||!r)return INVALID;
    return QUERY(d,r,queries[num-1])?OK:DB_ERROR;
}
