#include "internal.h"
/* Three module-specific report queries; report number is 1 through 3. */
static const char *queries[3] = {"SELECT intake,status,COUNT(*) FROM applications GROUP BY intake,status","SELECT id,ref,name FROM applications WHERE docs_ok=0","SELECT intake,COUNT(*) AS converted FROM applications WHERE status='converted' GROUP BY intake"};
Status admit_report(Db *d,int num,Rows *r){
    if(num<1||num>3||!r)return INVALID;
    return QUERY(d,r,queries[num-1])?OK:DB_ERROR;
}
