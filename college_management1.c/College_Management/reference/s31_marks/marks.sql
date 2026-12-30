-- Module 31: Marks Management. Shared college_lab schema fragment.
-- Do not execute this independently: use root sql/setup.sql or sql/setup_sqlite.sql
-- to initialize all tables in foreign-key dependency order.
CREATE TABLE IF NOT EXISTS scores (id INT AUTO_INCREMENT PRIMARY KEY, candidate_id INT NOT NULL UNIQUE, marks INT, state VARCHAR(20) NOT NULL, version_no INT NOT NULL DEFAULT 1, FOREIGN KEY (candidate_id) REFERENCES candidates(id)) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS score_edits (id INT AUTO_INCREMENT PRIMARY KEY, score_id INT NOT NULL, prior_mark INT, next_mark INT, reason VARCHAR(255) NOT NULL, status VARCHAR(20) NOT NULL, changed_at DATETIME DEFAULT CURRENT_TIMESTAMP, FOREIGN KEY (score_id) REFERENCES scores(id)) ENGINE=InnoDB;
