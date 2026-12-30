#include "unit.h"
#include <stdio.h>
#include <stdlib.h>

int unit_db_open(sqlite3 **db, const char *path) {
    if (sqlite3_open(path, db) != SQLITE_OK) {
        fprintf(stderr, "Database open error: %s\n", sqlite3_errmsg(*db));
        return UNIT_ERROR;
    }
    sqlite3_busy_timeout(*db, 5000);
    sqlite3_exec(*db, "PRAGMA foreign_keys=ON;", NULL, NULL, NULL);
    return UNIT_OK;
}
void unit_db_close(sqlite3 *db) { if (db) sqlite3_close(db); }

int unit_exec(sqlite3 *db, const char *sql) {
    char *err = NULL;
    int rc = sqlite3_exec(db, sql, NULL, NULL, &err);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQL error: %s\n", err ? err : sqlite3_errmsg(db));
        sqlite3_free(err);
        return UNIT_ERROR;
    }
    return UNIT_OK;
}

int unit_db_init(sqlite3 *db) {
    const char *schema =
    "PRAGMA foreign_keys=ON;"
    "CREATE TABLE IF NOT EXISTS departments("
    " id INTEGER PRIMARY KEY AUTOINCREMENT,"
    " code TEXT NOT NULL COLLATE NOCASE UNIQUE,"
    " name TEXT NOT NULL,"
    " office TEXT NOT NULL DEFAULT '',"
    " head_id INTEGER NULL,"
    " status TEXT NOT NULL DEFAULT 'ACTIVE' CHECK(status IN('ACTIVE','ARCHIVED')),"
    " created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,"
    " updated_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,"
    " FOREIGN KEY(head_id) REFERENCES faculty(id));"
    "CREATE TABLE IF NOT EXISTS faculty("
    " id INTEGER PRIMARY KEY AUTOINCREMENT, name TEXT NOT NULL,"
    " department_id INTEGER NOT NULL, status TEXT NOT NULL DEFAULT 'ACTIVE'"
    " CHECK(status IN('ACTIVE','INACTIVE')),"
    " FOREIGN KEY(department_id) REFERENCES departments(id));"
    "CREATE TABLE IF NOT EXISTS students("
    " id INTEGER PRIMARY KEY AUTOINCREMENT, name TEXT NOT NULL,"
    " department_id INTEGER NOT NULL, term TEXT NOT NULL DEFAULT '',"
    " status TEXT NOT NULL DEFAULT 'ACTIVE' CHECK(status IN('ACTIVE','INACTIVE')),"
    " FOREIGN KEY(department_id) REFERENCES departments(id));"
    "CREATE TABLE IF NOT EXISTS courses("
    " id INTEGER PRIMARY KEY AUTOINCREMENT, code TEXT NOT NULL UNIQUE,"
    " title TEXT NOT NULL, department_id INTEGER NOT NULL,"
    " term TEXT NOT NULL DEFAULT '', status TEXT NOT NULL DEFAULT 'ACTIVE'"
    " CHECK(status IN('ACTIVE','INACTIVE')),"
    " FOREIGN KEY(department_id) REFERENCES departments(id));"
    "CREATE TABLE IF NOT EXISTS head_appointments("
    " id INTEGER PRIMARY KEY AUTOINCREMENT, department_id INTEGER NOT NULL,"
    " faculty_id INTEGER NOT NULL, start_date TEXT NOT NULL, end_date TEXT,"
    " FOREIGN KEY(department_id) REFERENCES departments(id),"
    " FOREIGN KEY(faculty_id) REFERENCES faculty(id));"
    "CREATE TABLE IF NOT EXISTS move_requests("
    " id INTEGER PRIMARY KEY AUTOINCREMENT, course_id INTEGER NOT NULL,"
    " source_id INTEGER NOT NULL, target_id INTEGER NOT NULL,"
    " status TEXT NOT NULL DEFAULT 'PENDING' CHECK(status IN('PENDING','APPROVED','REJECTED')),"
    " requested_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP, decided_at TEXT,"
    " FOREIGN KEY(course_id) REFERENCES courses(id),"
    " FOREIGN KEY(source_id) REFERENCES departments(id),"
    " FOREIGN KEY(target_id) REFERENCES departments(id));"
    "CREATE TABLE IF NOT EXISTS unit_changes("
    " id INTEGER PRIMARY KEY AUTOINCREMENT, department_id INTEGER NOT NULL,"
    " detail TEXT NOT NULL, changed_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,"
    " FOREIGN KEY(department_id) REFERENCES departments(id));"
    "CREATE TABLE IF NOT EXISTS course_ownership_history("
    " id INTEGER PRIMARY KEY AUTOINCREMENT, course_id INTEGER NOT NULL,"
    " from_department_id INTEGER NOT NULL, to_department_id INTEGER NOT NULL,"
    " moved_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,"
    " FOREIGN KEY(course_id) REFERENCES courses(id),"
    " FOREIGN KEY(from_department_id) REFERENCES departments(id),"
    " FOREIGN KEY(to_department_id) REFERENCES departments(id));"
    "CREATE INDEX IF NOT EXISTS idx_faculty_department ON faculty(department_id,status);"
    "CREATE INDEX IF NOT EXISTS idx_students_department ON students(department_id,term,status);"
    "CREATE INDEX IF NOT EXISTS idx_courses_department ON courses(department_id,term,status);"
    "CREATE INDEX IF NOT EXISTS idx_moves_status ON move_requests(status);";
    return unit_exec(db, schema);
}
