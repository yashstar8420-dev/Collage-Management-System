-- Module 36: Hostel Accommodation. Shared college_lab schema fragment.
-- Do not execute this independently: use root sql/setup.sql or sql/setup_sqlite.sql
-- to initialize all tables in foreign-key dependency order.
CREATE TABLE IF NOT EXISTS hostel_beds (id INT AUTO_INCREMENT PRIMARY KEY, hostel VARCHAR(64) NOT NULL, room_no VARCHAR(16) NOT NULL, bed_no VARCHAR(16) NOT NULL, status VARCHAR(20) DEFAULT 'free', UNIQUE(hostel,room_no,bed_no)) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS stays (id INT AUTO_INCREMENT PRIMARY KEY, student_id INT NOT NULL, bed_id INT, hostel VARCHAR(64) NOT NULL, requested_at DATETIME DEFAULT CURRENT_TIMESTAMP, from_day DATE, to_day DATE, status VARCHAR(20) NOT NULL, FOREIGN KEY (student_id) REFERENCES students(id), FOREIGN KEY (bed_id) REFERENCES hostel_beds(id)) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS inspections (id INT AUTO_INCREMENT PRIMARY KEY, bed_id INT NOT NULL, result VARCHAR(20) NOT NULL, day_on DATE NOT NULL, FOREIGN KEY (bed_id) REFERENCES hostel_beds(id)) ENGINE=InnoDB;
