-- Module 24: Faculty Records. Shared college_lab schema fragment.
-- Do not execute this independently: use root sql/setup.sql or sql/setup_sqlite.sql
-- to initialize all tables in foreign-key dependency order.
CREATE TABLE IF NOT EXISTS faculty (id INTEGER PRIMARY KEY AUTOINCREMENT, code VARCHAR(32) NOT NULL UNIQUE, name VARCHAR(120) NOT NULL, department_id INT NOT NULL REFERENCES departments(id), qualification VARCHAR(120) NOT NULL, hour_limit INT NOT NULL CHECK(hour_limit BETWEEN 1 AND 60), status VARCHAR(20) DEFAULT 'active');
CREATE TABLE IF NOT EXISTS teaching (id INTEGER PRIMARY KEY AUTOINCREMENT, faculty_id INT NOT NULL REFERENCES faculty(id), course_id INT NOT NULL REFERENCES courses(id), term VARCHAR(32) NOT NULL, hours_week INT NOT NULL CHECK(hours_week>0), UNIQUE(faculty_id,course_id,term));
CREATE TABLE IF NOT EXISTS unavailable (id INTEGER PRIMARY KEY AUTOINCREMENT, faculty_id INT NOT NULL REFERENCES faculty(id), day_on DATE NOT NULL, reason VARCHAR(255) NOT NULL, UNIQUE(faculty_id,day_on));
CREATE TABLE IF NOT EXISTS faculty_changes (id INTEGER PRIMARY KEY AUTOINCREMENT, faculty_id INT NOT NULL REFERENCES faculty(id), detail VARCHAR(255) NOT NULL, changed_at DATETIME DEFAULT CURRENT_TIMESTAMP);
