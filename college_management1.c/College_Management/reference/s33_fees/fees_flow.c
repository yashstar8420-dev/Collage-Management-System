#include "internal.h"
Status fees_reconcile(Db *d,int id,const char *as_of,Money *assessed,Money *paid,Money *credit,Money *overdue,Money *balance){
 if(!valid_date(as_of)||!assessed||!paid||!credit||!overdue||!balance)return INVALID;
 Rows r={0};GET(d,&r,"SELECT amount FROM assessments WHERE id=?",I(id));if(!r.rows){rows_free(&r);return MISSING;}*assessed=cell(&r,0,0);rows_free(&r);
 *paid=VAL(d,"SELECT COALESCE(SUM(f.amount),0) FROM fee_entries f WHERE f.assessment_id=? AND DATE(f.at_time)<=? AND (f.kind='payment' OR (f.kind='reversal' AND EXISTS(SELECT 1 FROM fee_entries x WHERE x.id=f.reversed_id AND x.kind='payment')))",I(id),S(as_of));
 *credit=VAL(d,"SELECT COALESCE(SUM(f.amount),0) FROM fee_entries f WHERE f.assessment_id=? AND DATE(f.at_time)<=? AND (f.kind='credit' OR (f.kind='reversal' AND EXISTS(SELECT 1 FROM fee_entries x WHERE x.id=f.reversed_id AND x.kind='credit')))",I(id),S(as_of));
 Money due=VAL(d,"SELECT COALESCE(SUM(amount),0) FROM instalments WHERE assessment_id=? AND due_on<?",I(id),S(as_of));
 *balance=*assessed-*paid-*credit;*overdue=due-*paid-*credit;if(*overdue<0)*overdue=0;return d->failed?DB_ERROR:OK;
}
