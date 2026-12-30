-- Module 40: Complaint Desk. Shared college_lab schema fragment.
-- Do not execute this independently: use root sql/setup.sql or sql/setup_sqlite.sql
-- to initialize all tables in foreign-key dependency order.
CREATE TABLE IF NOT EXISTS tickets (id INTEGER PRIMARY KEY AUTOINCREMENT, student_id INT NOT NULL REFERENCES students(id), category VARCHAR(20) NOT NULL, source_id INT NOT NULL, description VARCHAR(255) NOT NULL, assigned_to INT REFERENCES accounts(id), created_at DATETIME DEFAULT CURRENT_TIMESTAMP, status VARCHAR(20) DEFAULT 'pending');
CREATE TABLE IF NOT EXISTS responses (id INTEGER PRIMARY KEY AUTOINCREMENT, ticket_id INT NOT NULL REFERENCES tickets(id), action VARCHAR(20) NOT NULL, note VARCHAR(255) NOT NULL, at_time DATETIME DEFAULT CURRENT_TIMESTAMP);
