#include "internal.h"
/* Three module-specific report queries; report number is 1 through 3. */
static const char *queries[3] = {"SELECT o.id,o.capacity,COUNT(r.id) FROM offerings o LEFT JOIN registrations r ON r.offering_id=o.id AND r.status='confirmed' GROUP BY o.id,o.capacity","SELECT offering_id,COUNT(*) FROM registrations WHERE status='waiting' GROUP BY offering_id","SELECT o.term,COUNT(*) FROM registrations r JOIN offerings o ON o.id=r.offering_id WHERE r.status='cancelled' GROUP BY o.term"};
Status reg_report(Db *d,int num,Rows *r){
    if(num<1||num>3||!r)return INVALID;
    return QUERY(d,r,queries[num-1])?OK:DB_ERROR;
}
