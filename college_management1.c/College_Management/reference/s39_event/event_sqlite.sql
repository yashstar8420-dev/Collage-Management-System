-- Module 39: Campus Events. Shared college_lab schema fragment.
-- Do not execute this independently: use root sql/setup.sql or sql/setup_sqlite.sql
-- to initialize all tables in foreign-key dependency order.
CREATE TABLE IF NOT EXISTS events (id INTEGER PRIMARY KEY AUTOINCREMENT, title VARCHAR(120) NOT NULL, venue VARCHAR(64) NOT NULL, faculty_id INT NOT NULL REFERENCES faculty(id), starts_at DATETIME NOT NULL, ends_at DATETIME NOT NULL, capacity INT NOT NULL CHECK(capacity>0), CHECK(starts_at<ends_at));
CREATE TABLE IF NOT EXISTS participants (id INTEGER PRIMARY KEY AUTOINCREMENT, event_id INT NOT NULL REFERENCES events(id), student_id INT NOT NULL REFERENCES students(id), requested_at DATETIME DEFAULT CURRENT_TIMESTAMP, status VARCHAR(20) NOT NULL, checked_at DATETIME, cert_ref VARCHAR(64) UNIQUE, UNIQUE(event_id,student_id));
