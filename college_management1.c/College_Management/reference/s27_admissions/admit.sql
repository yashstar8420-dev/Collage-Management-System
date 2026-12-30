-- Module 27: Admissions. Shared college_lab schema fragment.
-- Do not execute this independently: use root sql/setup.sql or sql/setup_sqlite.sql
-- to initialize all tables in foreign-key dependency order.
CREATE TABLE IF NOT EXISTS applications (id INT AUTO_INCREMENT PRIMARY KEY, ref VARCHAR(32) NOT NULL UNIQUE, name VARCHAR(120) NOT NULL, department_id INT NOT NULL, intake VARCHAR(32) NOT NULL, docs_ok INT NOT NULL DEFAULT 0, submitted_at DATETIME DEFAULT CURRENT_TIMESTAMP, reviewer_id INT, status VARCHAR(20) DEFAULT 'incomplete', FOREIGN KEY (department_id) REFERENCES departments(id)) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS decisions (id INT AUTO_INCREMENT PRIMARY KEY, application_id INT NOT NULL, reviewer_id INT NOT NULL, reason VARCHAR(255) NOT NULL, decision VARCHAR(20) NOT NULL, decided_at DATETIME DEFAULT CURRENT_TIMESTAMP, expires_on DATE, FOREIGN KEY (application_id) REFERENCES applications(id), FOREIGN KEY (reviewer_id) REFERENCES accounts(id)) ENGINE=InnoDB;
