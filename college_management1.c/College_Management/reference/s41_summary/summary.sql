-- Module 41: College Reports. Shared college_lab schema fragment.
-- Do not execute this independently: use root sql/setup.sql or sql/setup_sqlite.sql
-- to initialize all tables in foreign-key dependency order.
CREATE TABLE IF NOT EXISTS campus_presets (id INT AUTO_INCREMENT PRIMARY KEY, account_id INT NOT NULL, label VARCHAR(64) NOT NULL, term VARCHAR(32) NOT NULL, department_id INT, metric VARCHAR(32) NOT NULL, UNIQUE(account_id,label), FOREIGN KEY (account_id) REFERENCES accounts(id), FOREIGN KEY (department_id) REFERENCES departments(id)) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS campus_runs (id INT AUTO_INCREMENT PRIMARY KEY, preset_id INT NOT NULL, run_at DATETIME DEFAULT CURRENT_TIMESTAMP, row_count INT NOT NULL, outcome VARCHAR(20) NOT NULL, FOREIGN KEY (preset_id) REFERENCES campus_presets(id)) ENGINE=InnoDB;
