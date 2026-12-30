-- Module 34: Scholarships. Shared college_lab schema fragment.
-- Do not execute this independently: use root sql/setup.sql or sql/setup_sqlite.sql
-- to initialize all tables in foreign-key dependency order.
CREATE TABLE IF NOT EXISTS schemes (id INTEGER PRIMARY KEY AUTOINCREMENT, term VARCHAR(32) NOT NULL, min_pct INT NOT NULL CHECK(min_pct BETWEEN 0 AND 100), amount BIGINT NOT NULL CHECK(amount>0), budget BIGINT NOT NULL CHECK(budget>=0));
CREATE TABLE IF NOT EXISTS awards (id INTEGER PRIMARY KEY AUTOINCREMENT, scheme_id INT NOT NULL REFERENCES schemes(id), student_id INT NOT NULL REFERENCES students(id), applied_at DATETIME DEFAULT CURRENT_TIMESTAMP, status VARCHAR(20) DEFAULT 'pending', credit_ref VARCHAR(64) UNIQUE, UNIQUE(scheme_id,student_id));
