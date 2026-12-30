#include "internal.h"
/* Three module-specific report queries; report number is 1 through 3. */
static const char *queries[3] = {"SELECT t.id,t.capacity,COUNT(p.id) FROM trips t LEFT JOIN passes p ON p.trip_id=t.id AND p.status='confirmed' GROUP BY t.id,t.capacity","SELECT p.trip_id,s.position,s.name,p.student_id,p.seat FROM passes p JOIN stops s ON s.id=p.stop_id WHERE p.status='confirmed' ORDER BY p.trip_id,s.position,p.seat","SELECT trip_id,student_id,requested_at FROM passes WHERE status='waiting' ORDER BY trip_id,requested_at,id"};
Status bus_report(Db *d,int num,Rows *r){
    if(num<1||num>3||!r)return INVALID;
    return QUERY(d,r,queries[num-1])?OK:DB_ERROR;
}
