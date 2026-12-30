#include "internal.h"
Status student_find(Db *d,const char *prefix,int year,Rows *r){
 if(!prefix||strlen(prefix)>120||!r||year<0)return INVALID;
 char p[124];snprintf(p,sizeof p,"%s%%",prefix);
 return GET(d,r,"SELECT id,roll_no,name,phone,email,department_id,entry_year,status FROM students WHERE (roll_no LIKE ? OR name LIKE ?) AND (?=0 OR entry_year=?) ORDER BY name,roll_no",S(p),S(p),I(year),I(year))?OK:DB_ERROR;
}
