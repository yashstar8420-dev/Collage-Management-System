#include "internal.h"
Status event_no_show(Db *d,int event){
 START(d);CHECK(d,HAS(d,"SELECT COUNT(*) FROM events WHERE id=?",I(event)),MISSING);
 WRITE(d,"UPDATE participants SET status='no_show' WHERE event_id=? AND status='confirmed'",I(event));END(d,OK);
}
