-- Module 26: Course Catalogue. Shared college_lab schema fragment.
-- Do not execute this independently: use root sql/setup.sql or sql/setup_sqlite.sql
-- to initialize all tables in foreign-key dependency order.
CREATE TABLE IF NOT EXISTS courses (id INTEGER PRIMARY KEY AUTOINCREMENT, code VARCHAR(32) NOT NULL UNIQUE, title VARCHAR(120) NOT NULL, department_id INT NOT NULL REFERENCES departments(id), duration_weeks INT NOT NULL CHECK(duration_weeks>0), status VARCHAR(20) DEFAULT 'active');
CREATE TABLE IF NOT EXISTS offerings (id INTEGER PRIMARY KEY AUTOINCREMENT, course_id INT NOT NULL REFERENCES courses(id), term VARCHAR(32) NOT NULL, fee BIGINT NOT NULL CHECK(fee>=0), capacity INT NOT NULL CHECK(capacity>0), opens_on DATE NOT NULL, closes_on DATE NOT NULL, status VARCHAR(20) DEFAULT 'active', UNIQUE(course_id,term), CHECK(opens_on<=closes_on));
CREATE TABLE IF NOT EXISTS fee_history (id INTEGER PRIMARY KEY AUTOINCREMENT, offering_id INT NOT NULL REFERENCES offerings(id), amount BIGINT NOT NULL CHECK(amount>=0), since_date DATE NOT NULL);
