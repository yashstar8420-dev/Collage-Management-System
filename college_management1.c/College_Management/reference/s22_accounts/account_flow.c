#include "internal.h"
Status account_right(Db *d,int admin,const char *role,int mod,int read,int edit){
 if(!role||mod<1||mod>21||(read!=0&&read!=1)||(edit!=0&&edit!=1)||edit>read)return INVALID;
 if(!(SAME(role,"student")||SAME(role,"faculty")||SAME(role,"admin")))return INVALID;
 if(SAME(role,"admin")&&(!read||!edit))return CONFLICT;
 START(d);CHECK(d,HAS(d,"SELECT COUNT(*) FROM accounts WHERE id=? AND role='admin' AND status='active'",I(admin)),DENIED);
 CHECK(d,HAS(d,"SELECT COUNT(*) FROM campus_rights WHERE role=? AND module_no=?",S(role),I(mod)),MISSING);
 WRITE(d,"UPDATE campus_rights SET can_read=?,can_edit=? WHERE role=? AND module_no=?",I(read),I(edit),S(role),I(mod));
 if(!read){WRITE(d,"DELETE FROM campus_pins WHERE module_no=? AND account_id IN (SELECT id FROM accounts WHERE role=?)",I(mod),S(role));}END(d,OK);
}
