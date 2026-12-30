-- Module 33: Fee Ledger. Shared college_lab schema fragment.
-- Do not execute this independently: use root sql/setup.sql or sql/setup_sqlite.sql
-- to initialize all tables in foreign-key dependency order.
CREATE TABLE IF NOT EXISTS assessments (id INTEGER PRIMARY KEY AUTOINCREMENT, registration_id INT NOT NULL UNIQUE REFERENCES registrations(id), amount BIGINT NOT NULL, status VARCHAR(20) DEFAULT 'open');
CREATE TABLE IF NOT EXISTS instalments (id INTEGER PRIMARY KEY AUTOINCREMENT, assessment_id INT NOT NULL REFERENCES assessments(id), due_on DATE NOT NULL, amount BIGINT NOT NULL CHECK(amount>0), UNIQUE(assessment_id,due_on));
CREATE TABLE IF NOT EXISTS fee_entries (id INTEGER PRIMARY KEY AUTOINCREMENT, assessment_id INT NOT NULL REFERENCES assessments(id), ref VARCHAR(64) NOT NULL UNIQUE, kind VARCHAR(20) NOT NULL, amount BIGINT NOT NULL, reversed_id INT UNIQUE REFERENCES fee_entries(id), note VARCHAR(255), at_time DATETIME DEFAULT CURRENT_TIMESTAMP);
