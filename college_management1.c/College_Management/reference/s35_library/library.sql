-- Module 35: Library Circulation. Shared college_lab schema fragment.
-- Do not execute this independently: use root sql/setup.sql or sql/setup_sqlite.sql
-- to initialize all tables in foreign-key dependency order.
CREATE TABLE IF NOT EXISTS books (id INT AUTO_INCREMENT PRIMARY KEY, title VARCHAR(120) NOT NULL, author VARCHAR(120) NOT NULL, code VARCHAR(32) NOT NULL UNIQUE) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS copies (id INT AUTO_INCREMENT PRIMARY KEY, book_id INT NOT NULL, tag VARCHAR(32) NOT NULL UNIQUE, status VARCHAR(20) DEFAULT 'free', FOREIGN KEY (book_id) REFERENCES books(id)) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS loans (id INT AUTO_INCREMENT PRIMARY KEY, copy_id INT NOT NULL, student_id INT NOT NULL, due_on DATE NOT NULL, returned_on DATE, fine BIGINT NOT NULL DEFAULT 0, issued_on DATE NOT NULL, FOREIGN KEY (copy_id) REFERENCES copies(id), FOREIGN KEY (student_id) REFERENCES students(id)) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS holds (id INT AUTO_INCREMENT PRIMARY KEY, book_id INT NOT NULL, student_id INT NOT NULL, requested_at DATETIME DEFAULT CURRENT_TIMESTAMP, status VARCHAR(20) DEFAULT 'waiting', UNIQUE(book_id,student_id), FOREIGN KEY (book_id) REFERENCES books(id), FOREIGN KEY (student_id) REFERENCES students(id)) ENGINE=InnoDB;
