#include "internal.h"
Status course_search(Db *d,const char *title,Money min,Money max,int open_only,Rows *r){
 if(!title||strlen(title)>120||!CASH(min)||!CASH(max)||min>max||!r)return INVALID;
 char p[124];snprintf(p,sizeof p,"%%%s%%",title);
 return GET(d,r,"SELECT o.id,c.title,o.term,o.fee,o.capacity-(SELECT COUNT(*) FROM registrations g WHERE g.offering_id=o.id AND g.status='confirmed') AS vacancy FROM offerings o JOIN courses c ON c.id=o.course_id WHERE c.title LIKE ? AND o.fee BETWEEN ? AND ? AND (?=0 OR (o.status='active' AND o.capacity>(SELECT COUNT(*) FROM registrations g WHERE g.offering_id=o.id AND g.status='confirmed'))) ORDER BY vacancy DESC,o.fee,o.id",S(p),I(min),I(max),I(open_only))?OK:DB_ERROR;
}
