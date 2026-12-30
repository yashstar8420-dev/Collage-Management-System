#include "internal.h"
Status ticket_overdue(Db *d,const char *cutoff,Rows *r){
 if(!valid_datetime(cutoff)||!r)return INVALID;
 return GET(d,r,"SELECT id,category,student_id,created_at,status FROM tickets WHERE status<>'resolved' AND created_at<? ORDER BY created_at,id",S(cutoff))?OK:DB_ERROR;
}
