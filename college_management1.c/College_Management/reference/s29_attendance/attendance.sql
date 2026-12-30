-- Module 29: Attendance. Shared college_lab schema fragment.
-- Do not execute this independently: use root sql/setup.sql or sql/setup_sqlite.sql
-- to initialize all tables in foreign-key dependency order.
CREATE TABLE IF NOT EXISTS sessions (id INT AUTO_INCREMENT PRIMARY KEY, offering_id INT NOT NULL, starts_at DATETIME NOT NULL, status VARCHAR(20) DEFAULT 'open', UNIQUE(offering_id,starts_at), FOREIGN KEY (offering_id) REFERENCES offerings(id)) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS marks_present (id INT AUTO_INCREMENT PRIMARY KEY, session_id INT NOT NULL, registration_id INT NOT NULL, state VARCHAR(20) DEFAULT 'unmarked', UNIQUE(session_id,registration_id), FOREIGN KEY (session_id) REFERENCES sessions(id), FOREIGN KEY (registration_id) REFERENCES registrations(id)) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS attendance_edits (id INT AUTO_INCREMENT PRIMARY KEY, entry_id INT NOT NULL, before_state VARCHAR(20) NOT NULL, after_state VARCHAR(20) NOT NULL, reason VARCHAR(255) NOT NULL, changed_at DATETIME DEFAULT CURRENT_TIMESTAMP, FOREIGN KEY (entry_id) REFERENCES marks_present(id)) ENGINE=InnoDB;
