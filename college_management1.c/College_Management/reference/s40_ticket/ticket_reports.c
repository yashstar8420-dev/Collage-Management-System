#include "internal.h"
/* Three module-specific report queries; report number is 1 through 3. */
static const char *queries[3] = {"SELECT category,COUNT(*) FROM tickets WHERE status<>'resolved' GROUP BY category","SELECT t.id,t.created_at,MAX(r.at_time) AS resolved_at FROM tickets t JOIN responses r ON r.ticket_id=t.id AND r.action='resolve' WHERE t.status='resolved' GROUP BY t.id,t.created_at","SELECT ticket_id,COUNT(*) FROM responses WHERE action='reopen' GROUP BY ticket_id"};
Status ticket_report(Db *d,int num,Rows *r){
    if(num<1||num>3||!r)return INVALID;
    return QUERY(d,r,queries[num-1])?OK:DB_ERROR;
}
