#include "unit.h"
#include <stdio.h>
int unit_request_transfer(sqlite3 *db,int course,int target,int *rid) {
 sqlite3_stmt *s=NULL;
 if(sqlite3_prepare_v2(db,"SELECT c.department_id FROM courses c JOIN departments d ON d.id=c.department_id WHERE c.id=? AND c.status='ACTIVE' AND d.status='ACTIVE'",-1,&s,NULL)!=SQLITE_OK)return UNIT_ERROR;
 sqlite3_bind_int(s,1,course);if(sqlite3_step(s)!=SQLITE_ROW){sqlite3_finalize(s);return UNIT_NOT_FOUND;}
 int source=sqlite3_column_int(s,0);sqlite3_finalize(s);if(source==target)return UNIT_CONFLICT;
 if(sqlite3_prepare_v2(db,"SELECT 1 FROM departments WHERE id=? AND status='ACTIVE'",-1,&s,NULL)!=SQLITE_OK)return UNIT_ERROR;
 sqlite3_bind_int(s,1,target);int ok=sqlite3_step(s)==SQLITE_ROW;sqlite3_finalize(s);if(!ok)return UNIT_NOT_FOUND;
 if(sqlite3_prepare_v2(db,"INSERT INTO move_requests(course_id,source_id,target_id) VALUES(?,?,?)",-1,&s,NULL)!=SQLITE_OK)return UNIT_ERROR;
 sqlite3_bind_int(s,1,course);sqlite3_bind_int(s,2,source);sqlite3_bind_int(s,3,target);int rc=sqlite3_step(s);sqlite3_finalize(s);
 if (rc != SQLITE_DONE) return UNIT_ERROR;
 if (rid) *rid = (int)sqlite3_last_insert_rowid(db);
 return UNIT_OK;
}
int unit_decide_transfer(sqlite3 *db,int rid,int approve) {
 sqlite3_stmt *s=NULL;int course,source,target;
 if(sqlite3_prepare_v2(db,"SELECT course_id,source_id,target_id FROM move_requests WHERE id=? AND status='PENDING'",-1,&s,NULL)!=SQLITE_OK)return UNIT_ERROR;
 sqlite3_bind_int(s,1,rid);if(sqlite3_step(s)!=SQLITE_ROW){sqlite3_finalize(s);return UNIT_NOT_FOUND;}
 course=sqlite3_column_int(s,0);source=sqlite3_column_int(s,1);target=sqlite3_column_int(s,2);sqlite3_finalize(s);
 if(approve){unit_exec(db,"BEGIN IMMEDIATE;");
  if(sqlite3_prepare_v2(db,"UPDATE courses SET department_id=? WHERE id=? AND department_id=?",-1,&s,NULL)!=SQLITE_OK){unit_exec(db,"ROLLBACK;");return UNIT_ERROR;}
  sqlite3_bind_int(s,1,target);sqlite3_bind_int(s,2,course);sqlite3_bind_int(s,3,source);int rc=sqlite3_step(s);int changed=sqlite3_changes(db);sqlite3_finalize(s);
  if(rc!=SQLITE_DONE||!changed){unit_exec(db,"ROLLBACK;");return UNIT_CONFLICT;}
  if(sqlite3_prepare_v2(db,"INSERT INTO course_ownership_history(course_id,from_department_id,to_department_id) VALUES(?,?,?)",-1,&s,NULL)!=SQLITE_OK){unit_exec(db,"ROLLBACK;");return UNIT_ERROR;}
  sqlite3_bind_int(s,1,course);sqlite3_bind_int(s,2,source);sqlite3_bind_int(s,3,target);
  int history_rc=sqlite3_step(s); sqlite3_finalize(s);
  if(history_rc!=SQLITE_DONE){unit_exec(db,"ROLLBACK;");return UNIT_ERROR;}
 }
 const char *q=approve?"UPDATE move_requests SET status='APPROVED',decided_at=CURRENT_TIMESTAMP WHERE id=?":"UPDATE move_requests SET status='REJECTED',decided_at=CURRENT_TIMESTAMP WHERE id=?";
 if(sqlite3_prepare_v2(db,q,-1,&s,NULL)!=SQLITE_OK){if(approve)unit_exec(db,"ROLLBACK;");return UNIT_ERROR;}
 sqlite3_bind_int(s,1,rid);int rc=sqlite3_step(s);sqlite3_finalize(s);
 if(rc!=SQLITE_DONE){if(approve)unit_exec(db,"ROLLBACK;");return UNIT_ERROR;}
 return approve?unit_exec(db,"COMMIT;"):UNIT_OK;
}
