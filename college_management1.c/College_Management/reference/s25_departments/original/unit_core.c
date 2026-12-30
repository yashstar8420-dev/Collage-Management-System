#include "unit.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>

static int nonempty(const char *s) { return s && s[0] && strspn(s, " \t\r\n") != strlen(s); }
static void log_change(sqlite3 *db, int id, const char *detail) {
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db,"INSERT INTO unit_changes(department_id,detail) VALUES(?,?)",-1,&st,NULL)==SQLITE_OK) {
        sqlite3_bind_int(st,1,id); sqlite3_bind_text(st,2,detail,-1,SQLITE_TRANSIENT);
        sqlite3_step(st);
    }
    sqlite3_finalize(st);
}
int unit_create(sqlite3 *db,const char *code,const char *name,const char *office,int *new_id) {
    if (!nonempty(code)||!nonempty(name)||!office) return UNIT_ERROR;
    sqlite3_stmt *st=NULL;
    const char *q="INSERT INTO departments(code,name,office) VALUES(?,?,?)";
    if(sqlite3_prepare_v2(db,q,-1,&st,NULL)!=SQLITE_OK) return UNIT_ERROR;
    sqlite3_bind_text(st,1,code,-1,SQLITE_TRANSIENT);
    sqlite3_bind_text(st,2,name,-1,SQLITE_TRANSIENT);
    sqlite3_bind_text(st,3,office,-1,SQLITE_TRANSIENT);
    int rc=sqlite3_step(st);
    if(rc==SQLITE_DONE) { if(new_id)*new_id=(int)sqlite3_last_insert_rowid(db); }
    sqlite3_finalize(st);
    if(rc!=SQLITE_DONE) { fprintf(stderr,"Cannot create department: %s\n",sqlite3_errmsg(db)); return sqlite3_extended_errcode(db)==SQLITE_CONSTRAINT_UNIQUE?UNIT_CONFLICT:UNIT_ERROR; }
    log_change(db, new_id ? *new_id : (int)sqlite3_last_insert_rowid(db), "Department created");
    return UNIT_OK;
}
int unit_appoint(sqlite3 *db,int dep,int faculty,const char *start,const char *end) {
    sqlite3_stmt *st=NULL;
    if(!unit_validate_date(start) || (end && end[0] && !unit_validate_date(end))) return UNIT_ERROR;
    if(sqlite3_prepare_v2(db,"SELECT 1 FROM departments WHERE id=? AND status='ACTIVE'",-1,&st,NULL)!=SQLITE_OK)return UNIT_ERROR;
    sqlite3_bind_int(st,1,dep); int ok=sqlite3_step(st)==SQLITE_ROW; sqlite3_finalize(st); if(!ok)return UNIT_NOT_FOUND;
    if(sqlite3_prepare_v2(db,"SELECT 1 FROM faculty WHERE id=? AND department_id=? AND status='ACTIVE'",-1,&st,NULL)!=SQLITE_OK)return UNIT_ERROR;
    sqlite3_bind_int(st,1,faculty); sqlite3_bind_int(st,2,dep); ok=sqlite3_step(st)==SQLITE_ROW; sqlite3_finalize(st);
    if(!ok)return UNIT_CONFLICT;
    unit_exec(db,"BEGIN IMMEDIATE;");
    if(sqlite3_prepare_v2(db,"UPDATE head_appointments SET end_date=date('now') WHERE department_id=? AND end_date IS NULL",-1,&st,NULL)!=SQLITE_OK){unit_exec(db,"ROLLBACK;");return UNIT_ERROR;}
    sqlite3_bind_int(st,1,dep); sqlite3_step(st); sqlite3_finalize(st);
    if(sqlite3_prepare_v2(db,"INSERT INTO head_appointments(department_id,faculty_id,start_date,end_date) VALUES(?,?,?,?)",-1,&st,NULL)!=SQLITE_OK){unit_exec(db,"ROLLBACK;");return UNIT_ERROR;}
    sqlite3_bind_int(st,1,dep);sqlite3_bind_int(st,2,faculty);sqlite3_bind_text(st,3,start,-1,SQLITE_TRANSIENT);
    if(end&&end[0])sqlite3_bind_text(st,4,end,-1,SQLITE_TRANSIENT);else sqlite3_bind_null(st,4);
    int rc=sqlite3_step(st);sqlite3_finalize(st);
    if(rc!=SQLITE_DONE){unit_exec(db,"ROLLBACK;");return UNIT_ERROR;}
    if(sqlite3_prepare_v2(db,"UPDATE departments SET head_id=?,updated_at=CURRENT_TIMESTAMP WHERE id=?",-1,&st,NULL)!=SQLITE_OK){unit_exec(db,"ROLLBACK;");return UNIT_ERROR;}
    sqlite3_bind_int(st,1,faculty);sqlite3_bind_int(st,2,dep);
    int update_rc = sqlite3_step(st); sqlite3_finalize(st);
    if (update_rc != SQLITE_DONE) { unit_exec(db,"ROLLBACK;"); return UNIT_ERROR; }
    log_change(db,dep,"Department head appointed");
    return unit_exec(db,"COMMIT;");
}
int unit_preview_close(sqlite3 *db,int dep) {
    const char *qs[]={
      "SELECT COUNT(*) FROM faculty WHERE department_id=? AND status='ACTIVE'",
      "SELECT COUNT(*) FROM students WHERE department_id=? AND status='ACTIVE'",
      "SELECT COUNT(*) FROM courses WHERE department_id=? AND status='ACTIVE'",
      "SELECT COUNT(*) FROM move_requests WHERE (source_id=? OR target_id=?) AND status='PENDING'"
    };
    const char *labels[]={"Active faculty","Active students","Active courses","Pending transfers"};
    for(int i=0;i<4;i++){sqlite3_stmt *s=NULL;sqlite3_prepare_v2(db,qs[i],-1,&s,NULL);sqlite3_bind_int(s,1,dep);if(i==3)sqlite3_bind_int(s,2,dep);
      int n=sqlite3_step(s)==SQLITE_ROW?sqlite3_column_int(s,0):0;printf("  %-20s %d\n",labels[i],n);sqlite3_finalize(s);}
    return UNIT_OK;
}
int unit_close(sqlite3 *db,int dep) {
    sqlite3_stmt *s=NULL;
    if(sqlite3_prepare_v2(db,"SELECT (SELECT COUNT(*) FROM faculty WHERE department_id=? AND status='ACTIVE')+(SELECT COUNT(*) FROM students WHERE department_id=? AND status='ACTIVE')+(SELECT COUNT(*) FROM courses WHERE department_id=? AND status='ACTIVE')+(SELECT COUNT(*) FROM move_requests WHERE (source_id=? OR target_id=?) AND status='PENDING')",-1,&s,NULL)!=SQLITE_OK)return UNIT_ERROR;
    for(int i=1;i<=5;i++)sqlite3_bind_int(s,i,dep);
    int n=sqlite3_step(s)==SQLITE_ROW?sqlite3_column_int(s,0):1;sqlite3_finalize(s);
    if(n>0){printf("Closure blocked: reassign/resolve all listed dependencies first.\n");unit_preview_close(db,dep);return UNIT_BLOCKED;}
    if(sqlite3_prepare_v2(db,"UPDATE departments SET status='ARCHIVED',head_id=NULL,updated_at=CURRENT_TIMESTAMP WHERE id=? AND status='ACTIVE'",-1,&s,NULL)!=SQLITE_OK)return UNIT_ERROR;
    sqlite3_bind_int(s,1,dep);int rc=sqlite3_step(s);int changed=sqlite3_changes(db);sqlite3_finalize(s);
    if (rc != SQLITE_DONE) return UNIT_ERROR;
    if (!changed) return UNIT_NOT_FOUND;
    log_change(db, dep, "Department archived");
    return UNIT_OK;
}
int unit_reopen(sqlite3 *db,int dep) {
    sqlite3_stmt *s=NULL;
    if(sqlite3_prepare_v2(db,"UPDATE departments SET status='ACTIVE',updated_at=CURRENT_TIMESTAMP WHERE id=? AND status='ARCHIVED'",-1,&s,NULL)!=SQLITE_OK)return UNIT_ERROR;
    sqlite3_bind_int(s,1,dep);int rc=sqlite3_step(s);int changed=sqlite3_changes(db);sqlite3_finalize(s);
    if (rc != SQLITE_DONE) return UNIT_ERROR;
    if (!changed) return UNIT_NOT_FOUND;
    log_change(db, dep, "Department reopened; original code retained");
    return UNIT_OK;
}
