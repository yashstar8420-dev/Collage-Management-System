#include "internal.h"
/* Three module-specific report queries; report number is 1 through 3. */
static const char *queries[3] = {"SELECT b.id,b.title,COUNT(l.id) FROM books b LEFT JOIN copies c ON c.book_id=b.id LEFT JOIN loans l ON l.copy_id=c.id GROUP BY b.id,b.title ORDER BY COUNT(l.id) DESC","SELECT id,student_id,due_on FROM loans WHERE returned_on IS NULL AND due_on<CURRENT_DATE ORDER BY due_on","SELECT student_id,SUM(fine) FROM loans GROUP BY student_id HAVING SUM(fine)>0"};
Status library_report(Db *d,int num,Rows *r){
    if(num<1||num>3||!r)return INVALID;
    return QUERY(d,r,queries[num-1])?OK:DB_ERROR;
}
