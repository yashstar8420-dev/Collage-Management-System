-- Module 40: Complaint Desk. Shared college_lab schema fragment.
-- Do not execute this independently: use root sql/setup.sql or sql/setup_sqlite.sql
-- to initialize all tables in foreign-key dependency order.
CREATE TABLE IF NOT EXISTS tickets (id INT AUTO_INCREMENT PRIMARY KEY, student_id INT NOT NULL, category VARCHAR(20) NOT NULL, source_id INT NOT NULL, description VARCHAR(255) NOT NULL, assigned_to INT, created_at DATETIME DEFAULT CURRENT_TIMESTAMP, status VARCHAR(20) DEFAULT 'pending', FOREIGN KEY (student_id) REFERENCES students(id), FOREIGN KEY (assigned_to) REFERENCES accounts(id)) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS responses (id INT AUTO_INCREMENT PRIMARY KEY, ticket_id INT NOT NULL, action VARCHAR(20) NOT NULL, note VARCHAR(255) NOT NULL, at_time DATETIME DEFAULT CURRENT_TIMESTAMP, FOREIGN KEY (ticket_id) REFERENCES tickets(id)) ENGINE=InnoDB;
