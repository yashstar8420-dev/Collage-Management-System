#include "unit.h"
#include <stdio.h>
#include <string.h>
#define CHECK(name,expr) do{int ok=(expr);printf("[%s] %s\n",ok?"PASS":"FAIL",name);if(!ok)fail++;total++;}while(0)
static int scalar(sqlite3*db,const char*q){sqlite3_stmt*s=NULL;int n=-1;if(sqlite3_prepare_v2(db,q,-1,&s,NULL)==SQLITE_OK&&sqlite3_step(s)==SQLITE_ROW)n=sqlite3_column_int(s,0);sqlite3_finalize(s);return n;}
int unit_run_tests(sqlite3 *db){
 int total=0,fail=0,id=0,rid=0;
 unit_exec(db,"DELETE FROM course_ownership_history;DELETE FROM move_requests;DELETE FROM unit_changes;DELETE FROM head_appointments;DELETE FROM courses;DELETE FROM students;DELETE FROM faculty;DELETE FROM departments;DELETE FROM sqlite_sequence;");
 CHECK("T01 schema tables",scalar(db,"SELECT COUNT(*) FROM sqlite_master WHERE type='table' AND name IN('departments','faculty','students','courses','move_requests','unit_changes')")==6);
 CHECK("T02 create department",unit_create(db,"TST","Test Unit","Room 1",&id)==UNIT_OK);
 CHECK("T03 unique department code",unit_create(db,"tst","Duplicate","Room 2",NULL)==UNIT_CONFLICT);
 CHECK("T04 nonempty name validation",unit_create(db,"BAD"," ","Room",NULL)==UNIT_ERROR);
 CHECK("T05 create second department",unit_create(db,"DST","Destination","Room 2",&rid)==UNIT_OK);
 CHECK("T06 active faculty insert",unit_exec(db,"INSERT INTO faculty(name,department_id) VALUES('Faculty A',1)")==UNIT_OK);
 CHECK("T07 appoint local active head",unit_appoint(db,id,1,"2026-01-01",NULL)==UNIT_OK);
 CHECK("T08 head saved",scalar(db,"SELECT head_id FROM departments WHERE id=1")==1);
 CHECK("T09 appointment history",scalar(db,"SELECT COUNT(*) FROM head_appointments WHERE department_id=1")==1);
 CHECK("T10 reject other department head",unit_exec(db,"INSERT INTO faculty(name,department_id) VALUES('Faculty B',2)")==UNIT_OK && unit_appoint(db,id,2,"2026-01-02",NULL)==UNIT_CONFLICT);
 CHECK("T11 create course",unit_exec(db,"INSERT INTO courses(code,title,department_id,term) VALUES('T101','Test Course',1,'2026-FALL')")==UNIT_OK);
 CHECK("T12 create student",unit_exec(db,"INSERT INTO students(name,department_id,term) VALUES('Learner',1,'2026-FALL')")==UNIT_OK);
 CHECK("T13 request transfer",unit_request_transfer(db,1,2,&rid)==UNIT_OK);
 CHECK("T14 pending queue retained",scalar(db,"SELECT COUNT(*) FROM move_requests WHERE status='PENDING'")==1);
 CHECK("T15 approve transfer",unit_decide_transfer(db,rid,1)==UNIT_OK);
 CHECK("T16 course ownership changed",scalar(db,"SELECT department_id FROM courses WHERE id=1")==2);
 CHECK("T17 ownership history retained",scalar(db,"SELECT COUNT(*) FROM course_ownership_history WHERE course_id=1")==1);
 CHECK("T18 transfer approved state",scalar(db,"SELECT COUNT(*) FROM move_requests WHERE id=1 AND status='APPROVED'")==1);
 CHECK("T19 close blocked by active dependencies",unit_close(db,1)==UNIT_BLOCKED);
 CHECK("T20 pending report query works",unit_report_transfers(db)==UNIT_OK);
 CHECK("T21 faculty report query works",unit_report_faculty(db)==UNIT_OK);
 CHECK("T22 course report query works",unit_report_courses(db)==UNIT_OK);
 CHECK("T23 close after dependencies cleared",unit_exec(db,"UPDATE students SET status='INACTIVE' WHERE department_id=1;UPDATE faculty SET status='INACTIVE' WHERE department_id=1")==UNIT_OK && unit_close(db,1)==UNIT_OK);
 CHECK("T24 reopen archived department",unit_reopen(db,1)==UNIT_OK);
 CHECK("T25 reopen retains original code",scalar(db,"SELECT COUNT(*) FROM departments WHERE id=1 AND code='TST' AND status='ACTIVE'")==1);
 printf("\n%d/%d tests passed; %d failed.\n",total-fail,total,fail);
 return fail?UNIT_ERROR:UNIT_OK;
}
