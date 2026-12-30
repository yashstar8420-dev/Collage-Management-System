-- Module 35: Library Circulation. Shared college_lab schema fragment.
-- Do not execute this independently: use root sql/setup.sql or sql/setup_sqlite.sql
-- to initialize all tables in foreign-key dependency order.
CREATE TABLE IF NOT EXISTS books (id INTEGER PRIMARY KEY AUTOINCREMENT, title VARCHAR(120) NOT NULL, author VARCHAR(120) NOT NULL, code VARCHAR(32) NOT NULL UNIQUE);
CREATE TABLE IF NOT EXISTS copies (id INTEGER PRIMARY KEY AUTOINCREMENT, book_id INT NOT NULL REFERENCES books(id), tag VARCHAR(32) NOT NULL UNIQUE, status VARCHAR(20) DEFAULT 'free');
CREATE TABLE IF NOT EXISTS loans (id INTEGER PRIMARY KEY AUTOINCREMENT, copy_id INT NOT NULL REFERENCES copies(id), student_id INT NOT NULL REFERENCES students(id), due_on DATE NOT NULL, returned_on DATE, fine BIGINT NOT NULL DEFAULT 0, issued_on DATE NOT NULL);
CREATE TABLE IF NOT EXISTS holds (id INTEGER PRIMARY KEY AUTOINCREMENT, book_id INT NOT NULL REFERENCES books(id), student_id INT NOT NULL REFERENCES students(id), requested_at DATETIME DEFAULT CURRENT_TIMESTAMP, status VARCHAR(20) DEFAULT 'waiting', UNIQUE(book_id,student_id));
