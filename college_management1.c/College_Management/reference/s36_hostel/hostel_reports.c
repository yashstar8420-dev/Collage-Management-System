#include "internal.h"
/* Three module-specific report queries; report number is 1 through 3. */
static const char *queries[3] = {"SELECT hostel,status,COUNT(*) FROM hostel_beds GROUP BY hostel,status","SELECT id,student_id,hostel,requested_at FROM stays WHERE status='waiting' ORDER BY requested_at,id","SELECT id,hostel,room_no,bed_no FROM hostel_beds WHERE status='inspection'"};
Status hostel_report(Db *d,int num,Rows *r){
    if(num<1||num>3||!r)return INVALID;
    return QUERY(d,r,queries[num-1])?OK:DB_ERROR;
}
