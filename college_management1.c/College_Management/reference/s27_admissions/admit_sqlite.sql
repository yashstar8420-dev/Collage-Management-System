-- Module 27: Admissions. Shared college_lab schema fragment.
-- Do not execute this independently: use root sql/setup.sql or sql/setup_sqlite.sql
-- to initialize all tables in foreign-key dependency order.
CREATE TABLE IF NOT EXISTS applications (id INTEGER PRIMARY KEY AUTOINCREMENT, ref VARCHAR(32) NOT NULL UNIQUE, name VARCHAR(120) NOT NULL, department_id INT NOT NULL REFERENCES departments(id), intake VARCHAR(32) NOT NULL, docs_ok INT NOT NULL DEFAULT 0, submitted_at DATETIME DEFAULT CURRENT_TIMESTAMP, reviewer_id INT, status VARCHAR(20) DEFAULT 'incomplete');
CREATE TABLE IF NOT EXISTS decisions (id INTEGER PRIMARY KEY AUTOINCREMENT, application_id INT NOT NULL REFERENCES applications(id), reviewer_id INT NOT NULL REFERENCES accounts(id), reason VARCHAR(255) NOT NULL, decision VARCHAR(20) NOT NULL, decided_at DATETIME DEFAULT CURRENT_TIMESTAMP, expires_on DATE);
