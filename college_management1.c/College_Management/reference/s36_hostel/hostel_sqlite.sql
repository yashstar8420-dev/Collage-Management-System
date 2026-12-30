-- Module 36: Hostel Accommodation. Shared college_lab schema fragment.
-- Do not execute this independently: use root sql/setup.sql or sql/setup_sqlite.sql
-- to initialize all tables in foreign-key dependency order.
CREATE TABLE IF NOT EXISTS hostel_beds (id INTEGER PRIMARY KEY AUTOINCREMENT, hostel VARCHAR(64) NOT NULL, room_no VARCHAR(16) NOT NULL, bed_no VARCHAR(16) NOT NULL, status VARCHAR(20) DEFAULT 'free', UNIQUE(hostel,room_no,bed_no));
CREATE TABLE IF NOT EXISTS stays (id INTEGER PRIMARY KEY AUTOINCREMENT, student_id INT NOT NULL REFERENCES students(id), bed_id INT REFERENCES hostel_beds(id), hostel VARCHAR(64) NOT NULL, requested_at DATETIME DEFAULT CURRENT_TIMESTAMP, from_day DATE, to_day DATE, status VARCHAR(20) NOT NULL);
CREATE TABLE IF NOT EXISTS inspections (id INTEGER PRIMARY KEY AUTOINCREMENT, bed_id INT NOT NULL REFERENCES hostel_beds(id), result VARCHAR(20) NOT NULL, day_on DATE NOT NULL);
