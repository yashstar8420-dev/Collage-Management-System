#include "internal.h"
/* Three module-specific report queries; report number is 1 through 3. */
static const char *queries[3] = {"SELECT role,COUNT(*) AS users FROM accounts GROUP BY role","SELECT module_no,COUNT(*) AS denials FROM access_log WHERE outcome='DENIED' GROUP BY module_no","SELECT id,alias,role,status FROM accounts WHERE status<>'active'"};
Status account_report(Db *d,int num,Rows *r){
    if(num<1||num>3||!r)return INVALID;
    return QUERY(d,r,queries[num-1])?OK:DB_ERROR;
}
