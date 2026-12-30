-- Module 28: Course Registration. Shared college_lab schema fragment.
-- Do not execute this independently: use root sql/setup.sql or sql/setup_sqlite.sql
-- to initialize all tables in foreign-key dependency order.
CREATE TABLE IF NOT EXISTS registrations (id INTEGER PRIMARY KEY AUTOINCREMENT, student_id INT NOT NULL REFERENCES students(id), offering_id INT NOT NULL REFERENCES offerings(id), agreed_fee BIGINT NOT NULL DEFAULT 0, seq_no INT NOT NULL, status VARCHAR(20) NOT NULL, requested_at DATETIME DEFAULT CURRENT_TIMESTAMP, confirmed_at DATETIME, cancelled_at DATETIME, UNIQUE(student_id,offering_id), UNIQUE(offering_id,seq_no));
CREATE TABLE IF NOT EXISTS reg_events (id INTEGER PRIMARY KEY AUTOINCREMENT, registration_id INT NOT NULL REFERENCES registrations(id), action VARCHAR(20) NOT NULL, reason VARCHAR(255) NOT NULL, at_time DATETIME DEFAULT CURRENT_TIMESTAMP);
