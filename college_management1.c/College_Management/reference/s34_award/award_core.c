#include "internal.h"
Status award_scheme(Db *d,const char *term,int min,Money amount,Money budget){
 if(!TERM(term)||!PCT(min)||!CASH(amount)||!CASH(budget)||amount<=0)return INVALID;
 START(d);WRITE(d,"INSERT INTO schemes(term,min_pct,amount,budget) VALUES(?,?,?,?)",S(term),I(min),I(amount),I(budget));END(d,OK);
}
Status award_apply(Db *d,int scheme,int stu){
 START(d);CHECK(d,active_student(d,stu)&&HAS(d,"SELECT COUNT(*) FROM schemes WHERE id=?",I(scheme)),MISSING);
 CHECK(d,!HAS(d,"SELECT COUNT(*) FROM awards WHERE scheme_id=? AND student_id=?",I(scheme),I(stu)),CONFLICT);
 WRITE(d,"INSERT INTO awards(scheme_id,student_id) VALUES(?,?)",I(scheme),I(stu));END(d,OK);
}
Status award_allocate(Db *d,int scheme){
 START(d);Rows r={0};GET(d,&r,"SELECT amount,budget,term,min_pct FROM schemes WHERE id=?",I(scheme));
 Money amount=cell(&r,0,0),budget=cell(&r,0,1);char term[32];snprintf(term,sizeof term,"%s",str(&r,0,2));int min=(int)cell(&r,0,3);rows_free(&r);CHECK(d,amount,MISSING);
 budget-=amount*VAL(d,"SELECT COUNT(*) FROM awards WHERE scheme_id=? AND status IN ('approved','credited')",I(scheme));
 GET(d,&r,"SELECT a.id FROM awards a JOIN results r ON r.student_id=a.student_id JOIN students s ON s.id=a.student_id WHERE a.scheme_id=? AND a.status IN ('pending','waiting') AND r.term=? AND r.status='published' AND s.status='active' AND 100*r.earned>=?*r.possible ORDER BY 1.0*r.earned/r.possible DESC,a.applied_at,a.id",I(scheme),S(term),I(min));
 Status state=OK;for(size_t i=0;i<r.rows;i++){
  int full=budget<amount;if(!RUN(d,"UPDATE awards SET status=? WHERE id=?",S(full?"waiting":"approved"),I(cell(&r,i,0)))){state=DB_ERROR;break;}if(!full)budget-=amount;
 }rows_free(&r);END(d,state);
}
Status award_credit(Db *d,int award,int assessment){
 START(d);Money amount=VAL(d,"SELECT s.amount FROM awards a JOIN schemes s ON s.id=a.scheme_id JOIN assessments f ON f.id=? JOIN registrations r ON r.id=f.registration_id JOIN offerings o ON o.id=r.offering_id WHERE a.id=? AND a.status IN ('approved','credited') AND r.student_id=a.student_id AND o.term=s.term",I(assessment),I(award));CHECK(d,amount,CONFLICT);
 char ref[64];snprintf(ref,sizeof ref,"AWARD-%d",award);
 Status s=fees_post_locked(d,assessment,ref,"credit",amount);CHECK(d,s==OK,s);
 WRITE(d,"UPDATE awards SET status='credited',credit_ref=? WHERE id=?",S(ref),I(award));END(d,OK);
}
Status award_revoke(Db *d,int award){
 START(d);Rows r={0};GET(d,&r,"SELECT status,credit_ref FROM awards WHERE id=?",I(award));char ref[64],state[20];snprintf(ref,sizeof ref,"%s",str(&r,0,1));snprintf(state,sizeof state,"%s",str(&r,0,0));rows_free(&r);
 CHECK(d,SAME(state,"credited")||SAME(state,"approved"),CONFLICT);
 if(SAME(state,"credited")){char reverse[64];snprintf(reverse,sizeof reverse,"AWARD-REV-%d",award);Status s=fees_reverse_locked(d,ref,reverse,"scholarship withdrawn");CHECK(d,s==OK,s);}
 WRITE(d,"UPDATE awards SET status='revoked' WHERE id=?",I(award));END(d,OK);
}
