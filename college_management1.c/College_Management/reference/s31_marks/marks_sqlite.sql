-- Module 31: Marks Management. Shared college_lab schema fragment.
-- Do not execute this independently: use root sql/setup.sql or sql/setup_sqlite.sql
-- to initialize all tables in foreign-key dependency order.
CREATE TABLE IF NOT EXISTS scores (id INTEGER PRIMARY KEY AUTOINCREMENT, candidate_id INT NOT NULL UNIQUE REFERENCES candidates(id), marks INT, state VARCHAR(20) NOT NULL, version_no INT NOT NULL DEFAULT 1);
CREATE TABLE IF NOT EXISTS score_edits (id INTEGER PRIMARY KEY AUTOINCREMENT, score_id INT NOT NULL REFERENCES scores(id), prior_mark INT, next_mark INT, reason VARCHAR(255) NOT NULL, status VARCHAR(20) NOT NULL, changed_at DATETIME DEFAULT CURRENT_TIMESTAMP);
