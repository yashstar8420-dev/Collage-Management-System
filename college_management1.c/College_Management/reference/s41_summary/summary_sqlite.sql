-- Module 41: College Reports. Shared college_lab schema fragment.
-- Do not execute this independently: use root sql/setup.sql or sql/setup_sqlite.sql
-- to initialize all tables in foreign-key dependency order.
CREATE TABLE IF NOT EXISTS campus_presets (id INTEGER PRIMARY KEY AUTOINCREMENT, account_id INT NOT NULL REFERENCES accounts(id), label VARCHAR(64) NOT NULL, term VARCHAR(32) NOT NULL, department_id INT REFERENCES departments(id), metric VARCHAR(32) NOT NULL, UNIQUE(account_id,label));
CREATE TABLE IF NOT EXISTS campus_runs (id INTEGER PRIMARY KEY AUTOINCREMENT, preset_id INT NOT NULL REFERENCES campus_presets(id), run_at DATETIME DEFAULT CURRENT_TIMESTAMP, row_count INT NOT NULL, outcome VARCHAR(20) NOT NULL);
