-- Module 28: Course Registration. Shared college_lab schema fragment.
-- Do not execute this independently: use root sql/setup.sql or sql/setup_sqlite.sql
-- to initialize all tables in foreign-key dependency order.
CREATE TABLE IF NOT EXISTS registrations (id INT AUTO_INCREMENT PRIMARY KEY, student_id INT NOT NULL, offering_id INT NOT NULL, agreed_fee BIGINT NOT NULL DEFAULT 0, seq_no INT NOT NULL, status VARCHAR(20) NOT NULL, requested_at DATETIME DEFAULT CURRENT_TIMESTAMP, confirmed_at DATETIME, cancelled_at DATETIME, UNIQUE(student_id,offering_id), UNIQUE(offering_id,seq_no), FOREIGN KEY (student_id) REFERENCES students(id), FOREIGN KEY (offering_id) REFERENCES offerings(id)) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS reg_events (id INT AUTO_INCREMENT PRIMARY KEY, registration_id INT NOT NULL, action VARCHAR(20) NOT NULL, reason VARCHAR(255) NOT NULL, at_time DATETIME DEFAULT CURRENT_TIMESTAMP, FOREIGN KEY (registration_id) REFERENCES registrations(id)) ENGINE=InnoDB;
