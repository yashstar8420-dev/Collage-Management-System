-- Module 25: Departments. Shared college_lab schema fragment.
-- Do not execute this independently: use root sql/setup.sql or sql/setup_sqlite.sql
-- to initialize all tables in foreign-key dependency order.
CREATE TABLE IF NOT EXISTS departments (id INT AUTO_INCREMENT PRIMARY KEY, code VARCHAR(32) NOT NULL UNIQUE, name VARCHAR(120) NOT NULL UNIQUE, office VARCHAR(120) NOT NULL, head_id INT, status VARCHAR(20) NOT NULL DEFAULT 'active') ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS unit_changes (id INT AUTO_INCREMENT PRIMARY KEY, department_id INT NOT NULL, detail VARCHAR(255) NOT NULL, changed_at DATETIME DEFAULT CURRENT_TIMESTAMP, FOREIGN KEY (department_id) REFERENCES departments(id)) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS move_requests (id INT AUTO_INCREMENT PRIMARY KEY, course_id INT NOT NULL, target_id INT NOT NULL, status VARCHAR(20) DEFAULT 'pending', requested_at DATETIME DEFAULT CURRENT_TIMESTAMP, FOREIGN KEY (course_id) REFERENCES courses(id), FOREIGN KEY (target_id) REFERENCES departments(id)) ENGINE=InnoDB;
