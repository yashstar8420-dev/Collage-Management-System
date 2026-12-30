#include "internal.h"
/* Three module-specific report queries; report number is 1 through 3. */
static const char *queries[3] = {"SELECT module_no,COUNT(*) AS launches FROM screen_log GROUP BY module_no","SELECT module_no,COUNT(*) AS failures FROM screen_log WHERE outcome<>'OK' GROUP BY module_no","SELECT role,COUNT(*) AS configured_modules FROM campus_rights GROUP BY role"};
Status campus_report(Db *d,int num,Rows *r){
    if(num<1||num>3||!r)return INVALID;
    return QUERY(d,r,queries[num-1])?OK:DB_ERROR;
}
