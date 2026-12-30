#include "internal.h"
Money fees_balance(Db *d,int id){
 return VAL(d,"SELECT a.amount-COALESCE((SELECT SUM(f.amount) FROM fee_entries f WHERE f.assessment_id=a.id),0) FROM assessments a WHERE a.id=?",I(id));
}
Status fees_assess(Db *d,int reg,int *out){
 if(!out)return INVALID;
 START(d);*out=(int)VAL(d,"SELECT id FROM assessments WHERE registration_id=?",I(reg));if(*out)END(d,OK);
 CHECK(d,HAS(d,"SELECT COUNT(*) FROM registrations WHERE id=? AND status='confirmed'",I(reg)),CONFLICT);
 WRITE(d,"INSERT INTO assessments(registration_id,amount) SELECT id,agreed_fee FROM registrations WHERE id=?",I(reg));*out=id_last(d);END(d,OK);
}
Status fees_split(Db *d,int id,const char **dates,const Money *amounts,size_t n){
 if(!dates||!amounts||n<1||n>100)return INVALID;
 Money sum=0;for(size_t i=0;i<n;i++){if(!valid_date(dates[i])||amounts[i]<=0||!CASH(amounts[i]))return INVALID;sum+=amounts[i];for(size_t j=0;j<i;j++)if(SAME(dates[i],dates[j]))return INVALID;}
 START(d);CHECK(d,HAS(d,"SELECT COUNT(*) FROM assessments WHERE id=?",I(id)),MISSING);
 CHECK(d,sum==VAL(d,"SELECT amount FROM assessments WHERE id=?",I(id)),INVALID);
 WRITE(d,"DELETE FROM instalments WHERE assessment_id=?",I(id));
 for(size_t i=0;i<n;i++){WRITE(d,"INSERT INTO instalments(assessment_id,due_on,amount) VALUES(?,?,?)",I(id),S(dates[i]),I(amounts[i]));}
 END(d,OK);
}
Status fees_post_locked(Db *d,int id,const char *ref,const char *kind,Money amount){
 if(!valid_text(ref,64)||!kind||!(SAME(kind,"credit")||SAME(kind,"payment"))||!CASH(amount)||amount<=0)return INVALID;
 if(!HAS(d,"SELECT COUNT(*) FROM assessments WHERE id=?",I(id)))return MISSING;
 if(HAS(d,"SELECT COUNT(*) FROM fee_entries WHERE ref=?",S(ref)))
  return HAS(d,"SELECT COUNT(*) FROM fee_entries WHERE ref=? AND assessment_id=? AND kind=? AND amount=?",S(ref),I(id),S(kind),I(amount))?OK:CONFLICT;
 if(amount>fees_balance(d,id))return CONFLICT;
 return RUN(d,"INSERT INTO fee_entries(assessment_id,ref,kind,amount) VALUES(?,?,?,?)",I(id),S(ref),S(kind),I(amount))?OK:DB_ERROR;
}
Status fees_post(Db *d,int id,const char *ref,const char *kind,Money amount){START(d);Status s=fees_post_locked(d,id,ref,kind,amount);END(d,s);}
Status fees_reverse_locked(Db *d,const char *ref,const char *rev,const char *reason){
 if(!valid_text(ref,64)||!valid_text(rev,64)||!valid_text(reason,255))return INVALID;
 int original=(int)VAL(d,"SELECT id FROM fee_entries WHERE ref=? AND kind IN ('payment','credit')",S(ref));if(!original)return MISSING;
 if(HAS(d,"SELECT COUNT(*) FROM fee_entries WHERE reversed_id=?",I(original)))
  return HAS(d,"SELECT COUNT(*) FROM fee_entries WHERE reversed_id=? AND ref=?",I(original),S(rev))?OK:CONFLICT;
 return RUN(d,"INSERT INTO fee_entries(assessment_id,ref,kind,amount,reversed_id,note) SELECT assessment_id,?,'reversal',-amount,id,? FROM fee_entries WHERE id=?",S(rev),S(reason),I(original))?OK:DB_ERROR;
}
Status fees_reverse(Db *d,const char *ref,const char *rev,const char *reason){START(d);Status s=fees_reverse_locked(d,ref,rev,reason);END(d,s);}
