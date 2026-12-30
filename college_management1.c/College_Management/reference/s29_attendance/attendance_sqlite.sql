-- Module 29: Attendance. Shared college_lab schema fragment.
-- Do not execute this independently: use root sql/setup.sql or sql/setup_sqlite.sql
-- to initialize all tables in foreign-key dependency order.
CREATE TABLE IF NOT EXISTS sessions (id INTEGER PRIMARY KEY AUTOINCREMENT, offering_id INT NOT NULL REFERENCES offerings(id), starts_at DATETIME NOT NULL, status VARCHAR(20) DEFAULT 'open', UNIQUE(offering_id,starts_at));
CREATE TABLE IF NOT EXISTS marks_present (id INTEGER PRIMARY KEY AUTOINCREMENT, session_id INT NOT NULL REFERENCES sessions(id), registration_id INT NOT NULL REFERENCES registrations(id), state VARCHAR(20) DEFAULT 'unmarked', UNIQUE(session_id,registration_id));
CREATE TABLE IF NOT EXISTS attendance_edits (id INTEGER PRIMARY KEY AUTOINCREMENT, entry_id INT NOT NULL REFERENCES marks_present(id), before_state VARCHAR(20) NOT NULL, after_state VARCHAR(20) NOT NULL, reason VARCHAR(255) NOT NULL, changed_at DATETIME DEFAULT CURRENT_TIMESTAMP);
