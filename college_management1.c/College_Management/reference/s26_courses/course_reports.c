#include "internal.h"
/* Three module-specific report queries; report number is 1 through 3. */
static const char *queries[3] = {"SELECT o.id,o.term,o.capacity-COUNT(r.id) AS open_seats FROM offerings o LEFT JOIN registrations r ON r.offering_id=o.id AND r.status='confirmed' WHERE o.status='active' GROUP BY o.id,o.term,o.capacity","SELECT offering_id,amount,since_date FROM fee_history ORDER BY since_date,id","SELECT id,course_id,term FROM offerings WHERE status='closed'"};
Status course_report(Db *d,int num,Rows *r){
    if(num<1||num>3||!r)return INVALID;
    return QUERY(d,r,queries[num-1])?OK:DB_ERROR;
}
