#include "internal.h"
/* Three module-specific report queries; report number is 1 through 3. */
static const char *queries[3] = {"SELECT department_id,entry_year,COUNT(*) AS cohort FROM students GROUP BY department_id,entry_year","SELECT id,roll_no,name FROM students WHERE status='paused'","SELECT id,roll_no,name FROM students WHERE phone='' OR email=''"};
Status student_report(Db *d,int num,Rows *r){
    if(num<1||num>3||!r)return INVALID;
    return QUERY(d,r,queries[num-1])?OK:DB_ERROR;
}
