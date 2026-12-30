-- Module 25: Departments. Shared college_lab schema fragment.
-- Do not execute this independently: use root sql/setup.sql or sql/setup_sqlite.sql
-- to initialize all tables in foreign-key dependency order.
CREATE TABLE IF NOT EXISTS departments (id INTEGER PRIMARY KEY AUTOINCREMENT, code VARCHAR(32) NOT NULL UNIQUE, name VARCHAR(120) NOT NULL UNIQUE, office VARCHAR(120) NOT NULL, head_id INT, status VARCHAR(20) NOT NULL DEFAULT 'active');
CREATE TABLE IF NOT EXISTS unit_changes (id INTEGER PRIMARY KEY AUTOINCREMENT, department_id INT NOT NULL REFERENCES departments(id), detail VARCHAR(255) NOT NULL, changed_at DATETIME DEFAULT CURRENT_TIMESTAMP);
CREATE TABLE IF NOT EXISTS move_requests (id INTEGER PRIMARY KEY AUTOINCREMENT, course_id INT NOT NULL REFERENCES courses(id), target_id INT NOT NULL REFERENCES departments(id), status VARCHAR(20) DEFAULT 'pending', requested_at DATETIME DEFAULT CURRENT_TIMESTAMP);
