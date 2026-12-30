#include "internal.h"
/* Three module-specific report queries; report number is 1 through 3. */
static const char *queries[3] = {"SELECT s.id,s.budget-s.amount*(SELECT COUNT(*) FROM awards a WHERE a.scheme_id=s.id AND a.status IN ('approved','credited')) FROM schemes s","SELECT scheme_id,student_id,applied_at FROM awards WHERE status='waiting' ORDER BY applied_at,id","SELECT id,student_id,scheme_id FROM awards WHERE status='approved'"};
Status award_report(Db *d,int num,Rows *r){
    if(num<1||num>3||!r)return INVALID;
    return QUERY(d,r,queries[num-1])?OK:DB_ERROR;
}
