-- Module 22: User Management. Shared college_lab schema fragment.
-- Do not execute this independently: use root sql/setup.sql or sql/setup_sqlite.sql
-- to initialize all tables in foreign-key dependency order.
CREATE TABLE IF NOT EXISTS accounts (id INT AUTO_INCREMENT PRIMARY KEY, alias VARCHAR(50) NOT NULL UNIQUE, student_id INT, faculty_id INT, role VARCHAR(20) NOT NULL, status VARCHAR(20) DEFAULT 'active', FOREIGN KEY (student_id) REFERENCES students(id), FOREIGN KEY (faculty_id) REFERENCES faculty(id)) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS campus_rights (id INT AUTO_INCREMENT PRIMARY KEY, role VARCHAR(20) NOT NULL, module_no INT NOT NULL CHECK(module_no BETWEEN 1 AND 21), can_read INT NOT NULL, can_edit INT NOT NULL, UNIQUE(role,module_no)) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS access_log (id INT AUTO_INCREMENT PRIMARY KEY, account_id INT NOT NULL, module_no INT NOT NULL, action VARCHAR(32) NOT NULL, outcome VARCHAR(20) NOT NULL, at_time DATETIME DEFAULT CURRENT_TIMESTAMP, FOREIGN KEY (account_id) REFERENCES accounts(id)) ENGINE=InnoDB;
