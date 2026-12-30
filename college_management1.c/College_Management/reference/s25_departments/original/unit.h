#ifndef UNIT_H
#define UNIT_H
#include <sqlite3.h>
#include <stddef.h>

#define UNIT_OK 0
#define UNIT_ERROR 1
#define UNIT_NOT_FOUND 2
#define UNIT_CONFLICT 3
#define UNIT_BLOCKED 4

typedef struct {
    int id;
    char code[32];
    char name[120];
    char office[120];
    int head_id;
    char status[20];
} Department;

typedef struct {
    int id;
    int course_id;
    int target_id;
    char status[20];
} MoveRequest;

int unit_db_open(sqlite3 **db, const char *path);
int unit_db_init(sqlite3 *db);
void unit_db_close(sqlite3 *db);
int unit_create(sqlite3 *db, const char *code, const char *name, const char *office, int *new_id);
int unit_appoint(sqlite3 *db, int department_id, int faculty_id, const char *start_date, const char *end_date);
int unit_close(sqlite3 *db, int department_id);
int unit_reopen(sqlite3 *db, int department_id);
int unit_request_transfer(sqlite3 *db, int course_id, int target_department_id, int *request_id);
int unit_decide_transfer(sqlite3 *db, int request_id, int approve);
int unit_show(sqlite3 *db, int department_id);
int unit_list(sqlite3 *db);
int unit_report_faculty(sqlite3 *db);
int unit_report_courses(sqlite3 *db);
int unit_report_transfers(sqlite3 *db);
int unit_preview_close(sqlite3 *db, int department_id);
int unit_seed_demo(sqlite3 *db);
int unit_run_tests(sqlite3 *db);
int unit_exec(sqlite3 *db, const char *sql);
int unit_validate_date(const char *date);
int unit_form_create_department(sqlite3 *db);
#endif
