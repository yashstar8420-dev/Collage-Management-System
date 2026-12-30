#include "internal.h"
typedef struct {int student,earned,possible,rank;} Ranking;
Status result_band(Db *d,const char *term,int min,const char *label){
 if(!TERM(term)||!PCT(min)||!valid_text(label,16))return INVALID;
 START(d);CHECK(d,!HAS(d,"SELECT COUNT(*) FROM grade_bands WHERE term=? AND min_pct=?",S(term),I(min)),CONFLICT);
 WRITE(d,"INSERT INTO grade_bands(term,min_pct,label) VALUES(?,?,?)",S(term),I(min),S(label));END(d,OK);
}
Status result_publish(Db *d,const char *term){
 if(!TERM(term))return INVALID;
 START(d);CHECK(d,HAS(d,"SELECT COUNT(*) FROM grade_bands WHERE term=? AND min_pct=0",S(term)),INVALID);
 Rows r={0};
 GET(d,&r,"SELECT c.student_id,COALESCE(SUM(s.marks),0),COALESCE(SUM(e.max_marks),0),SUM(CASE WHEN s.state='verified' THEN 0 ELSE 1 END) FROM candidates c JOIN exams e ON e.id=c.exam_id JOIN offerings o ON o.id=e.offering_id LEFT JOIN scores s ON s.candidate_id=c.id WHERE o.term=? AND e.status='published' GROUP BY c.student_id ORDER BY c.student_id",S(term));
 Ranking *a=calloc(r.rows?r.rows:1,sizeof *a);if(!a){rows_free(&r);END(d,DB_ERROR);}
 size_t n=0;
 for(size_t i=0;i<r.rows;i++)if(!cell(&r,i,3)&&cell(&r,i,2)>0)a[n++]=(Ranking){(int)cell(&r,i,0),(int)cell(&r,i,1),(int)cell(&r,i,2),0};
 rows_free(&r);
 /* Compare exact ratios, not display-rounded percentages. Competition ranks. */
 for(size_t i=0;i<n;i++)for(size_t j=1;j<n-i;j++)
  if((long long)a[j-1].earned*a[j].possible<(long long)a[j].earned*a[j-1].possible){Ranking tmp=a[j-1];a[j-1]=a[j];a[j]=tmp;}
 Status status=OK;
 if(!RUN(d,"UPDATE results SET status='superseded' WHERE term=? AND status IN ('published','stale')",S(term)))status=DB_ERROR;
 for(size_t i=0;i<n&&status==OK;i++){
  a[i].rank=(i&&(long long)a[i-1].earned*a[i].possible==(long long)a[i].earned*a[i-1].possible)?a[i-1].rank:(int)i+1;
  Rows b={0};GET(d,&b,"SELECT label FROM grade_bands WHERE term=? AND min_pct*?<=? ORDER BY min_pct DESC LIMIT 1",S(term),I(a[i].possible),I(100LL*a[i].earned));
  int version=(int)VAL(d,"SELECT COALESCE(MAX(version_no),0)+1 FROM results WHERE student_id=? AND term=?",I(a[i].student),S(term));
  if(!b.rows||!RUN(d,"INSERT INTO results(student_id,term,earned,possible,grade,rank_no,version_no,status) VALUES(?,?,?,?,?,?,?,'published')",I(a[i].student),S(term),I(a[i].earned),I(a[i].possible),S(str(&b,0,0)),I(a[i].rank),I(version)))status=DB_ERROR;
  rows_free(&b);
 }
 free(a);END(d,status);
}
