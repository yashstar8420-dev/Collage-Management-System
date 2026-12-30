-- Module 23: Student Records. Shared college_lab schema fragment.
-- Do not execute this independently: use root sql/setup.sql or sql/setup_sqlite.sql
-- to initialize all tables in foreign-key dependency order.
CREATE TABLE IF NOT EXISTS students (id INT AUTO_INCREMENT PRIMARY KEY, application_id INT NOT NULL UNIQUE, roll_no VARCHAR(32) NOT NULL UNIQUE, name VARCHAR(120) NOT NULL, phone VARCHAR(32) NOT NULL DEFAULT '', email VARCHAR(120) NOT NULL DEFAULT '', department_id INT NOT NULL, entry_year INT NOT NULL, status VARCHAR(20) DEFAULT 'active', FOREIGN KEY (application_id) REFERENCES applications(id), FOREIGN KEY (department_id) REFERENCES departments(id)) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS student_edits (id INT AUTO_INCREMENT PRIMARY KEY, student_id INT NOT NULL, field_name VARCHAR(32) NOT NULL, old_value VARCHAR(255), new_value VARCHAR(255), changed_at DATETIME DEFAULT CURRENT_TIMESTAMP, FOREIGN KEY (student_id) REFERENCES students(id)) ENGINE=InnoDB;
