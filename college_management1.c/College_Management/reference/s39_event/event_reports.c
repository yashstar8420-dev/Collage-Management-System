#include "internal.h"
/* Three module-specific report queries; report number is 1 through 3. */
static const char *queries[3] = {"SELECT event_id,100.0*SUM(CASE WHEN status='attended' THEN 1 ELSE 0 END)/COUNT(*) FROM participants WHERE status IN ('confirmed','attended') GROUP BY event_id","SELECT venue,COUNT(*) FROM events GROUP BY venue","SELECT event_id,student_id,cert_ref FROM participants WHERE status='attended'"};
Status event_report(Db *d,int num,Rows *r){
    if(num<1||num>3||!r)return INVALID;
    return QUERY(d,r,queries[num-1])?OK:DB_ERROR;
}
