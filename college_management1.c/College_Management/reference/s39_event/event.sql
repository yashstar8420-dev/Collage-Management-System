-- Module 39: Campus Events. Shared college_lab schema fragment.
-- Do not execute this independently: use root sql/setup.sql or sql/setup_sqlite.sql
-- to initialize all tables in foreign-key dependency order.
CREATE TABLE IF NOT EXISTS events (id INT AUTO_INCREMENT PRIMARY KEY, title VARCHAR(120) NOT NULL, venue VARCHAR(64) NOT NULL, faculty_id INT NOT NULL, starts_at DATETIME NOT NULL, ends_at DATETIME NOT NULL, capacity INT NOT NULL CHECK(capacity>0), CHECK(starts_at<ends_at), FOREIGN KEY (faculty_id) REFERENCES faculty(id)) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS participants (id INT AUTO_INCREMENT PRIMARY KEY, event_id INT NOT NULL, student_id INT NOT NULL, requested_at DATETIME DEFAULT CURRENT_TIMESTAMP, status VARCHAR(20) NOT NULL, checked_at DATETIME, cert_ref VARCHAR(64) UNIQUE, UNIQUE(event_id,student_id), FOREIGN KEY (event_id) REFERENCES events(id), FOREIGN KEY (student_id) REFERENCES students(id)) ENGINE=InnoDB;
