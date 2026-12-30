-- Module 32: Results and Rankings. Shared college_lab schema fragment.
-- Do not execute this independently: use root sql/setup.sql or sql/setup_sqlite.sql
-- to initialize all tables in foreign-key dependency order.
CREATE TABLE IF NOT EXISTS grade_bands (id INT AUTO_INCREMENT PRIMARY KEY, term VARCHAR(32) NOT NULL, min_pct INT NOT NULL CHECK(min_pct BETWEEN 0 AND 100), label VARCHAR(16) NOT NULL, UNIQUE(term,min_pct)) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS results (id INT AUTO_INCREMENT PRIMARY KEY, student_id INT NOT NULL, term VARCHAR(32) NOT NULL, earned INT NOT NULL, possible INT NOT NULL, grade VARCHAR(16) NOT NULL, rank_no INT NOT NULL, version_no INT NOT NULL, status VARCHAR(20) NOT NULL, published_at DATETIME DEFAULT CURRENT_TIMESTAMP, UNIQUE(student_id,term,version_no), FOREIGN KEY (student_id) REFERENCES students(id)) ENGINE=InnoDB;
