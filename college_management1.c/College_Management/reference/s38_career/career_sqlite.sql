-- Module 38: Placement Drives. Shared college_lab schema fragment.
-- Do not execute this independently: use root sql/setup.sql or sql/setup_sqlite.sql
-- to initialize all tables in foreign-key dependency order.
CREATE TABLE IF NOT EXISTS drives (id INTEGER PRIMARY KEY AUTOINCREMENT, employer VARCHAR(120) NOT NULL, title VARCHAR(120) NOT NULL, deadline DATE NOT NULL, term VARCHAR(32) NOT NULL, min_pct INT NOT NULL CHECK(min_pct BETWEEN 0 AND 100));
CREATE TABLE IF NOT EXISTS drive_depts (id INTEGER PRIMARY KEY AUTOINCREMENT, drive_id INT NOT NULL REFERENCES drives(id), department_id INT NOT NULL REFERENCES departments(id), UNIQUE(drive_id,department_id));
CREATE TABLE IF NOT EXISTS applications_jobs (id INTEGER PRIMARY KEY AUTOINCREMENT, drive_id INT NOT NULL REFERENCES drives(id), student_id INT NOT NULL REFERENCES students(id), status VARCHAR(20) DEFAULT 'applied', UNIQUE(drive_id,student_id));
CREATE TABLE IF NOT EXISTS interview_slots (id INTEGER PRIMARY KEY AUTOINCREMENT, drive_id INT NOT NULL REFERENCES drives(id), slot DATETIME NOT NULL, capacity INT NOT NULL CHECK(capacity>0), UNIQUE(drive_id,slot));
CREATE TABLE IF NOT EXISTS rounds_log (id INTEGER PRIMARY KEY AUTOINCREMENT, application_id INT NOT NULL REFERENCES applications_jobs(id), stage VARCHAR(20) NOT NULL, slot INT REFERENCES interview_slots(id), outcome VARCHAR(20) NOT NULL, capacity INT, at_time DATETIME DEFAULT CURRENT_TIMESTAMP);
CREATE TABLE IF NOT EXISTS career_offers (id INTEGER PRIMARY KEY AUTOINCREMENT, application_id INT NOT NULL UNIQUE REFERENCES applications_jobs(id), status VARCHAR(20) DEFAULT 'pending');
