-- Module 33: Fee Ledger. Shared college_lab schema fragment.
-- Do not execute this independently: use root sql/setup.sql or sql/setup_sqlite.sql
-- to initialize all tables in foreign-key dependency order.
CREATE TABLE IF NOT EXISTS assessments (id INT AUTO_INCREMENT PRIMARY KEY, registration_id INT NOT NULL UNIQUE, amount BIGINT NOT NULL, status VARCHAR(20) DEFAULT 'open', FOREIGN KEY (registration_id) REFERENCES registrations(id)) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS instalments (id INT AUTO_INCREMENT PRIMARY KEY, assessment_id INT NOT NULL, due_on DATE NOT NULL, amount BIGINT NOT NULL CHECK(amount>0), UNIQUE(assessment_id,due_on), FOREIGN KEY (assessment_id) REFERENCES assessments(id)) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS fee_entries (id INT AUTO_INCREMENT PRIMARY KEY, assessment_id INT NOT NULL, ref VARCHAR(64) NOT NULL UNIQUE, kind VARCHAR(20) NOT NULL, amount BIGINT NOT NULL, reversed_id INT UNIQUE, note VARCHAR(255), at_time DATETIME DEFAULT CURRENT_TIMESTAMP, FOREIGN KEY (assessment_id) REFERENCES assessments(id), FOREIGN KEY (reversed_id) REFERENCES fee_entries(id)) ENGINE=InnoDB;
