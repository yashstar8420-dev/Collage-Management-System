#include "internal.h"
Status marks_enter(Db *d,int candidate,int mark,int absent){
 if(mark<0||!(absent==0||absent==1))return INVALID;
 START(d);int max=(int)VAL(d,"SELECT e.max_marks FROM candidates c JOIN exams e ON e.id=c.exam_id WHERE c.id=? AND c.status='seated' AND e.status='published'",I(candidate));
 CHECK(d,max,MISSING);CHECK(d,absent||mark<=max,INVALID);
 CHECK(d,!HAS(d,"SELECT COUNT(*) FROM scores WHERE candidate_id=?",I(candidate)),CONFLICT);
 WRITE(d,"INSERT INTO scores(candidate_id,marks,state) VALUES(?,?,?)",I(candidate),absent?N:I(mark),S(absent?"absent":"entered"));END(d,OK);
}
Status marks_finalize(Db *d,int exam){
 START(d);CHECK(d,HAS(d,"SELECT COUNT(*) FROM exams WHERE id=? AND status='published'",I(exam)),MISSING);
 CHECK(d,!HAS(d,"SELECT COUNT(*) FROM candidates c LEFT JOIN scores s ON s.candidate_id=c.id WHERE c.exam_id=? AND c.status='seated' AND s.id IS NULL",I(exam)),CONFLICT);
 WRITE(d,"UPDATE scores SET state='verified' WHERE state='entered' AND candidate_id IN (SELECT id FROM candidates WHERE exam_id=?)",I(exam));END(d,OK);
}
Status marks_correct(Db *d,int score,int mark,const char *reason){
 if(mark<0||!valid_text(reason,255))return INVALID;
 START(d);int max=(int)VAL(d,"SELECT e.max_marks FROM scores s JOIN candidates c ON c.id=s.candidate_id JOIN exams e ON e.id=c.exam_id WHERE s.id=? AND s.state='verified'",I(score));
 CHECK(d,max,MISSING);CHECK(d,mark<=max,INVALID);
 WRITE(d,"INSERT INTO score_edits(score_id,prior_mark,next_mark,reason,status) SELECT id,marks,?,?,'approved' FROM scores WHERE id=?",I(mark),S(reason),I(score));
 WRITE(d,"UPDATE scores SET marks=?,version_no=version_no+1 WHERE id=?",I(mark),I(score));
 WRITE(d,"UPDATE results SET status='stale' WHERE status='published' AND student_id IN (SELECT c.student_id FROM candidates c JOIN scores s ON s.candidate_id=c.id WHERE s.id=?) AND term IN (SELECT o.term FROM offerings o JOIN exams e ON e.offering_id=o.id JOIN candidates c ON c.exam_id=e.id JOIN scores s ON s.candidate_id=c.id WHERE s.id=?)",I(score),I(score));END(d,OK);
}
