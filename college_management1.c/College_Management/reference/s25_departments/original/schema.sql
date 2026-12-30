PRAGMA foreign_keys=ON;
-- Full schema is created by unit_db_init() in unit_db.c.
-- This file is also provided for DB inspection / migration planning.
CREATE TABLE departments (
 id INTEGER PRIMARY KEY AUTOINCREMENT,
 code TEXT NOT NULL COLLATE NOCASE UNIQUE,
 name TEXT NOT NULL,
 office TEXT NOT NULL DEFAULT '',
 head_id INTEGER NULL REFERENCES faculty(id),
 status TEXT NOT NULL DEFAULT 'ACTIVE' CHECK(status IN ('ACTIVE','ARCHIVED')),
 created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,
 updated_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
);
CREATE TABLE faculty (
 id INTEGER PRIMARY KEY AUTOINCREMENT,
 name TEXT NOT NULL,
 department_id INTEGER NOT NULL REFERENCES departments(id),
 status TEXT NOT NULL DEFAULT 'ACTIVE' CHECK(status IN ('ACTIVE','INACTIVE'))
);
CREATE TABLE students (
 id INTEGER PRIMARY KEY AUTOINCREMENT,
 name TEXT NOT NULL,
 department_id INTEGER NOT NULL REFERENCES departments(id),
 term TEXT NOT NULL DEFAULT '',
 status TEXT NOT NULL DEFAULT 'ACTIVE' CHECK(status IN ('ACTIVE','INACTIVE'))
);
CREATE TABLE courses (
 id INTEGER PRIMARY KEY AUTOINCREMENT,
 code TEXT NOT NULL UNIQUE,
 title TEXT NOT NULL,
 department_id INTEGER NOT NULL REFERENCES departments(id),
 term TEXT NOT NULL DEFAULT '',
 status TEXT NOT NULL DEFAULT 'ACTIVE' CHECK(status IN ('ACTIVE','INACTIVE'))
);
CREATE TABLE head_appointments (
 id INTEGER PRIMARY KEY AUTOINCREMENT,
 department_id INTEGER NOT NULL REFERENCES departments(id),
 faculty_id INTEGER NOT NULL REFERENCES faculty(id),
 start_date TEXT NOT NULL,
 end_date TEXT
);
CREATE TABLE move_requests (
 id INTEGER PRIMARY KEY AUTOINCREMENT,
 course_id INTEGER NOT NULL REFERENCES courses(id),
 source_id INTEGER NOT NULL REFERENCES departments(id),
 target_id INTEGER NOT NULL REFERENCES departments(id),
 status TEXT NOT NULL DEFAULT 'PENDING' CHECK(status IN ('PENDING','APPROVED','REJECTED')),
 requested_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,
 decided_at TEXT
);
CREATE TABLE unit_changes (
 id INTEGER PRIMARY KEY AUTOINCREMENT,
 department_id INTEGER NOT NULL REFERENCES departments(id),
 detail TEXT NOT NULL,
 changed_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
);
CREATE TABLE course_ownership_history (
 id INTEGER PRIMARY KEY AUTOINCREMENT,
 course_id INTEGER NOT NULL REFERENCES courses(id),
 from_department_id INTEGER NOT NULL REFERENCES departments(id),
 to_department_id INTEGER NOT NULL REFERENCES departments(id),
 moved_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
);
