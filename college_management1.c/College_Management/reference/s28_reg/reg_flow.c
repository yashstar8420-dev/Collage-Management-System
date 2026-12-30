#include "internal.h"
Status reg_position(Db *d,int reg,int *position){
 if(!position)return INVALID;
 if(!HAS(d,"SELECT COUNT(*) FROM registrations WHERE id=?",I(reg)))return MISSING;
 *position=(int)VAL(d,"SELECT COUNT(*) FROM registrations r JOIN registrations b ON b.offering_id=r.offering_id AND b.seq_no<=r.seq_no WHERE r.id=? AND r.status='waiting' AND b.status='waiting'",I(reg));return d->failed?DB_ERROR:OK;
}
