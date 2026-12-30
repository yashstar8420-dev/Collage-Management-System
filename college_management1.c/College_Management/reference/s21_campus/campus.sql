-- Module 21: Application and Integration. Shared college_lab schema fragment.
-- Do not execute this independently: use root sql/setup.sql or sql/setup_sqlite.sql
-- to initialize all tables in foreign-key dependency order.
CREATE TABLE IF NOT EXISTS campus_pins (id INT AUTO_INCREMENT PRIMARY KEY, account_id INT NOT NULL, module_no INT NOT NULL, position INT NOT NULL, UNIQUE(account_id,module_no), FOREIGN KEY (account_id) REFERENCES accounts(id)) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS screen_log (id INT AUTO_INCREMENT PRIMARY KEY, account_id INT NOT NULL, module_no INT NOT NULL, term VARCHAR(32) NOT NULL, opened_at DATETIME DEFAULT CURRENT_TIMESTAMP, outcome VARCHAR(20) NOT NULL, FOREIGN KEY (account_id) REFERENCES accounts(id)) ENGINE=InnoDB;
