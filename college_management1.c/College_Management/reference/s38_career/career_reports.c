#include "internal.h"
/* Three module-specific report queries; report number is 1 through 3. */
static const char *queries[3] = {"SELECT drive_id,COUNT(*) FROM applications_jobs GROUP BY drive_id","SELECT a.drive_id,COUNT(*) FROM career_offers f JOIN applications_jobs a ON a.id=f.application_id WHERE f.status='accepted' GROUP BY a.drive_id","SELECT COUNT(DISTINCT student_id) FROM applications_jobs WHERE status='selected'"};
Status career_report(Db *d,int num,Rows *r){
    if(num<1||num>3||!r)return INVALID;
    return QUERY(d,r,queries[num-1])?OK:DB_ERROR;
}
