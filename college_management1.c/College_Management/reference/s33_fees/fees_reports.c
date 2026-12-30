#include "internal.h"
/* Three module-specific report queries; report number is 1 through 3. */
static const char *queries[3] = {"SELECT DATE(at_time),SUM(amount) FROM fee_entries WHERE kind='payment' GROUP BY DATE(at_time)","SELECT o.term,SUM(a.amount-COALESCE((SELECT SUM(f.amount) FROM fee_entries f WHERE f.assessment_id=a.id),0)) FROM assessments a JOIN registrations r ON r.id=a.registration_id JOIN offerings o ON o.id=r.offering_id GROUP BY o.term","SELECT a.id,SUM(f.amount) FROM assessments a JOIN fee_entries f ON f.assessment_id=a.id WHERE f.kind='credit' OR (f.kind='reversal' AND EXISTS(SELECT 1 FROM fee_entries x WHERE x.id=f.reversed_id AND x.kind='credit')) GROUP BY a.id"};
Status fees_report(Db *d,int num,Rows *r){
    if(num<1||num>3||!r)return INVALID;
    return QUERY(d,r,queries[num-1])?OK:DB_ERROR;
}
