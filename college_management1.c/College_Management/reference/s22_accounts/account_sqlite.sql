-- Module 22: User Management. Shared college_lab schema fragment.
-- Do not execute this independently: use root sql/setup.sql or sql/setup_sqlite.sql
-- to initialize all tables in foreign-key dependency order.
CREATE TABLE IF NOT EXISTS accounts (id INTEGER PRIMARY KEY AUTOINCREMENT, alias VARCHAR(50) NOT NULL UNIQUE, student_id INT REFERENCES students(id), faculty_id INT REFERENCES faculty(id), role VARCHAR(20) NOT NULL, status VARCHAR(20) DEFAULT 'active');
CREATE TABLE IF NOT EXISTS campus_rights (id INTEGER PRIMARY KEY AUTOINCREMENT, role VARCHAR(20) NOT NULL, module_no INT NOT NULL CHECK(module_no BETWEEN 1 AND 21), can_read INT NOT NULL, can_edit INT NOT NULL, UNIQUE(role,module_no));
CREATE TABLE IF NOT EXISTS access_log (id INTEGER PRIMARY KEY AUTOINCREMENT, account_id INT NOT NULL REFERENCES accounts(id), module_no INT NOT NULL, action VARCHAR(32) NOT NULL, outcome VARCHAR(20) NOT NULL, at_time DATETIME DEFAULT CURRENT_TIMESTAMP);
